// Standalone browser bridge for Shift Engine WebAssembly + WebGPU (/play):
//   - Mounts browser Origin Private File System (OPFS) via Emscripten WasmFS at /shift-opfs
//   - Isolates per-title storage under /shift-opfs/games/<game_id>/ (fh1, fh2, fm3, fm4)
//   - Streams 7+ GB Xbox 360 .iso files directly from browser File.slice() via
//     FileReaderSync inside the engine pthread (zero full-file RAM copies!)
//   - Auto-fingerprints dropped ISOs (XEX2 Title ID / track layout / Disc 2 STFS)
//   - Extracts media/ via libs/setup (xiso) and runs zero-bake direct-from-disc
//     setup (on_device_baker) with live progress UI
//   - Supports optional STFS (TU / DLC / Disc 2) and save ZIP import/export per title
//   - Boots carview::run_drive() directly onto the WebGPU OffscreenCanvas
#include "web_bridge.h"

#include "setup/title_storage.h"

namespace carview {

std::string opfs_root_for_title(std::string_view game_id) {
  return setup::storage::opfs_root_for_title(game_id);
}

}  // namespace carview

#ifndef __EMSCRIPTEN__

namespace carview {

int run_web_shell() {
  return 1;
}

}  // namespace carview

#else  // __EMSCRIPTEN__

#include <volk.h>

#include <emscripten.h>
#include <emscripten/wasmfs.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#include "drive/save.h"
#include "profile/backup.h"
#include "profile/profiles.h"
#include "profile/xenia_import.h"
#include "setup/on_device_baker.h"
#include "setup/stfs.h"
#include "setup/stream_reader.h"
#include "setup/title_fingerprint.h"
#include "setup/xiso.h"

namespace carview {
int run_drive(int argc, char** argv);
}

namespace {

namespace fs = std::filesystem;

constexpr std::array<const char*, 4> kSupportedTitles = {"fh1", "fh2", "fm3", "fm4"};

std::string g_active_game_id = "fh1";
std::atomic<bool> g_cancel{false};
std::atomic<bool> g_opfs_mounted{false};
std::atomic<bool> g_opfs_persistent{false};

setup::storage::TitleStoragePaths active_title_paths() {
  return setup::storage::resolve_opfs_title_paths(g_active_game_id);
}

void sync_title_env(const setup::storage::TitleStoragePaths& tp) {
  setup::storage::ensure_title_storage_dirs(tp, nullptr);
  std::error_code ec;
  fs::create_directories(tp.saves_dir / "drive", ec);
  setenv("HOME", tp.saves_dir.c_str(), 1);
  setenv("SHIFT_STATE_ROOT", tp.state_dir.c_str(), 1);
  setenv("SHIFT_GAME_ID", tp.game_id.c_str(), 1);
}

bool select_active_game(std::string_view raw_game_id) {
  const std::string norm = setup::normalize_game_id(raw_game_id);
  if (norm.empty()) return false;
  g_active_game_id = norm;
  sync_title_env(active_title_paths());
  return true;
}

std::string json_escape(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) >= 0x20u) out.push_back(c);
        break;
    }
  }
  return out;
}

// ---------------------------------------------------------------------------
// JS BroadcastChannel & FileReaderSync Bridge (runs on the engine pthread)
// ---------------------------------------------------------------------------

// Main-thread BroadcastChannel listener relaying dual-rumble commands from the
// pthread Worker to the browser's live navigator.getGamepads()[i].vibrationActuator.
void js_main_rumble_bridge_init() {
  MAIN_THREAD_EM_ASM({
    if (globalThis.__shiftRumbleBridgeInit || typeof BroadcastChannel === 'undefined') return;
    globalThis.__shiftRumbleBridgeInit = true;
    const ch = new BroadcastChannel('shift-engine-bridge');
    ch.addEventListener('message', (ev) => {
      const msg = ev.data;
      if (!msg || msg.type !== 'gamepad-rumble') return;
      if (typeof navigator === 'undefined' || typeof navigator.getGamepads !== 'function') return;
      const pads = navigator.getGamepads();
      const pad = pads && pads[msg.index];
      if (!pad) return;
      const act = pad.vibrationActuator || (pad.hapticActuators && pad.hapticActuators[0]);
      if (!act) return;
      if (typeof act.playEffect === 'function') {
        const dur = Math.max(0, Math.min(5000, Number(msg.duration) || 0));
        const strong = Math.max(0, Math.min(1, Number(msg.strongMagnitude) || 0));
        const weak = Math.max(0, Math.min(1, Number(msg.weakMagnitude) || 0));
        if (dur <= 0 || (strong <= 0 && weak <= 0)) {
          if (typeof act.reset === 'function') {
            try { Promise.resolve(act.reset()).catch(() => {}); } catch {}
          } else {
            try {
              Promise.resolve(act.playEffect('dual-rumble', {
                startDelay: 0, duration: 0, strongMagnitude: 0, weakMagnitude: 0,
              })).catch(() => {});
            } catch {}
          }
        } else {
          try {
            Promise.resolve(act.playEffect(String(msg.effect || 'dual-rumble'), {
              startDelay: Math.max(0, Number(msg.startDelay) || 0),
              duration: dur,
              strongMagnitude: strong,
              weakMagnitude: weak,
            })).catch(() => {});
          } catch {}
        }
      } else if (typeof act.pulse === 'function') {
        const mag = Math.max(0, Math.min(1, Math.max(Number(msg.strongMagnitude) || 0, Number(msg.weakMagnitude) || 0)));
        const dur = Math.max(0, Math.min(5000, Number(msg.duration) || 0));
        try { Promise.resolve(act.pulse(mag, dur)).catch(() => {}); } catch {}
      }
    });
  });
}

