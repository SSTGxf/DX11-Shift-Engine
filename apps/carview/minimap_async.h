// Background rasterizer for the live HUD minimap so 30 Hz software road/icon
// rasterization (~3-5 ms) never stalls the 120 Hz main render thread.
#pragma once

#include <cstdint>

#include "hud.h"
#include "map_view.h"

namespace carview {

// Polls any completed async minimap raster for `owner_key` and returns true with
// the finished image + requested layout pixel size when a new frame is ready.
bool poll_async_minimap(const void* owner_key, HudImage& out_img, int& out_display_px);

// Returns true if an async minimap raster is currently running for `owner_key`.
bool async_minimap_busy(const void* owner_key);

// Submits a snapshot of `scene` (deep-copying mutable Progress and RoadDiscovery
// bitset words) to rasterize on a dedicated background worker thread.
void submit_async_minimap(const void* owner_key, const MapView* view, MapScene scene, int req_px, int display_px);

// Blocks until any in-flight minimap job for `owner_key` finishes and discards
// unconsumed output (call before mutating MapView mode or destroying the owner).
void stop_async_minimap(const void* owner_key);

}  // namespace carview
