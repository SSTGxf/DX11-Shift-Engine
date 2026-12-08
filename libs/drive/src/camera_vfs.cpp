#include "drive/cameras.h"

#include "shift/vfs/vfs.h"

namespace drive {
namespace {

bool read_camera_resource(const shift::vfs::VirtualFileSystem& vfs, const char* name, std::string& text,
                          std::string* note) {
  std::vector<uint8_t> bytes;
  if (!vfs.read_file(std::string("media/camera/") + name, bytes, nullptr) &&
      !vfs.read_nested_member("media/camera.zip", name, bytes, note)) {
    if (note) *note = std::string("Camera resource unavailable: ") + name;
    return false;
  }
  text.assign(bytes.begin(), bytes.end());
  return true;
}

}  // namespace

bool load_drive_camera_from_vfs(const shift::vfs::VirtualFileSystem& vfs, DriveCamera& cam, std::string* note_out) {
  std::string ini, xml;
  CameraTuning tuning;
  if (!read_camera_resource(vfs, "CameraSettings.ini", ini, note_out) ||
      !read_camera_resource(vfs, "CameraPhysics.xml", xml, note_out) || !parse_camera_settings(ini, tuning, note_out) ||
      !parse_camera_physics(xml, tuning, note_out)) {
    return false;
  }
  cam.set_tuning(tuning);
  cam.restart();
  if (note_out) *note_out = "Loaded CameraSettings.ini and CameraPhysics.xml from VFS";
  return true;
}

}  // namespace drive