EM_JS(void, js_bridge_init, (), {
  if (globalThis.__shiftBridgeInit) return;
  globalThis.__shiftBridgeInit = true;
  globalThis.__shiftQueue = [];
  globalThis.__shiftWaiters = [];
  globalThis.__shiftActiveFile = null;
  globalThis.__shiftGamepadMeta = [];
  globalThis.__shiftGamepadActuators = [];
  // SDL3 3.4.2's Emscripten joystick driver calls navigator.getGamepads()[index] from EM_JS
  // (without MAIN_THREAD_EM_JS) inside Emscripten_JoyStickConnected and SDL_RumbleGamepad on
  // this pthread worker. Provide a safe proxy backed by main-thread gamepad metadata plus a
  // BroadcastChannel dual-rumble vibrationActuator forwarder.
  if (typeof navigator !== 'undefined' && typeof navigator.getGamepads !== 'function') {
    const getActuator = (padIndex) => {
      let a = globalThis.__shiftGamepadActuators[padIndex];
      if (!a) {
        a = {
          type: 'dual-rumble',
          playEffect(type, params) {
            try {
              if (globalThis.__shiftChannel) {
                globalThis.__shiftChannel.postMessage({
                  type: 'gamepad-rumble',
                  index: padIndex,
                  effect: String(type || 'dual-rumble'),
                  duration: Number((params && params.duration) || 0),
                  startDelay: Number((params && params.startDelay) || 0),
                  strongMagnitude: Number((params && params.strongMagnitude) || 0),
                  weakMagnitude: Number((params && params.weakMagnitude) || 0),
                });
              }
            } catch {}
            return Promise.resolve('complete');
          },
          reset() {
            try {
              if (globalThis.__shiftChannel) {
                globalThis.__shiftChannel.postMessage({
                  type: 'gamepad-rumble',
                  index: padIndex,
                  effect: 'dual-rumble',
                  duration: 0,
                  startDelay: 0,
                  strongMagnitude: 0,
                  weakMagnitude: 0,
                });
              }
            } catch {}
            return Promise.resolve('complete');
          },
        };
        globalThis.__shiftGamepadActuators[padIndex] = a;
      }
      return a;
    };
    const padProxy = new Proxy([], {
      get(_target, prop) {
        if (prop === 'length') return Math.max(4, globalThis.__shiftGamepadMeta.length);
        const idx = Number(prop);
        if (Number.isInteger(idx) && idx >= 0) {
          const g = globalThis.__shiftGamepadMeta[idx];
          const act = getActuator(idx);
          if (g && typeof g.id === "string") {
            return Object.assign({ index: idx, connected: true, vibrationActuator: act }, g, {
              vibrationActuator: act,
            });
          }
          return { id: "", index: idx, connected: false, vibrationActuator: act };
        }
        return Reflect.get(globalThis.__shiftGamepadMeta, prop);
      },
    });
    try {
      Object.defineProperty(navigator, 'getGamepads', {
        configurable: true,
        writable: true,
        value: () => padProxy,
      });
    } catch {
      try { navigator.getGamepads = () => padProxy; } catch {}
    }
  }
  globalThis.__shiftReader = (typeof FileReaderSync !== 'undefined') ? new FileReaderSync() : null;
  globalThis.__shiftChannel = new BroadcastChannel('shift-engine-bridge');
  globalThis.__shiftChannel.onmessage = (ev) => {
    const msg = ev.data;
    if (!msg || typeof msg !== 'object') return;
    if (msg.type === 'gamepads' && Array.isArray(msg.pads)) {
      globalThis.__shiftGamepadMeta = msg.pads;
      return;
    }
    if (msg.type === 'cancel') {
      globalThis.__shiftCancelled = true;
      return;
    }
    if (msg.type === 'quit') {
      if (typeof _shift_wgpu_request_quit === 'function') {
        _shift_wgpu_request_quit();
      }
      return;
    }
    if (msg.type === 'visibility') {
      if (typeof _shift_wgpu_set_tab_hidden === 'function') {
        _shift_wgpu_set_tab_hidden(msg.hidden ? 1 : 0);
      }
      return;
    }
    if (msg.type === 'resize') {
      if (msg.width > 0 && msg.height > 0 && typeof _shift_wgpu_set_canvas_size === 'function') {
        _shift_wgpu_set_canvas_size(msg.width | 0, msg.height | 0);
      }
      return;
    }
    if (globalThis.__shiftWaiters.length > 0) {
      const resolve = globalThis.__shiftWaiters.shift();
      resolve(msg);
    } else {
      globalThis.__shiftQueue.push(msg);
    }
  };
});

