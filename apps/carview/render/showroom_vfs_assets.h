// Title-agnostic VFS bridge for loading Showroom carlight cookies, glow sprites,
// and per-car lamp definitions from mounted virtual filesystems (loose folders,
// ZIP archives, or disc images).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace shift::vfs {
class VirtualFileSystem;
}

namespace carview {

class Showroom;

// Resolves a carlight `.xds` texture (e.g. "headlight_beam_dip.xds") from loose VFS paths
// or nested archives (`media/carlights.zip`, `media/ui/textures.zip`, `media/cars/shared.zip`).
bool resolve_carlight_xds_from_vfs(const shift::vfs::VirtualFileSystem& vfs, std::string_view filename,
                                   std::vector<uint8_t>& out_bytes);

// Stages available carlight cookies + glow sprites from VFS and uploads them into Showroom.
// Falls back to Showroom's smooth radial spotlight cookie whenever an XDS is absent from VFS.
bool upload_carlights_from_vfs(Showroom& sr, const shift::vfs::VirtualFileSystem& vfs, std::string& err);

// Loads per-car `.carbin` lamp points and `ShaderSettings.xml` from VFS into Showroom.
void load_car_lamps_from_vfs(Showroom& sr, const shift::vfs::VirtualFileSystem& vfs, std::string_view car_media);

}  // namespace carview
