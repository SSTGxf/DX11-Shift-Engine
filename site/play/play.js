// Shift Engine Standalone WebGPU Launcher (/play)
// Coordinates Cross-Origin Isolation, WebGPU capability checks, OPFS storage,
// zero-copy .iso / STFS / save import via BroadcastChannel, and full-viewport canvas launch.

const $ = (id) => document.getElementById(id);

const ui = {
  stage: $("stage"),
  canvas: $("canvas"),
  launcher: $("launcher"),
  hudGpuTag: $("hud-gpu-tag"),
  capGpu: $("cap-gpu"),
  capCoi: $("cap-coi"),
  capStorage: $("cap-storage"),
  capPad: $("cap-pad"),
  alertBox: $("alert-box"),
  mainHeading: $("main-heading"),
  libBadge: $("lib-badge"),
  readyBox: $("ready-box"),
  readyDisc: $("ready-disc"),
  readyCars: $("ready-cars"),
  readySave: $("ready-save"),
  dropzone: $("dropzone"),
  isoInput: $("iso-input"),
  progressBox: $("progress-box"),
  progressLabel: $("progress-label"),
  progressPct: $("progress-pct"),
  progressFill: $("progress-fill"),
  progressDetail: $("progress-detail"),
  progressSpeed: $("progress-speed"),
  btnPlay: $("btn-play"),
  btnReimport: $("btn-reimport"),
  btnCancel: $("btn-cancel"),
  btnStfs: $("btn-stfs"),
  stfsInput: $("stfs-input"),
  btnImportSave: $("btn-import-save"),
  btnExportSave: $("btn-export-save"),
  saveInput: $("save-input"),
  btnClear: $("btn-clear"),
  optPreset: $("opt-preset"),
  optScale: $("opt-scale"),
  optMsaa: $("opt-msaa"),
  optSkipTitle: $("opt-skip-title"),
  logOutput: $("log-output"),
  logDrawer: $("log-drawer"),
  btnControls: $("btn-controls"),
  btnFullscreen: $("btn-fullscreen"),
  btnExitGame: $("btn-exit-game"),
  controlsModal: $("controls-modal"),
  btnCloseControls: $("btn-close-controls"),
};

const channel = new BroadcastChannel("shift-engine-bridge");
let wasmModule = null;
let engineReady = false;
let busy = false;
let inGame = false;
let importStartTime = 0;

function appendLog(line) {
  const ts = new Date().toLocaleTimeString([], { hour12: false });
  ui.logOutput.textContent += `[${ts}] ${line}\n`;
  ui.logOutput.scrollTop = ui.logOutput.scrollHeight;
}

function showAlert(msg, isError = false) {
  ui.alertBox.textContent = msg;
  ui.alertBox.classList.toggle("error", isError);
  ui.alertBox.classList.remove("hidden");
}

function hideAlert() {
  ui.alertBox.classList.add("hidden");
}

function fmtBytes(bytes) {
  if (!Number.isFinite(bytes) || bytes <= 0) return "0 B";
  const units = ["B", "KB", "MB", "GB"];
  let u = 0;
  let v = bytes;
  while (v >= 1024 && u < units.length - 1) {
    v /= 1024;
    u++;
  }
  return `${v.toFixed(u >= 2 ? 2 : 0)} ${units[u]}`;
}

async function refreshStorageEstimate() {
  if (!navigator.storage || !navigator.storage.estimate) {
    ui.capStorage.textContent = "OPFS unsupported";
    ui.capStorage.className = "cap-val warn";
    return;
  }
  try {
    if (navigator.storage.persist) {
      await navigator.storage.persist().catch(() => false);
    }
    const est = await navigator.storage.estimate();
    const used = est.usage || 0;
    const quota = est.quota || 0;
    ui.capStorage.textContent = `${fmtBytes(used)} / ${fmtBytes(quota)}`;
    ui.capStorage.className = quota >= 6 * 1024 ** 3 ? "cap-val ok" : "cap-val warn";
  } catch {
    ui.capStorage.textContent = "Available";
  }
}

function updateGamepadCap() {
  const pads = navigator.getGamepads ? Array.from(navigator.getGamepads()).filter(Boolean) : [];
  if (pads.length > 0) {
    ui.capPad.textContent = pads[0].id.slice(0, 28);
    ui.capPad.className = "cap-val ok";
  } else {
    ui.capPad.textContent = "Keyboard / Mouse";
    ui.capPad.className = "cap-val";
  }
}

window.addEventListener("gamepadconnected", updateGamepadCap);
window.addEventListener("gamepaddisconnected", updateGamepadCap);