EM_JS(void, js_bridge_post_json, (const char* json_ptr), {
  try {
    if (!globalThis.__shiftChannel && typeof BroadcastChannel !== "undefined") {
      globalThis.__shiftChannel = new BroadcastChannel("shift-engine-bridge");
    }
    if (!globalThis.__shiftChannel) return;
    const obj = JSON.parse(UTF8ToString(json_ptr));
    globalThis.__shiftChannel.postMessage(obj);
  } catch (e) {
    console.error("[shift-bridge] post_json failed:", e);
  }
});

EM_JS(bool, js_bridge_poll_cancelled, (), {
  if (globalThis.__shiftCancelled) {
    globalThis.__shiftCancelled = false;
    return true;
  }
  return false;
});

EM_JS(void, js_bridge_clear_cancelled, (), {
  globalThis.__shiftCancelled = false;
});

// Waits asynchronously (via JSPI) for the next UI command on BroadcastChannel.
// Returns a malloc'd JSON string describing the command (and stashes any File object
// in globalThis.__shiftActiveFile for zero-copy FileReaderSync access).
EM_ASYNC_JS(char*, js_bridge_wait_command, (), {
  let msg;
  if (globalThis.__shiftQueue.length > 0) {
    msg = globalThis.__shiftQueue.shift();
  } else {
    msg = await new Promise((resolve) => {
      globalThis.__shiftWaiters.push(resolve);
    });
  }
  globalThis.__shiftActiveFile = msg.file || null;
  const meta = {
    type: String(msg.type || ""),
    game_id: String(msg.game_id || ""),
    name: String(msg.name || (msg.file ? msg.file.name : "")),
    file_size: msg.file ? Number(msg.file.size) : 0,
    preset: String(msg.preset || "saved"),
    resolution: String(msg.resolution || "saved"),
    aa: String(msg.aa || "saved"),
    width: Number(msg.width || 1280),
    height: Number(msg.height || 720),
    media_only: msg.media_only !== false,
    skip_title: Boolean(msg.skip_title),
    keep_saves: msg.keep_saves !== false,
  };
  const s = JSON.stringify(meta);
  const len = lengthBytesUTF8(s) + 1;
  const ptr = _malloc(len);
  stringToUTF8(s, ptr, len);
  return ptr;
});

// Zero-copy slice read from globalThis.__shiftActiveFile directly into WASM heap.
EM_JS(int, js_read_active_file_slice, (double offset, void* dst, uint32_t len), {
  const file = globalThis.__shiftActiveFile;
  if (!file) return -1;
  try {
    const blob = file.slice(offset, offset + len);
    if (!globalThis.__shiftReader) return -2;
    const ab = globalThis.__shiftReader.readAsArrayBuffer(blob);
    const u8 = new Uint8Array(ab);
    if (u8.byteLength < len) return -3;
    HEAPU8.set(u8.subarray(0, len), dst);
    return len;
  } catch (e) {
    console.error('[shift-bridge] FileReaderSync slice error at', offset, len, e);
    return -4;
  }
});

EM_JS(void, js_release_active_file, (), {
  globalThis.__shiftActiveFile = null;
});

// Minimal JSON field extractors for command metadata emitted by js_bridge_wait_command.
std::string json_get_str(const std::string& json, const char* key) {
  const std::string needle = std::string("\"") + key + "\":\"";
  size_t pos = json.find(needle);
  if (pos == std::string::npos) return {};
  pos += needle.size();
  std::string out;
  while (pos < json.size() && json[pos] != '"') {
    if (json[pos] == '\\' && pos + 1 < json.size()) {
      ++pos;
    }
    out.push_back(json[pos++]);
  }
  return out;
}

double json_get_num(const std::string& json, const char* key, double def = 0.0) {
  const std::string needle = std::string("\"") + key + "\":";
  size_t pos = json.find(needle);
  if (pos == std::string::npos) return def;
  pos += needle.size();
  char* end = nullptr;
  const double v = std::strtod(json.c_str() + pos, &end);
  return (end != json.c_str() + pos) ? v : def;
}

bool json_get_bool(const std::string& json, const char* key, bool def = false) {
  const std::string needle = std::string("\"") + key + "\":";
  size_t pos = json.find(needle);
  if (pos == std::string::npos) return def;
  pos += needle.size();
  if (json.compare(pos, 4, "true") == 0) return true;
  if (json.compare(pos, 5, "false") == 0) return false;
  return def;
}

