// Shift Engine Standalone WebGPU Launcher (/play)
// Coordinates Cross-Origin Isolation, WebGPU capability checks, OPFS storage,
// zero-copy .iso / STFS / save import via BroadcastChannel, and full-viewport canvas launch.

const $ = (id) => document.getElementById(id);

const ui = {
  stage: $("stage"),
  canvas: $("canvas"),
  launcher: $("launcher"),
  hudGameTag: $("hud-game-tag"),
  hudGpuTag: $("hud-gpu-tag"),
  capGpu: $("cap-gpu"),
  capCoi: $("cap-coi"),
  capStorage: $("cap-storage"),
  capPad: $("cap-pad"),
  alertBox: $("alert-box"),
  titleSelector: $("title-selector"),
  opfsPathLabel: $("opfs-path-label"),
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

const TITLES = {
  fh1: { id: "fh1", badge: "FH1", name: "Forza Horizon", world: "Colorado" },
  fh2: { id: "fh2", badge: "FH2", name: "Forza Horizon 2", world: "Southern Europe" },
  fm3: { id: "fm3", badge: "FM3", name: "Forza Motorsport 3", world: "Circuit Racing" },
  fm4: { id: "fm4", badge: "FM4", name: "Forza Motorsport 4", world: "Autovista & Circuit" },
};
const ACTIVE_GAME_STORAGE_KEY = "shift_play_active_game";

function normalizeGameId(raw) {
  const s = String(raw || "").trim().toLowerCase();
  if (s === "fh2" || s === "fh2_ff" || s === "4d530aa4" || s === "4d530abe") return "fh2";
  if (s === "fm3" || s === "fm3_disc1" || s === "fm3_disc2" || s === "4d53084d") return "fm3";
  if (s === "fm4" || s === "fm4_disc1" || s === "fm4_disc2" || s === "4d530910") return "fm4";
  return "fh1";
}

function opfsRootForTitle(gameId) {
  return `/shift-opfs/games/${normalizeGameId(gameId)}/`;
}

function detectTitleFromFilename(name) {
  const s = String(name || "").toLowerCase();
  if (s.includes("4d530aa4") || s.includes("4d530abe") || /\b(fh2|horizon[\s._-]*2)\b/.test(s)) return "fh2";
  if (s.includes("4d530910") || /\b(fm4|motorsport[\s._-]*4)\b/.test(s)) return "fm4";
  if (s.includes("4d53084d") || /\b(fm3|motorsport[\s._-]*3)\b/.test(s)) return "fm3";
  if (s.includes("4d5309c9") || /\b(fh1|horizon[\s._-]*1|forza[\s._-]*horizon)\b/.test(s)) return "fh1";
  return "";
}

function loadSavedGameId() {
  try {
    const saved = localStorage.getItem(ACTIVE_GAME_STORAGE_KEY);
    return saved ? normalizeGameId(saved) : "fh1";
  } catch {
    return "fh1";
  }
}

const channel = new BroadcastChannel("shift-engine-bridge");
let wasmModule = null;
let engineReady = false;
let busy = false;
let inGame = false;
let importStartTime = 0;
let activeGameId = loadSavedGameId();
let initialTitleSynced = false;

function updateTitleSelectorUi(titlesList) {
  const meta = TITLES[activeGameId] || TITLES.fh1;
  if (ui.opfsPathLabel) {
    ui.opfsPathLabel.textContent = opfsRootForTitle(activeGameId);
  }
  if (ui.hudGameTag) {
    ui.hudGameTag.textContent = meta.badge;
  }
  if (ui.titleSelector) {
    for (const btn of ui.titleSelector.querySelectorAll(".title-tab")) {
      const id = btn.dataset.gameId;
      const isSelected = id === activeGameId;
      btn.classList.toggle("active", isSelected);
      btn.setAttribute("aria-selected", isSelected ? "true" : "false");
    }
  }
  if (Array.isArray(titlesList)) {
    for (const t of titlesList) {
      const dot = $(`dot-${t.id}`);
      if (!dot) continue;
      dot.classList.toggle("ready", Boolean(t.ready));
      dot.classList.toggle("partial", !t.ready && Boolean(t.has_disc));
    }
  }
}

function selectTitle(gameId, notifyEngine = true) {
  const nextId = normalizeGameId(gameId);
  activeGameId = nextId;
  try {
    localStorage.setItem(ACTIVE_GAME_STORAGE_KEY, activeGameId);
  } catch {}
  updateTitleSelectorUi();
  if (notifyEngine && engineReady && !busy) {
    channel.postMessage({ type: "select_game", game_id: activeGameId });
  }
}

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

function syncGamepadsToWorker() {
  if (!navigator.getGamepads) return;
  try {
    const raw = navigator.getGamepads() || [];
    const pads = Array.from(raw, (g) => (g ? { id: String(g.id || "") } : null));
    channel.postMessage({ type: "gamepads", pads });
  } catch {}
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
  syncGamepadsToWorker();
}

// Capture phase so gamepad metadata reaches the engine pthread before Emscripten's callback fires.
window.addEventListener("gamepadconnected", updateGamepadCap, { capture: true });
window.addEventListener("gamepaddisconnected", updateGamepadCap, { capture: true });

let canvasTransferred = false;
let optionsTouched = false;
let hudRevealTimer = 0;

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

function scheduleResizeSync() {
  if (!inGame) return;
  updateCanvasSize();
  requestAnimationFrame(() => {
    if (inGame) updateCanvasSize();
  });
}

window.addEventListener("resize", scheduleResizeSync);
document.addEventListener("fullscreenchange", () => {
  const isFs = Boolean(document.fullscreenElement);
  ui.btnFullscreen.textContent = isFs ? "Exit Fullscreen" : "Fullscreen";
  if (isFs) {
    navigator.keyboard?.lock?.(["Escape"]).catch(() => {});
  } else {
    navigator.keyboard?.unlock?.();
  }
  scheduleResizeSync();
  if (inGame) ui.canvas.focus();
});
document.addEventListener("webkitfullscreenchange", scheduleResizeSync);

// Track display DPR changes (e.g. moving browser window between Retina and 1x monitors).
(function watchDpr() {
  let mq = null;
  const rebind = () => {
    if (mq) mq.removeEventListener("change", onDpr);
    mq = window.matchMedia?.(`(resolution: ${window.devicePixelRatio || 1}dppx)`);
    mq?.addEventListener("change", onDpr);
  };
  const onDpr = () => {
    scheduleResizeSync();
    rebind();
  };
  rebind();
})();

// Pause WebAudio and WebGPU rendering when tab is backgrounded so engine audio never drones.
document.addEventListener("visibilitychange", () => {
  const hidden = document.hidden;
  try {
    const ctx = wasmModule?.SDL3?.audioContext;
    if (ctx) {
      if (hidden && ctx.state === "running") ctx.suspend().catch(() => {});
      else if (!hidden && inGame && ctx.state === "suspended") ctx.resume().catch(() => {});
    }
  } catch {}
  if (engineReady && inGame) {
    channel.postMessage({ type: "visibility", hidden });
  }
});

// Resume SDL3 WebAudio context on any user interaction in case browser autoplay blocked it.
function resumeSdlAudio() {
  try {
    const ctx = wasmModule?.SDL3?.audioContext;
    if (ctx && ctx.state === "suspended" && !document.hidden) {
      ctx.resume().catch(() => {});
    }
  } catch {}
}

// Keep browser shortcuts and context menu from interrupting gameplay controls.
ui.stage.addEventListener("contextmenu", (e) => {
  if (inGame) e.preventDefault();
});
ui.stage.addEventListener("pointerdown", () => {
  resumeSdlAudio();
  if (inGame && document.activeElement !== ui.canvas && !ui.controlsModal.open) {
    ui.canvas.focus();
  }
});
ui.stage.addEventListener("mousemove", (e) => {
  if (!inGame) return;
  if (e.clientY <= 12) {
    ui.stage.classList.add("show-hud");
    clearTimeout(hudRevealTimer);
  } else if (e.clientY > 56 && ui.stage.classList.contains("show-hud")) {
    clearTimeout(hudRevealTimer);
    hudRevealTimer = setTimeout(() => ui.stage.classList.remove("show-hud"), 350);
  }
});

const BLOCKED_GAME_KEYS = new Set([
  "Tab", "Space", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "Backspace",
  "F3", "F5", "F6", "F10", "F11", "F12",
]);
window.addEventListener("keydown", (e) => {
  if (!inGame || ui.controlsModal.open) return;
  resumeSdlAudio();
  // Keep Ctrl+Shift+I / Cmd+Opt+I open for developer tools.
  if ((e.ctrlKey || e.metaKey) && e.shiftKey && e.code === "KeyI") return;
  if (e.code === "F11") {
    e.preventDefault();
    toggleFullscreen();
    return;
  }
  if (BLOCKED_GAME_KEYS.has(e.code) || BLOCKED_GAME_KEYS.has(e.key)) {
    e.preventDefault();
  }
}, { capture: true });

function toggleFullscreen() {
  if (!document.fullscreenElement) {
    ui.stage.requestFullscreen?.().catch(() => {});
  } else {
    document.exitFullscreen?.().catch(() => {});
  }
}

for (const sel of [ui.optPreset, ui.optScale, ui.optMsaa]) {
  sel.addEventListener("change", () => {
    optionsTouched = true;
  });
}

function applyStatus(msg) {
  engineReady = true;
  if (msg.active_game_id) {
    if (msg.type === "ready" && !initialTitleSynced && activeGameId !== normalizeGameId(msg.active_game_id)) {
      initialTitleSynced = true;
      channel.postMessage({ type: "select_game", game_id: activeGameId });
    } else {
      initialTitleSynced = true;
      activeGameId = normalizeGameId(msg.active_game_id);
      try {
        localStorage.setItem(ACTIVE_GAME_STORAGE_KEY, activeGameId);
      } catch {}
    }
  }
  updateTitleSelectorUi(msg.titles);

  if (msg.gpu) {
    if (msg.gpu.supported) {
      const label = msg.gpu.adapter || "WebGPU";
      ui.capGpu.textContent = msg.gpu.bc_compression ? label : `${label} (no BC)`;
      ui.capGpu.className = msg.gpu.bc_compression ? "cap-val ok" : "cap-val warn";
      ui.hudGpuTag.textContent = msg.gpu.bc_compression ? `${label} · BC` : `${label} · RGBA`;
      if (!msg.gpu.bc_compression) {
        showAlert("Your GPU adapter does not advertise WebGPU BC texture compression; textures will be decoded to RGBA in software (higher RAM usage).");
      }
    } else {
      ui.capGpu.textContent = "Unavailable";
      ui.capGpu.className = "cap-val err";
      showAlert("WebGPU adapter initialization failed. Make sure hardware acceleration and WebGPU are enabled in your browser.", true);
    }
  }

  // If the player already saved in-game settings, default launcher dropdowns to "Saved"
  // so in-game Video Settings changes are preserved unless explicitly overridden here.
  if (msg.has_settings && !optionsTouched) {
    for (const sel of [ui.optPreset, ui.optScale, ui.optMsaa]) {
      const savedOpt = sel.querySelector('option[value="saved"]');
      if (savedOpt) {
        savedOpt.hidden = false;
        sel.value = "saved";
      }
    }
  }

  const lib = msg.library || {};
  const saves = msg.saves || {};
  const ready = Boolean(lib.ready_to_play);
  const titleMeta = TITLES[activeGameId] || TITLES.fh1;

  ui.btnStfs.disabled = !lib.has_game_disc;
  ui.btnImportSave.disabled = false;
  ui.btnExportSave.disabled = !saves.has_save;
  ui.btnClear.disabled = !lib.has_game_disc && !lib.has_world_index;

  if (ready) {
    ui.mainHeading.textContent = `Ready to Drive · ${titleMeta.badge}`;
    ui.libBadge.textContent = lib.has_v4 ? `${titleMeta.badge} · Ready · TU4` : `${titleMeta.badge} · Ready · OPFS`;
    ui.libBadge.className = "pill ok";
    ui.readyBox.classList.remove("hidden");
    ui.dropzone.classList.add("hidden");
    ui.readyDisc.textContent = lib.title_display_name || `${titleMeta.name} (${titleMeta.world})`;
    ui.readyCars.textContent = lib.disc_car_count ? `${lib.disc_car_count} cars (direct-from-disc)` : "All disc cars";
    ui.readySave.textContent = saves.has_save
      ? `${saves.credits.toLocaleString()} CR · ${saves.garage_cars} car(s)`
      : "New Career";
    ui.btnPlay.disabled = !msg.gpu?.supported || busy;
  } else {
    ui.mainHeading.textContent = `1. Import ${titleMeta.name} disc image`;
    ui.libBadge.textContent = lib.has_game_disc ? `${titleMeta.badge} · Indexing required` : `${titleMeta.badge} · No disc imported`;
    ui.libBadge.className = "pill";
    ui.readyBox.classList.add("hidden");
    ui.dropzone.classList.remove("hidden");
  }
  refreshStorageEstimate();
  syncGamepadsToWorker();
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
    if (msg.game_id) {
      selectTitle(msg.game_id, false);
    }
    if (msg.ok) {
      hideAlert();
      const titleLabel = msg.display_name || (TITLES[activeGameId]?.name ?? activeGameId);
      const rootLabel = msg.opfs_root || opfsRootForTitle(activeGameId);
      appendLog(`ISO import complete for ${titleLabel} (${msg.format}, ${msg.files_extracted} files -> ${rootLabel}).`);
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
  } else if (msg.type === "download_png" && msg.bytes) {
    const blob = new Blob([msg.bytes], { type: "image/png" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = msg.filename || "shift-engine-photo.png";
    a.click();
    setTimeout(() => URL.revokeObjectURL(url), 4000);
    appendLog(`Downloaded screenshot: ${a.download}`);
  } else if (msg.type === "launching") {
    inGame = true;
    ui.launcher.classList.add("hidden");
    ui.stage.classList.add("active", "show-hud");
    ui.stage.setAttribute("aria-hidden", "false");
    ui.canvas.focus();
    scheduleResizeSync();
    clearTimeout(hudRevealTimer);
    hudRevealTimer = setTimeout(() => ui.stage.classList.remove("show-hud"), 3000);
  } else if (msg.type === "exited") {
    inGame = false;
    if (document.fullscreenElement) {
      document.exitFullscreen?.().catch(() => {});
    }
    ui.stage.classList.remove("active", "show-hud");
    ui.stage.setAttribute("aria-hidden", "true");
    if (msg.code === 0) {
      appendLog("Engine session saved and ended cleanly; reloading launcher…");
      // Reload cleanly so the next launch starts with a fresh SDL3 / OffscreenCanvas / WebGPU state.
      setTimeout(() => window.location.reload(), 150);
    } else {
      ui.launcher.classList.remove("hidden");
      ui.btnExitGame.disabled = false;
      ui.btnExitGame.textContent = "Exit";
      showAlert(`Engine exited unexpectedly (code ${msg.code}). See Engine Log below for details.`, true);
      appendLog(`ERROR: Engine session exited with code ${msg.code}.`);
      ui.logDrawer.open = true;
    }
  }
};

function startIsoImport(file) {
  if (!file || busy || !engineReady) return;
  hideAlert();
  const guessedTitle = detectTitleFromFilename(file.name);
  if (guessedTitle && guessedTitle !== activeGameId) {
    selectTitle(guessedTitle, false);
    appendLog(`Detected title hint from filename: ${TITLES[activeGameId].name} (${opfsRootForTitle(activeGameId)})`);
  }
  busy = true;
  importStartTime = performance.now();
  ui.progressBox.classList.remove("hidden");
  ui.progressLabel.textContent = "Inspecting Xbox 360 ISO…";
  ui.progressPct.textContent = "0%";
  ui.progressFill.style.width = "0%";
  ui.progressDetail.textContent = file.name;
  ui.progressSpeed.textContent = "";
  channel.postMessage({ type: "import_iso", game_id: activeGameId, file, name: file.name, media_only: true });
}

if (ui.titleSelector) {
  for (const btn of ui.titleSelector.querySelectorAll(".title-tab")) {
    btn.addEventListener("click", () => {
      if (busy) return;
      selectTitle(btn.dataset.gameId, true);
    });
  }
}
updateTitleSelectorUi();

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
  channel.postMessage({ type: "import_stfs", game_id: activeGameId, file, name: file.name });
});

ui.btnImportSave.addEventListener("click", () => ui.saveInput.click());
ui.saveInput.addEventListener("change", () => {
  const file = ui.saveInput.files?.[0];
  ui.saveInput.value = "";
  if (!file || busy || !engineReady) return;
  busy = true;
  channel.postMessage({ type: "import_save_zip", game_id: activeGameId, file, name: file.name });
});
ui.btnExportSave.addEventListener("click", () => channel.postMessage({ type: "export_save", game_id: activeGameId }));
ui.btnClear.addEventListener("click", () => {
  const meta = TITLES[activeGameId] || TITLES.fh1;
  if (!confirm(`Clear extracted ${meta.name} game files from ${opfsRootForTitle(activeGameId)}? Your career save and other titles will be kept.`)) return;
  channel.postMessage({ type: "clear_storage", game_id: activeGameId, keep_saves: true });
});

ui.btnPlay.addEventListener("click", () => {
  if (!engineReady || busy) return;
  // Pre-create and resume SDL3's WebAudio context directly inside this click gesture
  // so Safari/Firefox/Chromium never start SDL3 audio suspended.
  try {
    const AudioCtx = window.AudioContext || window.webkitAudioContext;
    if (AudioCtx && wasmModule) {
      if (!wasmModule.SDL3) wasmModule.SDL3 = {};
      if (!wasmModule.SDL3.audioContext || wasmModule.SDL3.audioContext.state === "closed") {
        wasmModule.SDL3.audioContext = new AudioCtx();
      }
      wasmModule.SDL3.audioContext.resume().catch(() => {});
    }
  } catch {}

  const { w, h } = updateCanvasSize();
  syncGamepadsToWorker();
  channel.postMessage({
    type: "launch",
    game_id: activeGameId,
    preset: ui.optPreset.value,
    resolution: ui.optScale.value,
    aa: ui.optMsaa.value,
    skip_title: ui.optSkipTitle.checked,
    width: w,
    height: h,
  });
});

ui.btnFullscreen.addEventListener("click", () => {
  toggleFullscreen();
  if (inGame) ui.canvas.focus();
});
ui.btnControls.addEventListener("click", () => ui.controlsModal.showModal());
ui.btnCloseControls.addEventListener("click", () => {
  ui.controlsModal.close();
  if (inGame) ui.canvas.focus();
});
ui.controlsModal.addEventListener("close", () => {
  if (inGame) ui.canvas.focus();
});
ui.btnExitGame.addEventListener("click", () => {
  if (!confirm("Save progress and return to the launcher?")) return;
  ui.btnExitGame.disabled = true;
  ui.btnExitGame.textContent = "Saving…";
  if (wasmModule && typeof wasmModule._shift_wgpu_request_quit === "function") {
    wasmModule._shift_wgpu_request_quit();
  }
  channel.postMessage({ type: "quit" });
  // Fallback in case the engine is blocked in a long synchronous operation.
  setTimeout(() => window.location.reload(), 3500);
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