let canvasTransferred = false;
function updateCanvasSize() {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = Math.max(320, Math.round(window.innerWidth * dpr));
  const h = Math.max(240, Math.round(window.innerHeight * dpr));
  if (!inGame && !canvasTransferred) {
    try {
      ui.canvas.width = w;
      ui.canvas.height = h;
    } catch {
      canvasTransferred = true;
    }
  }
  if (engineReady) {
    channel.postMessage({ type: "resize", width: w, height: h });
  }
  return { w, h };
}

window.addEventListener("resize", () => {
  if (inGame) updateCanvasSize();
});

function applyStatus(msg) {
  engineReady = true;
  if (msg.gpu) {
    if (msg.gpu.supported) {
      const label = msg.gpu.adapter || "WebGPU";
      ui.capGpu.textContent = label;
      ui.capGpu.className = "cap-val ok";
      ui.hudGpuTag.textContent = msg.gpu.bc_compression ? `${label} · BC` : label;
    } else {
      ui.capGpu.textContent = "Unavailable";
      ui.capGpu.className = "cap-val err";
      showAlert("WebGPU adapter initialization failed. Make sure hardware acceleration and WebGPU are enabled in your browser.", true);
    }
  }

  const lib = msg.library || {};
  const saves = msg.saves || {};
  const ready = Boolean(lib.ready_to_play);

  ui.btnStfs.disabled = !lib.has_game_disc;
  ui.btnImportSave.disabled = false;
  ui.btnExportSave.disabled = !saves.has_save;
  ui.btnClear.disabled = !lib.has_game_disc && !lib.has_world_index;

  if (ready) {
    ui.mainHeading.textContent = "Ready to Drive";
    ui.libBadge.textContent = lib.has_v4 ? "Ready · TU4" : "Ready · OPFS";
    ui.libBadge.className = "pill ok";
    ui.readyBox.classList.remove("hidden");
    ui.dropzone.classList.add("hidden");
    ui.readyCars.textContent = lib.disc_car_count ? `${lib.disc_car_count} cars (direct-from-disc)` : "All disc cars";
    ui.readySave.textContent = saves.has_save
      ? `${saves.credits.toLocaleString()} CR · ${saves.garage_cars} car(s)`
      : "New Career";
    ui.btnPlay.disabled = !msg.gpu?.supported || busy;
  } else {
    ui.mainHeading.textContent = "1. Import your disc image";
    ui.libBadge.textContent = lib.has_game_disc ? "Indexing required" : "No disc imported";
    ui.libBadge.className = "pill";
    ui.readyBox.classList.add("hidden");
    ui.dropzone.classList.remove("hidden");
  }
  refreshStorageEstimate();
}

channel.onmessage = (ev) => {
  const msg = ev.data;
  if (!msg || typeof msg !== "object") return;

  if (msg.type === "ready" || msg.type === "status") {
    appendLog(`Engine ${msg.type}: GPU=${msg.gpu?.adapter || "n/a"}, OPFS=${msg.persistent ? "persistent" : "volatile"}`);
    applyStatus(msg);
  } else if (msg.type === "log") {
    appendLog(msg.line || "");
  } else if (msg.type === "progress") {
    ui.progressBox.classList.remove("hidden");
    const pct = Math.max(0, Math.min(100, Math.round((msg.fraction || 0) * 100)));
    ui.progressLabel.textContent = msg.label || "Working…";
    ui.progressPct.textContent = `${pct}%`;
    ui.progressFill.style.width = `${pct}%`;
    ui.progressDetail.textContent = msg.detail || "";
    if (msg.bytes_total > 0 && importStartTime > 0) {
      const elapsed = Math.max(0.1, (performance.now() - importStartTime) / 1000);
      const rate = msg.bytes_done / elapsed;
      const eta = rate > 0 ? Math.max(0, (msg.bytes_total - msg.bytes_done) / rate) : 0;
      ui.progressSpeed.textContent = `${fmtBytes(rate)}/s · ETA ${Math.ceil(eta)}s`;
    } else {
      ui.progressSpeed.textContent = "";
    }
  } else if (msg.type === "import_done") {
    busy = false;
    ui.progressBox.classList.add("hidden");
    if (msg.ok) {
      hideAlert();
      appendLog(`ISO import complete (${msg.format}, ${msg.files_extracted} files extracted, world index ready).`);
    } else if (msg.cancelled) {
      showAlert("ISO import was cancelled. Previously extracted files were kept so you can resume anytime.");
    } else {
      showAlert(`ISO import failed: ${msg.error || "Unknown error"}`, true);
      appendLog(`ERROR: ${msg.error}`);
      ui.logDrawer.open = true;
    }
  } else if (msg.type === "stfs_done") {
    busy = false;
    ui.progressBox.classList.add("hidden");
    if (msg.ok) {
      hideAlert();
      appendLog(`Installed ${msg.display_name} (${msg.kind}, ${msg.files_extracted} files).`);
    } else {
      showAlert(`Package install failed: ${msg.error || "Unknown error"}`, true);
    }
  } else if (msg.type === "save_import_done") {
    busy = false;
    if (msg.ok) {
      hideAlert();
      appendLog(`Imported save (${msg.credits} CR, ${msg.garage_cars} cars, ${msg.car}).`);
    } else {
      showAlert(`Save import failed: ${msg.error || "Unknown error"}`, true);
    }
  } else if (msg.type === "save_export") {
    if (msg.ok) {
      const blob = new Blob([msg.content], { type: "text/plain;charset=utf-8" });
      const url = URL.createObjectURL(blob);
      const a = document.createElement("a");
      a.href = url;
      a.download = msg.filename || "shift-engine-save.txt";
      a.click();
      URL.revokeObjectURL(url);
      appendLog("Exported save file.");
    } else {
      showAlert(msg.error || "No save file to export.");
    }
  } else if (msg.type === "launching") {
    inGame = true;
    ui.launcher.classList.add("hidden");
    ui.stage.classList.add("active", "show-hud");
    ui.stage.setAttribute("aria-hidden", "false");
    ui.canvas.focus();
    setTimeout(() => ui.stage.classList.remove("show-hud"), 3000);
  } else if (msg.type === "exited") {
    inGame = false;
    ui.stage.classList.remove("active");
    ui.stage.setAttribute("aria-hidden", "true");
    ui.launcher.classList.remove("hidden");
    appendLog(`Engine session ended (exit code ${msg.code}).`);
  }
};