void post_progress(const char* phase, float fraction, const std::string& label, const std::string& detail,
                   uint64_t bytes_done = 0, uint64_t bytes_total = 0) {
  std::ostringstream ss;
  ss << "{\"type\":\"progress\","
     << "\"phase\":\"" << phase << "\","
     << "\"fraction\":" << fraction << ","
     << "\"label\":\"" << json_escape(label) << "\","
     << "\"detail\":\"" << json_escape(detail) << "\","
     << "\"bytes_done\":" << bytes_done << ","
     << "\"bytes_total\":" << bytes_total << "}";
  js_bridge_post_json(ss.str().c_str());
}

void post_log(const std::string& line) {
  const std::string msg = "{\"type\":\"log\",\"line\":\"" + json_escape(line) + "\"}";
  js_bridge_post_json(msg.c_str());
}

std::string build_saves_json(const setup::storage::TitleStoragePaths& tp) {
  const fs::path& user_dir = tp.saves_dir;
  profile::profiles::Manager pm(user_dir, user_dir / "drive");
  pm.load(nullptr);
  const auto& active = pm.active();
  drive::DriveSave save;
  std::string err;
  const bool has_save = drive::read_save(active.save_dir / "save.txt", save, &err);
  std::ostringstream ss;
  ss << "{\"has_save\":" << (has_save ? "true" : "false")
     << ",\"profile\":\"" << json_escape(active.name) << "\""
     << ",\"car\":\"" << json_escape(has_save ? save.car : "") << "\""
     << ",\"credits\":" << (has_save ? save.credits : 0)
     << ",\"garage_cars\":" << (has_save ? save.garage.size() : 0)
     << ",\"level\":" << (has_save ? save.level : 0) << "}";
  return ss.str();
}

std::string build_titles_summary_json() {
  std::ostringstream ss;
  ss << "[";
  for (size_t i = 0; i < kSupportedTitles.size(); ++i) {
    if (i > 0) ss << ",";
    const std::string id(kSupportedTitles[i]);
    const auto tp = setup::storage::resolve_opfs_title_paths(id);
    const auto st = setup::baker::inspect_library(tp.play_dir, tp.state_dir);
    ss << "{\"id\":\"" << id << "\","
       << "\"name\":\"" << json_escape(setup::title_display_name(id)) << "\","
       << "\"default_world\":\"" << json_escape(setup::title_default_world(id)) << "\","
       << "\"opfs_root\":\"" << json_escape(carview::opfs_root_for_title(id)) << "\","
       << "\"has_disc\":" << (st.has_game_disc ? "true" : "false") << ","
       << "\"ready\":" << (st.ready_to_play ? "true" : "false") << ","
       << "\"disc_car_count\":" << st.disc_car_count << "}";
  }
  ss << "]";
  return ss.str();
}

std::string probe_gpu_json() {
  std::string adapter_name = "WebGPU";
  bool bc = false;
  bool depth_clip = false;
  bool ok = false;

  VkInstance inst = VK_NULL_HANDLE;
  VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  if (vkCreateInstance(&ici, nullptr, &inst) == VK_SUCCESS && inst) {
    uint32_t count = 1;
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    if (vkEnumeratePhysicalDevices(inst, &count, &pd) == VK_SUCCESS && count > 0 && pd) {
      VkPhysicalDeviceProperties props{};
      VkPhysicalDeviceFeatures feats{};
      vkGetPhysicalDeviceProperties(pd, &props);
      vkGetPhysicalDeviceFeatures(pd, &feats);
      adapter_name = props.deviceName;
      bc = (feats.textureCompressionBC != VK_FALSE);
      depth_clip = (feats.depthClamp != VK_FALSE);
      ok = true;
    }
    vkDestroyInstance(inst, nullptr);
  }
  std::ostringstream ss;
  ss << "{\"supported\":" << (ok ? "true" : "false")
     << ",\"adapter\":\"" << json_escape(adapter_name) << "\""
     << ",\"bc_compression\":" << (bc ? "true" : "false")
     << ",\"depth_clip\":" << (depth_clip ? "true" : "false") << "}";
  return ss.str();
}

void post_status(const char* event_type, const std::string& gpu_json) {
  const auto tp = active_title_paths();
  const auto st = setup::baker::inspect_library(tp.play_dir, tp.state_dir);
  const std::string lib_json = setup::baker::library_status_to_json(st);
  const std::string save_json = build_saves_json(tp);
  const std::string titles_json = build_titles_summary_json();
  std::error_code sec;
  const bool has_settings = fs::is_regular_file(tp.saves_dir / "settings.txt", sec) ||
                            fs::is_regular_file(tp.config_dir / "settings.txt", sec);

  std::ostringstream ss;
  ss << "{\"type\":\"" << event_type << "\","
     << "\"active_game_id\":\"" << json_escape(g_active_game_id) << "\","
     << "\"opfs_root\":\"" << json_escape(carview::opfs_root_for_title(g_active_game_id)) << "\","
     << "\"persistent\":" << (g_opfs_persistent.load() ? "true" : "false") << ","
     << "\"has_settings\":" << (has_settings ? "true" : "false") << ","
     << "\"gpu\":" << gpu_json << ","
     << "\"library\":" << lib_json << ","
     << "\"saves\":" << save_json << ","
     << "\"titles\":" << titles_json << "}";
  js_bridge_post_json(ss.str().c_str());
}

