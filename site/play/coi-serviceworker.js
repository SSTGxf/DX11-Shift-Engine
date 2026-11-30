// Cross-Origin Isolation Service Worker for static hosts (GitHub Pages).
// Injects COOP/COEP headers so SharedArrayBuffer, WASM pthreads, OffscreenCanvas,
// and WasmFS OPFS work on static deployments without custom server headers.
if (typeof window === "undefined") {
  self.addEventListener("install", () => self.skipWaiting());
  self.addEventListener("activate", (event) => event.waitUntil(self.clients.claim()));

  self.addEventListener("fetch", (event) => {
    const req = event.request;
    if (req.cache === "only-if-cached" && req.mode !== "same-origin") return;

    event.respondWith(
      fetch(req)
        .then((response) => {
          if (response.status === 0) return response;
          const headers = new Headers(response.headers);
          headers.set("Cross-Origin-Embedder-Policy", "require-corp");
          headers.set("Cross-Origin-Opener-Policy", "same-origin");
          headers.set("Cross-Origin-Resource-Policy", "cross-origin");
          return new Response(response.body, {
            status: response.status,
            statusText: response.statusText,
            headers,
          });
        })
        .catch((err) => {
          console.error("[coi-sw] fetch error:", err);
          throw err;
        })
    );
  });
} else {
  (() => {
    const reloadKey = "shift_coi_reloaded";
    if (window.crossOriginIsolated) {
      try { sessionStorage.removeItem(reloadKey); } catch {}
      return;
    }
    if (!("serviceWorker" in navigator)) return;

    const triggerReloadOnce = () => {
      if (window.crossOriginIsolated) return;
      try {
        if (sessionStorage.getItem(reloadKey)) return;
        sessionStorage.setItem(reloadKey, "1");
      } catch {}
      window.location.reload();
    };

    const watchWorker = (worker) => {
      if (!worker) return;
      if (worker.state === "activated") {
        triggerReloadOnce();
        return;
      }
      worker.addEventListener("statechange", () => {
        if (worker.state === "activated") triggerReloadOnce();
      });
    };

    navigator.serviceWorker.addEventListener("controllerchange", triggerReloadOnce);
    navigator.serviceWorker
      .register(new URL("coi-serviceworker.js", window.location.href).href)
      .then((reg) => {
        watchWorker(reg.installing || reg.waiting);
        reg.addEventListener("updatefound", () => watchWorker(reg.installing));
        if (reg.active && !navigator.serviceWorker.controller) {
          triggerReloadOnce();
        }
      })
      .catch((err) => console.warn("[coi-sw] registration skipped:", err));
  })();
}
