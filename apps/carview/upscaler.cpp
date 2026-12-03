#include "upscaler.h"

#include <algorithm>
#include <vector>

namespace carview {
namespace {

constexpr uint32_t kNvidiaVendorId = 0x10DE;

std::filesystem::path find_versioned_dll(const std::vector<std::filesystem::path>& roots, const char* subdir,
                                         const char* filename) {
  std::vector<std::pair<std::string, std::filesystem::path>> candidates;
  std::error_code ec;
  for (const auto& root : roots) {
    if (root.empty()) continue;
    const std::filesystem::path base = root / "upscalers" / subdir;
    if (!std::filesystem::is_directory(base, ec)) continue;
    const std::filesystem::path direct = base / filename;
    if (std::filesystem::is_regular_file(direct, ec)) candidates.emplace_back("", direct);
    for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
      if (!entry.is_directory(ec)) continue;
      const std::filesystem::path cand = entry.path() / filename;
      if (std::filesystem::is_regular_file(cand, ec)) {
        candidates.emplace_back(entry.path().filename().string(), cand);
      }
    }
  }
  std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  return candidates.empty() ? std::filesystem::path{} : candidates.front().second;
}

}  // namespace

UpscalerRuntimeInfo probe_upscaler_runtime(uint32_t gpu_vendor_id, const std::filesystem::path& exe_dir,
                                           const std::filesystem::path& state_dir) {
  UpscalerRuntimeInfo info;
  // External vendor SDK runtimes (AMD FidelityFX / NVIDIA NGX DLSS / DLSS-G)
  // are not wired into live frame dispatch yet. Record any discovered library
  // paths for diagnostics only and never advertise unwired modes as active.
  info.support.temporal = false;
  info.support.fsr_runtime = false;
  info.support.dlss_runtime = false;
  info.support.frame_gen = false;
  info.support.rtx = (gpu_vendor_id == kNvidiaVendorId);

  const std::vector<std::filesystem::path> roots = {exe_dir, state_dir, std::filesystem::current_path()};
#ifdef _WIN32
  const char* ffx_name = "amd_fidelityfx_vk.dll";
  const char* dlss_name = "nvngx_dlss.dll";
  const char* dlssg_name = "nvngx_dlssg.dll";
#else
  const char* ffx_name = "libamd_fidelityfx_vk.so";
  const char* dlss_name = "libnvidia-ngx-dlss.so";
  const char* dlssg_name = "libnvidia-ngx-dlssg.so";
#endif

  const std::filesystem::path ffx_path = find_versioned_dll(roots, "fidelityfx", ffx_name);
  if (!ffx_path.empty()) info.ffx_dll_path = ffx_path.string();

  const std::filesystem::path dlss_path = find_versioned_dll(roots, "dlss", dlss_name);
  if (info.support.rtx && !dlss_path.empty()) info.dlss_dll_path = dlss_path.string();

  const std::filesystem::path dlssg_path = find_versioned_dll(roots, "dlss", dlssg_name);
  if (info.support.rtx && !dlssg_path.empty()) info.dlssg_dll_path = dlssg_path.string();
  return info;
}

}  // namespace carview
