#pragma once

#include <filesystem>

namespace carview {

struct DriveSession;

// Exports full retail-compatible binary `ForzaProfile.body` +
// `PlayerDatabase.sqlite` (via `profile::export_forza_profile`) alongside the
// lightweight `profile_export.json` summary for SPVA Pillar 3 Gameplay diffing.
void export_fh1test_profile(DriveSession& session, const std::filesystem::path& out_dir);

}  // namespace carview
