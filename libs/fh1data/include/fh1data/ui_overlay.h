// The UI files the game mounts under media/ui, with the title update's
// copies first: v4's media.zip overlays the disc's media tree file by file
// (SPEC-V4-CONTENT, Package layout and mounts; FORMAT-UISCENES). A scene is
// three files resolved one by one, so a scene v4 ships only part of keeps
// the disc's other files (v4 ships 40 scene names: 36 whole, and four with
// one or two files).
//
//   disc media/UI.zip            Scenes/ui4/<name>.<fbf|bsg|bgf>
//   v4   media.zip               ui/scenes/ui4/<name>.<ext>        (lower case)
//   disc media/ui/Textures.zip   <rel>.xds          (texture path "T:<rel>")
//   v4   media.zip               ui/textures/<rel>.xds
//   disc media/ui/textures/Horizon.zip   <rel>.xds  (texture path "<rel>")
//   v4   media.zip               ui/textures/horizon/<rel>.xds
//   disc media/ui/<file>.xml  /  v4 media.zip ui/<file>.xml
//
// No DLC package ships UI scenes. The Rally and 1000 Club packages ship
// loose Media/UI/Textures; carview's texture resolver probes only the
// Rally package's (by CoDriverIconSet.xds) after the overlay misses.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "fh1data/archive.h"
#include "fh1data/ui_scene.h"

namespace fh1 {

struct UiRespackFont {
  std::string path;
  int32_t size = 0;
};

struct UiRespackPackage {
  std::string name;
  std::string use_heap;
  std::vector<std::string> scenes;
  std::vector<std::string> textures;
  std::vector<UiRespackFont> fonts;
  std::vector<std::string> nested_packages;
};

struct UiRespack {
  std::vector<UiRespackPackage> packages;
};

struct UiLoadingDefTip {
  int32_t layout = 0;
  float display_time = 0.0f;
  std::string title;
  std::string message;
};

struct UiLoadingGroup {
  std::string name;
  std::string order;
  int32_t tip_count = 0;
  std::vector<UiLoadingDefTip> tips;
};

struct UiLoadingDefs {
  std::vector<UiLoadingGroup> groups;
};

struct UiMapAnimKey {
  std::string type;
  std::string value;
  std::string ease;
};

struct UiMapAnimTrigger {
  std::string type;
  std::string value;
};

struct UiMapAnimFrame {
  float advance = 0.0f;
  std::vector<UiMapAnimKey> keys;
  std::vector<UiMapAnimTrigger> triggers;
};

struct UiMapAnimation {
  std::string name;
  std::string animation;
  std::string event;
  std::string loop;
  float speed = 1.0f;
  std::vector<UiMapAnimFrame> frames;
};

struct UiMapSymbolizer {
  std::string type;
  int32_t sort_order = 0;
  bool wait_for_load = false;
  std::string mode;
  std::string texture;
  std::string atlas_name;
  int32_t atlas_x = 0, atlas_y = 0, atlas_x_slots = 0, atlas_y_slots = 0;
  int32_t tiles_horizontal = 0, tiles_vertical = 0;
  bool tiles_low_priority = false;
  float min_distance = 0.0f, max_distance = 0.0f;
  float min_fade_distance = 0.0f, max_fade_distance = 0.0f;
  bool clamp = false, clip = false, rotate = false;
  std::array<uint8_t, 4> colour_primary{255, 255, 255, 255};
  std::array<uint8_t, 4> colour_secondary{255, 255, 255, 255};
  float angle = 0.0f;
  std::string anim_name;
  std::string anim_event;
  std::array<float, 3> offset{0.0f, 0.0f, 0.0f};
  std::array<float, 3> dynamic_offset{0.0f, 0.0f, 0.0f};
  std::array<float, 3> dynamic_final_offset{0.0f, 0.0f, 0.0f};
  float size = 0.0f, dynamic_size = 0.0f;
  float snap_size = 0.0f, dynamic_snap_size = 0.0f;
  bool snap_pull = false;
  float layer_sort_bias = 0.0f, layer_sort_scale = 0.0f;
  int32_t min_sort_order = 0, max_sort_order = 0;
  float placement_ratio = 0.0f;
};

struct UiMapFilter {
  std::string tag;
  std::string value;
};

struct UiMapGroup {
  std::string name;
  std::vector<UiMapSymbolizer> symbolizers;
  std::vector<UiMapFilter> filters;
};

struct UiMapRenderProfile {
  std::string name;
  std::vector<UiMapAnimation> animations;
  std::vector<UiMapGroup> groups;
};

bool parse_ui_respack_xml(std::string_view xml, UiRespack& out);
bool parse_ui_loading_defs_xml(std::string_view xml, UiLoadingDefs& out);
bool parse_ui_map_profile_xml(std::string_view xml, std::vector<UiMapRenderProfile>& out);

class UiOverlay {
 public:
  enum class Origin { kNone, kDisc, kV4, kDlc };
  struct File {
    ReadResult read;
    Origin origin = Origin::kNone;
    bool ok() const { return origin != Origin::kNone && read.ok(); }
  };