void mount_opfs_once() {
  if (g_opfs_mounted.exchange(true)) return;
  const char* mount_root = setup::storage::kOpfsBaseMount;
  backend_t opfs = wasmfs_create_opfs_backend();
  if (opfs && wasmfs_create_directory(mount_root, 0777, opfs) == 0) {
    g_opfs_persistent.store(true);
    std::printf("web: mounted persistent OPFS backend at %s\n", mount_root);
  } else {
    backend_t mem = wasmfs_create_memory_backend();
    wasmfs_create_directory(mount_root, 0777, mem);
    g_opfs_persistent.store(false);
    std::fprintf(stderr, "web: OPFS unavailable, using volatile memory filesystem at %s\n", mount_root);
  }
  sync_title_env(active_title_paths());
}

std::unique_ptr<setup::StreamReader> make_active_file_reader(uint64_t file_size) {
  return setup::StreamReader::from_callback(
      file_size, [file_size](uint64_t offset, void* dst, size_t len, std::string* error) -> bool {
        if (offset + len > file_size) {
          if (error) *error = "read past end of browser file";
          return false;
        }
        // Read in <= 16 MiB chunks so FileReaderSync keeps peak scratch memory tiny.
        constexpr size_t kMaxChunk = 16u * 1024u * 1024u;
        size_t done = 0;
        auto* out = static_cast<uint8_t*>(dst);
        while (done < len) {
          const uint32_t step = uint32_t(std::min(kMaxChunk, len - done));
          const int rc = js_read_active_file_slice(double(offset + done), out + done, step);
          if (rc != int(step)) {
            if (error) *error = "browser FileReaderSync failed (rc=" + std::to_string(rc) + ")";
            return false;
          }
          done += step;
        }
        return true;
      });
}