function startIsoImport(file) {
  if (!file || busy || !engineReady) return;
  hideAlert();
  busy = true;
  importStartTime = performance.now();
  ui.progressBox.classList.remove("hidden");
  ui.progressLabel.textContent = "Inspecting Xbox 360 ISO…";
  ui.progressPct.textContent = "0%";
  ui.progressFill.style.width = "0%";
  ui.progressDetail.textContent = file.name;
  ui.progressSpeed.textContent = "";
  channel.postMessage({ type: "import_iso", file, name: file.name, media_only: true });
}

// Dropzone interactions
ui.dropzone.addEventListener("click", () => ui.isoInput.click());
ui.dropzone.addEventListener("keydown", (e) => {
  if (e.key === "Enter" || e.key === " ") {
    e.preventDefault();
    ui.isoInput.click();
  }
});
ui.dropzone.addEventListener("dragover", (e) => {
  e.preventDefault();
  ui.dropzone.classList.add("dragover");
});
ui.dropzone.addEventListener("dragleave", () => ui.dropzone.classList.remove("dragover"));
ui.dropzone.addEventListener("drop", (e) => {
  e.preventDefault();
  ui.dropzone.classList.remove("dragover");
  const file = e.dataTransfer?.files?.[0];
  if (file) startIsoImport(file);
});
ui.isoInput.addEventListener("change", () => {
  const file = ui.isoInput.files?.[0];
  ui.isoInput.value = "";
  if (file) startIsoImport(file);
});

ui.btnReimport.addEventListener("click", () => ui.isoInput.click());
ui.btnCancel.addEventListener("click", () => {
  if (wasmModule && typeof wasmModule._shift_bridge_cancel === "function") {
    wasmModule._shift_bridge_cancel();
  }
  channel.postMessage({ type: "cancel" });
});

ui.btnStfs.addEventListener("click", () => ui.stfsInput.click());
ui.stfsInput.addEventListener("change", () => {
  const file = ui.stfsInput.files?.[0];
  ui.stfsInput.value = "";
  if (!file || busy || !engineReady) return;
  busy = true;
  importStartTime = performance.now();
  channel.postMessage({ type: "import_stfs", file, name: file.name });
});

ui.btnImportSave.addEventListener("click", () => ui.saveInput.click());
ui.saveInput.addEventListener("change", () => {
  const file = ui.saveInput.files?.[0];
  ui.saveInput.value = "";
  if (!file || busy || !engineReady) return;
  busy = true;
  channel.postMessage({ type: "import_save_zip", file, name: file.name });
});
ui.btnExportSave.addEventListener("click", () => channel.postMessage({ type: "export_save" }));
ui.btnClear.addEventListener("click", () => {
  if (!confirm("Clear extracted game files from browser storage? Your career save will be kept.")) return;
  channel.postMessage({ type: "clear_storage", keep_saves: true });
});