  // `game_root`: the folder holding the disc's media/. `v4_media_zip`: the
  // state root's title-update-v4/media.zip, or empty for the disc alone.
  // `state_root`: optional state root for discovering DLC UI zip/loose mounts
  // in descending priority order (`pri_99 > pri_65 > base`). When omitted and
  // `v4_media_zip` lives inside `title-update-v4/`, the parent directory is
  // inferred automatically.
  UiOverlay(std::filesystem::path game_root, std::filesystem::path v4_media_zip, std::filesystem::path state_root = {});
  // <state_root>/title-update-v4/media.zip when it exists, else empty.
  static std::filesystem::path v4_media_zip_of(const std::filesystem::path& state_root);

  // Explicitly registers an extra DLC/update mount zip or loose Media/UI directory
  // with a priority (`pri_99` > `pri_65` > base).
  void add_dlc_zip(std::filesystem::path zip_path, int priority);
  void add_dlc_ui_dir(std::filesystem::path ui_dir, int priority);

  bool has_v4();
  // One file of a scene; `ext` is "fbf", "bsg" or "bgf".
  File scene_file(std::string_view scene, std::string_view ext);
  // A scene: its .fbf and .bsg parsed, its .bgf when present. `fbf_origin`
  // and `bsg_origin` receive where each came from.
  bool load_scene(std::string_view scene, UiScene& out, std::string* error, Origin* fbf_origin = nullptr,
                  Origin* bsg_origin = nullptr);
  // A UI texture by its scene path ("T:<rel>" or "<rel>", no extension).
  File texture(std::string_view path);
  // A loose UI file under media/ui ("LoadingDefs.xml").
  File ui_file(std::string_view name);
  // Parses `respack.xml`, `LoadingDefs.xml`, and `MapProfile*.xml` from the mounted UI overlay.
  bool load_respack(UiRespack& out);
  bool load_loading_defs(UiLoadingDefs& out);
  bool load_map_render_profile(std::string_view xml_name, std::vector<UiMapRenderProfile>& out);
  // The scene names whose .fbf v4 ships (lower case, sorted).
  std::vector<std::string> v4_scene_names();

 private:
  struct DlcMount {
    int priority = 50;
    bool is_zip = false;
    std::filesystem::path path;
    std::unique_ptr<Archive> archive;
    bool tried = false;
  };
  Archive* disc(std::unique_ptr<Archive>& slot, bool& tried, const std::filesystem::path& path);
  Archive* v4();
  void ensure_dlc_mounts();
  Archive* open_dlc(DlcMount& m);
  File find_in_dlc_mounts(std::span<const std::string> zip_candidates,
                          std::span<const std::filesystem::path> loose_candidates, int min_priority, int max_priority);

  std::filesystem::path game_root_, v4_path_, state_root_;
  std::unique_ptr<Archive> v4_, ui_, textures_, horizon_;
  bool v4_tried_ = false, ui_tried_ = false, textures_tried_ = false, horizon_tried_ = false;
  bool dlc_scanned_ = false;
  std::vector<DlcMount> dlc_mounts_;
};

}  // namespace fh1