void handle_import_iso(const std::string& name, uint64_t file_size, bool media_only, const std::string& gpu_json) {
  g_cancel.store(false);
  js_bridge_clear_cancelled();

  post_log("Opening Xbox 360 ISO stream: " + name + " (" + std::to_string(file_size / (1024ull * 1024ull)) + " MiB)");
  post_progress("extract", 0.0f, "Inspecting ISO partition & title", name, 0, file_size);

  auto reader = make_active_file_reader(file_size);

  // Fingerprint the dropped ISO before extracting so FH1, FH2, FM3, and FM4
  // always land in their own isolated /shift-opfs/games/<game_id>/ storage root.
  const setup::TitleFingerprint fp = setup::fingerprint_iso(*reader, name);
  if (!fp.game_id.empty()) {
    select_active_game(fp.game_id);
    post_log("Detected title: " + fp.summary + " -> " + carview::opfs_root_for_title(g_active_game_id));
  }
  const auto tp = active_title_paths();
  sync_title_env(tp);

  setup::xiso::ExtractOptions xopts;
  xopts.media_only = fp.is_content_install_disc ? false : media_only;
  xopts.skip_xex = true;
  xopts.overwrite_existing = false;  // Resumable if browser tab was previously interrupted!
  xopts.chunk_bytes = 4 * 1024 * 1024;
  xopts.writer_threads = 2;  // Parallel OPFS writers while pthread streams ISO sequentially.

  const fs::path extract_dest = fp.is_content_install_disc ? (tp.play_dir / "disc2") : tp.game_dir;
  auto last_emit = std::chrono::steady_clock::now();
  setup::xiso::ExtractReport xrep;
  auto xcb = [&](const setup::xiso::Progress& p) {
    if (js_bridge_poll_cancelled()) g_cancel.store(true);
    const auto now = std::chrono::steady_clock::now();
    const float frac = p.bytes_total > 0 ? float(double(p.bytes_done) / double(p.bytes_total)) : 0.0f;
    if (frac <= 0.0f || frac >= 1.0f || (now - last_emit) >= std::chrono::milliseconds(90)) {
      last_emit = now;
      post_progress("extract", frac * 0.85f,
                    fp.is_content_install_disc ? "Extracting Disc 2 content packages" : "Extracting game files from ISO",
                    p.current_file, p.bytes_done, p.bytes_total);
    }
  };

  const bool xok = setup::xiso::extract_iso(*reader, extract_dest, xopts, xcb, &g_cancel, xrep);
  js_release_active_file();

  if (!xok) {
    std::ostringstream ss;
    ss << "{\"type\":\"import_done\",\"ok\":false,\"cancelled\":" << (xrep.cancelled ? "true" : "false")
       << ",\"game_id\":\"" << json_escape(g_active_game_id) << "\""
       << ",\"opfs_root\":\"" << json_escape(carview::opfs_root_for_title(g_active_game_id)) << "\""
       << ",\"error\":\"" << json_escape(xrep.error) << "\"}";
    js_bridge_post_json(ss.str().c_str());
    post_status("status", gpu_json);
    return;
  }

  post_log("Extracted " + std::to_string(xrep.files_extracted) + " files (" + xrep.partition.format_label +
           ", skipped " + std::to_string(xrep.files_skipped) + " existing)");

  if (fp.is_content_install_disc) {
    setup::stfs::InstallTargets d2_targets{tp.play_dir, tp.state_dir, name};
    auto d2_cb = [&](const setup::stfs::Progress& p) {
      if (js_bridge_poll_cancelled()) g_cancel.store(true);
      const float frac = p.bytes_total > 0 ? float(double(p.bytes_done) / double(p.bytes_total)) : 0.0f;
      post_progress("stfs", 0.85f + frac * 0.15f, "Installing Disc 2 STFS packages", p.current_file, p.bytes_done,
                    p.bytes_total);
    };
    const auto d2_rep = setup::install_disc2_directory(extract_dest, d2_targets, d2_cb, &g_cancel);
    std::ostringstream ss;
    ss << "{\"type\":\"import_done\","
       << "\"ok\":" << (d2_rep.ok ? "true" : "false") << ","
       << "\"cancelled\":false,"
       << "\"game_id\":\"" << json_escape(g_active_game_id) << "\","
       << "\"display_name\":\"" << json_escape(fp.display_name) << "\","
       << "\"opfs_root\":\"" << json_escape(carview::opfs_root_for_title(g_active_game_id)) << "\","
       << "\"is_content_install_disc\":true,"
       << "\"format\":\"" << json_escape(xrep.partition.format_label) << "\","
       << "\"files_extracted\":" << xrep.files_extracted << ","
       << "\"world_index_ready\":true,"
       << "\"error\":\"" << json_escape(d2_rep.error) << "\"}";
    js_bridge_post_json(ss.str().c_str());
    post_status("status", gpu_json);
    return;
  }

  // Run zero-bake direct-from-disc setup (builds world index for FH1 + play.txt for all titles).
  setup::baker::BakeOptions bopts;
  bopts.game_root = tp.game_dir;
  bopts.state_root = tp.state_dir;
  bopts.play_dir = tp.play_dir;
  bopts.mode = setup::baker::BakeMode::kFastStart;
  bopts.resume = true;
  bopts.bake_cars = false;    // Zero-bake direct-from-disc: cars load directly from extracted media/!
  bopts.bake_sounds = false;  // In-process XMA2 decodes on-the-fly in WASM!
  bopts.require_world_index = (g_active_game_id == "fh1");

  setup::baker::BakeReport brep;
  auto bcb = [&](const setup::baker::BakeProgress& p) {
    if (js_bridge_poll_cancelled()) g_cancel.store(true);
    post_progress("index", 0.85f + p.overall_fraction * 0.15f, p.stage_label, p.detail);
  };
  auto blog = [&](const std::string& line) { post_log(line); };

  const bool bok = setup::baker::run_on_device_bake(bopts, bcb, blog, &g_cancel, brep);

  std::ostringstream ss;
  ss << "{\"type\":\"import_done\","
     << "\"ok\":" << (bok ? "true" : "false") << ","
     << "\"cancelled\":" << (brep.cancelled ? "true" : "false") << ","
     << "\"game_id\":\"" << json_escape(g_active_game_id) << "\","
     << "\"display_name\":\"" << json_escape(fp.display_name.empty() ? setup::title_display_name(g_active_game_id) : fp.display_name) << "\","
     << "\"opfs_root\":\"" << json_escape(carview::opfs_root_for_title(g_active_game_id)) << "\","
     << "\"is_content_install_disc\":false,"
     << "\"format\":\"" << json_escape(xrep.partition.format_label) << "\","
     << "\"files_extracted\":" << xrep.files_extracted << ","
     << "\"world_index_ready\":" << (brep.world_index_ready ? "true" : "false") << ","
     << "\"error\":\"" << json_escape(brep.error) << "\"}";
  js_bridge_post_json(ss.str().c_str());
  post_status("status", gpu_json);
}

void handle_import_stfs(const std::string& name, uint64_t file_size, const std::string& gpu_json) {
  g_cancel.store(false);
  js_bridge_clear_cancelled();

  const auto tp = active_title_paths();
  sync_title_env(tp);
  post_log("Installing STFS package for " + g_active_game_id + ": " + name);
  auto reader = make_active_file_reader(file_size);
  setup::stfs::InstallTargets targets;
  targets.play_dir = tp.play_dir;
  targets.state_dir = tp.state_dir;
  targets.suggested_name = name;

  setup::stfs::InstallReport rep;
  auto cb = [&](const setup::stfs::Progress& p) {
    if (js_bridge_poll_cancelled()) g_cancel.store(true);
    const float frac = p.bytes_total > 0 ? float(double(p.bytes_done) / double(p.bytes_total)) : 0.0f;
    post_progress("stfs", frac, "Installing " + name, p.current_file, p.bytes_done, p.bytes_total);
  };
  const bool ok = setup::stfs::install_package(*reader, targets, cb, &g_cancel, rep);
  js_release_active_file();

  std::ostringstream ss;
  ss << "{\"type\":\"stfs_done\",\"ok\":" << (ok ? "true" : "false")
     << ",\"game_id\":\"" << json_escape(g_active_game_id) << "\""
     << ",\"display_name\":\"" << json_escape(rep.display_name) << "\""
     << ",\"kind\":\"" << setup::stfs::package_kind_name(rep.kind) << "\""
     << ",\"files_extracted\":" << rep.files_extracted
     << ",\"error\":\"" << json_escape(rep.error) << "\"}";
  js_bridge_post_json(ss.str().c_str());
  post_status("status", gpu_json);
}