ui.btnPlay.addEventListener("click", () => {
  if (!engineReady || busy) return;
  // Resume WebAudio on user gesture so SDL3 audio starts cleanly.
  try {
    const AudioCtx = window.AudioContext || window.webkitAudioContext;
    if (AudioCtx) {
      const ctx = new AudioCtx();
      ctx.resume().finally(() => ctx.close().catch(() => {}));
    }
  } catch {}

  const { w, h } = updateCanvasSize();
  channel.postMessage({
    type: "launch",
    preset: ui.optPreset.value,
    render_scale: Number(ui.optScale.value),
    msaa: Number(ui.optMsaa.value),
    skip_title: ui.optSkipTitle.checked,
    width: w,
    height: h,
  });
});

ui.btnFullscreen.addEventListener("click", () => {
  if (!document.fullscreenElement) {
    ui.stage.requestFullscreen?.().catch(() => {});
  } else {
    document.exitFullscreen?.().catch(() => {});
  }
});
ui.btnControls.addEventListener("click", () => ui.controlsModal.showModal());
ui.btnCloseControls.addEventListener("click", () => ui.controlsModal.close());
ui.btnExitGame.addEventListener("click", () => {
  if (confirm("Exit gameplay and return to the launcher?")) {
    window.location.reload();
  }
});

// Boot sequence
async function boot() {
  refreshStorageEstimate();
  updateGamepadCap();

  // Check Cross-Origin Isolation
  if (window.crossOriginIsolated) {
    ui.capCoi.textContent = `${navigator.hardwareConcurrency || 4} workers ready`;
    ui.capCoi.className = "cap-val ok";
  } else {
    ui.capCoi.textContent = "Reloading with COI…";
    ui.capCoi.className = "cap-val warn";
    showAlert("Cross-Origin Isolation (SharedArrayBuffer) is required for WebAssembly pthreads and OPFS. Reload this page once if the service worker just registered.");
  }

  // Check WebGPU browser support
  if (!("gpu" in navigator)) {
    ui.capGpu.textContent = "Not supported";
    ui.capGpu.className = "cap-val err";
    ui.libBadge.textContent = "WebGPU required";
    ui.libBadge.className = "pill warn";
    showAlert("Your browser does not expose navigator.gpu (WebGPU). Use Chrome 113+, Edge 113+, Safari 18+, or Firefox with WebGPU enabled.", true);
    return;
  }

  try {
    const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
    if (!adapter) {
      ui.capGpu.textContent = "No adapter";
      ui.capGpu.className = "cap-val err";
      showAlert("WebGPU is enabled, but no compatible GPU adapter was found on this device.", true);
      return;
    }
    const info = adapter.info || {};
    ui.capGpu.textContent = info.device || info.description || "WebGPU Ready";
    ui.capGpu.className = "cap-val ok";
  } catch (e) {
    appendLog(`WebGPU precheck warning: ${e}`);
  }

  if (!window.crossOriginIsolated) return;

  // Load Emscripten WASM module (shift_engine.js + shift_engine.wasm)
  appendLog("Loading Shift Engine WebAssembly module…");
  try {
    const scriptUrl = new URL("shift_engine.js", window.location.href).href;
    const probe = await fetch(scriptUrl, { method: "HEAD" });
    if (!probe.ok) {
      ui.libBadge.textContent = "WASM bundle not built";
      ui.libBadge.className = "pill warn";
      showAlert("The WebAssembly bundle (shift_engine.js / shift_engine.wasm) is not present in this local docs build. Build with Emscripten or visit the deployed GitHub Pages /play/ site.");
      return;
    }

    await new Promise((resolve, reject) => {
      const s = document.createElement("script");
      s.src = scriptUrl;
      s.onload = resolve;
      s.onerror = () => reject(new Error("Failed to load shift_engine.js"));
      document.head.appendChild(s);
    });

    if (typeof window.createShiftEngine !== "function") {
      throw new Error("createShiftEngine factory missing from shift_engine.js");
    }

    const { w, h } = updateCanvasSize();
    ui.canvas.width = w;
    ui.canvas.height = h;

    wasmModule = await window.createShiftEngine({
      canvas: ui.canvas,
      print: (txt) => appendLog(txt),
      printErr: (txt) => appendLog(`[stderr] ${txt}`),
      locateFile: (path) => new URL(path, window.location.href).href,
    });
    appendLog("WebAssembly runtime booted; waiting for OPFS & WebGPU probe…");
  } catch (err) {
    ui.libBadge.textContent = "Boot failed";
    ui.libBadge.className = "pill warn";
    showAlert(`Failed to initialize Shift Engine WASM: ${err.message || err}`, true);
    appendLog(`FATAL: ${err.stack || err}`);
    ui.logDrawer.open = true;
  }
}

boot();
