// FH1-specific disc/mod audio install and world acoustics archive resolution.
#pragma once

#include <filesystem>
#include <memory>

#include "audio/sources.h"

namespace carview::titles::fh1 {

std::unique_ptr<audio::SoundFiles> open_fh1_sound_files(const std::filesystem::path& game_root,
                                                        const std::filesystem::path& state_root);

std::filesystem::path resolve_fh1_world_acoustics_archive(const std::filesystem::path& game_root,
                                                          const std::filesystem::path& world_dir,
                                                          const std::filesystem::path& rally_package, bool is_rally);

}  // namespace carview::titles::fh1