void handle_import_save_zip(const std::string& name, uint64_t file_size, const std::string& gpu_json) {
  constexpr uint64_t kMaxSaveZipBytes = 64ull * 1024ull * 1024ull;
  if (file_size == 0 || file_size > kMaxSaveZipBytes) {
    js_release_active_file();
    js_bridge_post_json(
        "{\"type\":\"save_import_done\",\"ok\":false,\"error\":\"Save archive must be between 1 B and 64 MiB\"}");
    return;
  }
  auto reader = make_active_file_reader(file_size);
  std::vector<uint8_t> bytes;
  std::string err;
  const bool rok = reader->read_at(0, size_t(file_size), bytes, &err);
  js_release_active_file();
  if (!rok) {
    const std::string msg = "{\"type\":\"save_import_done\",\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
    js_bridge_post_json(msg.c_str());
    return;
  }

  const auto tp = active_title_paths();
  sync_title_env(tp);
  std::error_code ec;
  const fs::path tmp_dir = tp.saves_dir / ".tmp_save_import";
  fs::remove_all(tmp_dir, ec);
  fs::create_directories(tmp_dir, ec);
  const std::string safe_name = fs::path(name).filename().string();
  const fs::path tmp_zip = tmp_dir / (safe_name.empty() ? "save.zip" : safe_name);
  {
    std::ofstream out(tmp_zip, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
  }

  profile::profiles::Manager pm(tp.saves_dir, tp.saves_dir / "drive");
  pm.load(nullptr);
  const auto& active = pm.active();

  profile::import::Options opts;
  opts.save_dir = active.save_dir;
  opts.replace_existing = true;
  opts.v4_available = fs::is_regular_file(tp.state_dir / "title-update-v4" / "media.zip", ec);
  opts.backups.save_dir = active.save_dir;
  opts.backups.backups_dir = tp.saves_dir / "backups" / "saves";

  const auto res = profile::import::run(tmp_zip, opts);
  fs::remove_all(tmp_dir, ec);

  std::ostringstream ss;
  ss << "{\"type\":\"save_import_done\",\"ok\":" << (res.ok ? "true" : "false")
     << ",\"game_id\":\"" << json_escape(g_active_game_id) << "\""
     << ",\"credits\":" << res.credits
     << ",\"garage_cars\":" << res.garage_cars
     << ",\"car\":\"" << json_escape(res.car) << "\""
     << ",\"error\":\"" << json_escape(res.error) << "\"}";
  js_bridge_post_json(ss.str().c_str());
  post_status("status", gpu_json);
}

void handle_export_save() {
  const auto tp = active_title_paths();
  profile::profiles::Manager pm(tp.saves_dir, tp.saves_dir / "drive");
  pm.load(nullptr);
  const fs::path sp = pm.active().save_dir / "save.txt";
  std::ifstream in(sp, std::ios::binary);
  if (!in) {
    js_bridge_post_json("{\"type\":\"save_export\",\"ok\":false,\"error\":\"No save file found yet\"}");
    return;
  }
  std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const std::string filename = "shift-engine-" + g_active_game_id + "-save.txt";
  const std::string msg =
      "{\"type\":\"save_export\",\"ok\":true,\"game_id\":\"" + json_escape(g_active_game_id) +
      "\",\"filename\":\"" + json_escape(filename) + "\",\"content\":\"" + json_escape(content) + "\"}";
  js_bridge_post_json(msg.c_str());
}

void handle_clear_storage(bool keep_saves, const std::string& gpu_json) {
  const auto tp = active_title_paths();
  std::error_code ec;
  fs::remove_all(tp.play_dir, ec);
  fs::remove_all(tp.state_dir, ec);
  fs::remove_all(tp.cache_dir, ec);
  fs::remove_all(tp.bakes_dir, ec);
  if (!keep_saves) fs::remove_all(tp.saves_dir, ec);
  sync_title_env(tp);
  post_log(keep_saves ? ("Cleared " + g_active_game_id + " game files from browser OPFS (saves kept)")
                      : ("Cleared all " + g_active_game_id + " browser OPFS storage"));
  post_status("status", gpu_json);
}

}  // namespace

extern "C" void shift_bridge_cancel(void) {
  g_cancel.store(true, std::memory_order_relaxed);
}

namespace carview {

int run_web_shell() {
  mount_opfs_once();
  js_main_rumble_bridge_init();
  js_bridge_init();

  const std::string gpu_json = probe_gpu_json();
  post_status("ready", gpu_json);

  for (;;) {
    char* raw = js_bridge_wait_command();
    if (!raw) continue;
    std::string cmd(raw);
    std::free(raw);

    const std::string type = json_get_str(cmd, "type");
    const std::string req_game_id = json_get_str(cmd, "game_id");
    if (!req_game_id.empty()) {
      select_active_game(req_game_id);
    }

    if (type == "inspect") {
      post_status("status", gpu_json);
    } else if (type == "select_game") {
      post_log("Selected title: " + std::string(setup::title_display_name(g_active_game_id)) + " (" +
               carview::opfs_root_for_title(g_active_game_id) + ")");
      post_status("status", gpu_json);
    } else if (type == "import_iso") {
      const std::string name = json_get_str(cmd, "name");
      const uint64_t fsz = uint64_t(json_get_num(cmd, "file_size", 0.0));
      const bool media_only = json_get_bool(cmd, "media_only", true);
      handle_import_iso(name, fsz, media_only, gpu_json);
    } else if (type == "import_stfs") {
      const std::string name = json_get_str(cmd, "name");
      const uint64_t fsz = uint64_t(json_get_num(cmd, "file_size", 0.0));
      handle_import_stfs(name, fsz, gpu_json);
    } else if (type == "import_save_zip") {
      const std::string name = json_get_str(cmd, "name");
      const uint64_t fsz = uint64_t(json_get_num(cmd, "file_size", 0.0));
      handle_import_save_zip(name, fsz, gpu_json);
    } else if (type == "export_save") {
      handle_export_save();
    } else if (type == "clear_storage") {
      const bool keep_saves = json_get_bool(cmd, "keep_saves", true);
      handle_clear_storage(keep_saves, gpu_json);
    } else if (type == "launch") {
      const uint32_t w = uint32_t(std::max(320.0, json_get_num(cmd, "width", 1280.0)));
      const uint32_t h = uint32_t(std::max(240.0, json_get_num(cmd, "height", 720.0)));
      const std::string preset = json_get_str(cmd, "preset");
      const std::string resolution = json_get_str(cmd, "resolution");
      const std::string aa = json_get_str(cmd, "aa");
      const bool skip_title = json_get_bool(cmd, "skip_title", false);

      const auto tp = active_title_paths();
      sync_title_env(tp);
      shift_wgpu_set_canvas_size(w, h);
      shift_wgpu_set_tab_hidden(0);
      js_bridge_post_json("{\"type\":\"launching\"}");

      // Never pass the browser canvas dimensions as --size; canvas pixels are tracked
      // dynamically via shift_wgpu_set_canvas_size, while --size controls only the
      // internal 3D render resolution (Resolution in Video Settings).
      std::vector<std::string> args = {
          "carview",
          "--drive",
          "--game",
          g_active_game_id,
          "--play",
          tp.play_dir.generic_string(),
      };
      if (g_active_game_id != "fh1") {
        args.push_back("--game-dir");
        args.push_back(tp.game_dir.generic_string());
      }
      {
        profile::profiles::Manager pm(tp.saves_dir, tp.saves_dir / "drive");
        pm.load(nullptr);
        args.push_back("--save");
        args.push_back((pm.active().save_dir / "save.txt").generic_string());
      }
      if (!preset.empty() && preset != "saved") {
        args.push_back("--preset");
        args.push_back(preset);
      }
      if (!resolution.empty() && resolution != "saved") {
        if (resolution == "auto") {
          args.push_back("--size");
          args.push_back("auto");
        } else if (resolution == "960x540") {
          args.push_back("--size");
          args.push_back("960x540");
          args.push_back("--output");
          args.push_back("cas");
        } else {
          args.push_back("--size");
          args.push_back(resolution);
        }
      }
      if (!aa.empty() && aa != "saved") {
        if (aa == "fxaa") {
          args.push_back("--msaa");
          args.push_back("1");
          args.push_back("--aa");
          args.push_back("fxaa");
        } else if (aa == "msaa4") {
          args.push_back("--msaa");
          args.push_back("4");
          args.push_back("--aa");
          args.push_back("off");
        } else if (aa == "off") {
          args.push_back("--msaa");
          args.push_back("1");
          args.push_back("--aa");
          args.push_back("off");
        }
      }
      if (skip_title) args.push_back("--no-title");

      std::vector<char*> argv;
      argv.reserve(args.size() + 1);
      for (auto& a : args) argv.push_back(a.data());
      argv.push_back(nullptr);

      const int rc = carview::run_drive(int(args.size()), argv.data());
      std::ostringstream ss;
      ss << "{\"type\":\"exited\",\"code\":" << rc << "}";
      js_bridge_post_json(ss.str().c_str());
      post_status("status", gpu_json);
    }
  }
  return 0;
}

}  // namespace carview

#endif  // __EMSCRIPTEN__
