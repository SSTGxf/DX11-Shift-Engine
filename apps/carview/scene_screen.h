// Scene-driven screens (docs/UI_SCENE_SCREENS.md): a screen is the game's
// own UI4 scene (Scenes/ui4/<name>) with its text boxes bound to string-table
// ids, its row stacker driven from a row list, its states (selected row,
// hidden rows) set as node overrides, and its navigation sounds named by
// ui4audio.xml play names. The pieces here hold no screen-specific data:
// pause_screen.h is the first screen built on them.
#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "hud_scene.h"
#include "ui.h"
#include "ui4_chrome.h"

namespace carview {

using ui4::RetailChromeAuditStats;
using ui4::record_retail_fallback_draw;
using ui4::record_scene_screen_draw;
using ui4::reset_retail_chrome_audit;
using ui4::retail_chrome_audit_stats;
using ui4::retail_chrome_strict_mode;
using ui4::set_retail_chrome_strict_mode;

class SceneTimeline;

// A string in the game's string tables: `table` (e.g. "PauseMenu") and the
// id's IDS_ name, or its 16-bit hash in `raw` when the name is unknown.
// `fallback` is shown when the tables are not loaded or lack the key.
// `engine_label`: the slot is the table's key (so tests can check it exists)
// but the engine shows `fallback` instead (a relabelled retail slot).
struct StringRef {
  std::string_view table;
  std::string_view id;
  uint16_t raw = 0;
  std::string_view fallback;
  bool engine_label = false;
};

// The 32-bit key: fh1::string_hash(table) << 16 | its hash of the id (or
// `raw`).
uint32_t string_key(const StringRef& ref);
// The table text, or nullopt when unresolved (via game_text()).
std::optional<std::string> lookup(const StringRef& ref);
// What the screen shows: the engine label, else the table text, else the
// fallback.
std::string text_of(const StringRef& ref);
// Replaces "{0}" in a table format string.
std::string format1(std::string_view fmt, std::string_view arg0);

// A screen's navigation events and the ui4audio.xml play name each plays
// (resolved through UiAudioMap with the screen's scene name).
enum class UiEvent : uint8_t { kOpen, kClose, kMove, kAccept, kBack, kDeny };
std::string_view ui_play_name(UiEvent e);

// Row selection that wraps (the game's option lists wrap top to bottom).
int wrap_row(int selected, int by, int count);
// The first row of a `window`-row view that keeps `selected` in view.
int window_first(int selected, int count, int window);

// One frame of a scene screen: resolves the scene through ui_scene() each
// time it is made (never cached, so a UI.zip overlay applies), finds nodes by
// path and collects the frame's node overrides.
class SceneScreen {
 public:
  explicit SceneScreen(std::string_view scene_name, bool turn = true);
  bool ok() const { return draw_.ok(); }
  const std::string& name() const { return name_; }
  const SceneDraw& scene() const { return draw_; }
  SceneBindings& bindings() { return b_; }

  // Slash path ("PlayerBar/TopRow/SP/Points") or a bare name; -1: missing.
  int node(std::string_view path, int under = -1) const;
  // The override of a node (by index), made when first asked for.
  NodeOverride& at(int node) { return b_.by_node[node]; }
  // Sets a text node's string / hides a node; false when the node is missing.
  bool text(int node, std::string s);
  bool hide(int node);
  bool show(int node, float alpha = 1.0f);
  // `s` broken into lines (at spaces, keeping its own "\n") that fit the text
  // node's box at the node's size; the box when `width` is 0. Scene texts do
  // not wrap by themselves; draw the result with fit_text off.
  std::string wrap(int node, std::string_view s, float width = 0.0f) const;

  // The canvas -> screen frame for a w x h target (1280x720 scaled to fit,
  // centred).
  static SceneFrame frame(float w, float h);
  // Draws the subtree at `root` (-1: the whole scene) with the overrides.
  int draw(ui::List& l, const SceneFrame& f, int root = -1) const;
  // Binds the screen's timeline (kept by the screen's model across frames)
  // to this frame's scene and writes its state into the frame's bindings;
  // false when the scene has none.
  bool play(SceneTimeline& tl);

 private:
  std::string name_;
  SceneDraw draw_;
  SceneBindings b_;
};

// RE-05 Anark UI4 CSuperStackerCtrl & CSuperStackerLinkageCtrl:
// Horizontal (X-axis) text-delta reflow and background-bar scaler supporting up
// to 20 ordered elements and 10 scalers across Mode 0 (geometry scale),
// Mode 1 (UVMAGIC U-offset crop), and Mode 2 (proportional scale + U), plus
// linkage coordination across up to 8 stackers.
enum class SuperStackerScalerMode : uint8_t {
  kGeometryScale = 0,       // Mode 0: shift x + scale.x
  kUvMagic = 1,             // Mode 1: UVMAGIC crop via tex0.u_offset, no geometry scale
  kProportionalScaleU = 2,  // Mode 2: geometry scale + proportional tex0.u_scale/u_offset
};

struct SuperStackerElement {
  int node = -1;
  bool is_text = false;
  float initial_x = 0.0f;
  float initial_width = 0.0f;   // w0 * scale_x (FBF v1008 box width, or placeholder text width)
  float scale_x = 1.0f;
  uint32_t horz_align = 0;      // 0 = left, 1 = center, 2 = right
  float measured_width = 0.0f;  // current text width before scale_x (0 when cleared)
  float resolved_x = 0.0f;
};

struct SuperStackerScaler {
  int node = -1;
  int first_element = 0;
  int last_element = -1;  // -1: spans to end of stacker (total_delta)
  SuperStackerScalerMode mode = SuperStackerScalerMode::kGeometryScale;
  float initial_x = 0.0f;
  float initial_scale_x = 1.0f;
  float size = 100.0f;  // unit quad extent in local units
  float initial_u_scale = 1.0f;
  float initial_u_offset = 0.0f;
  // Computed layout outputs:
  float resolved_x = 0.0f;
  float resolved_scale_x = 1.0f;
  float resolved_u_scale = 1.0f;
  float resolved_u_offset = 0.0f;
};

class SuperStackerCtrl {
 public:
  static constexpr int kMaxElements = 20;
  static constexpr int kMaxScalers = 10;

  int alignment = 1;        // 0 = center, 1 = left, 2 = right
  bool position_text = false;
  bool linked = false;      // true while owned by SuperStackerLinkageCtrl
  std::vector<SuperStackerElement> elements;
  std::vector<SuperStackerScaler> scalers;
  std::array<float, kMaxElements + 1> cumulative_delta{};
  float total_delta = 0.0f;

  // Initializes an element from a SceneScreen node (using FBF v1008 box width
  // or measured placeholder text when w0 < 0). Returns element index or -1.
  int add_element_from_node(const SceneScreen& sc, int node, std::string_view placeholder_text = {});
  int add_element(const SuperStackerElement& elem);
  int add_scaler(const SuperStackerScaler& scaler);

  // Pass 1: accumulates cumulative_delta[0..N] and total_delta from text deltas.
  void measure_deltas();
  // Pass 2: applies alignment, element X positions, and scaler modes 0/1/2.
  void apply_layout();
  // Standalone update (suppressed when linked to a SuperStackerLinkageCtrl).
  void update();
  // Writes computed element X shifts and scaler transforms/UVs into `sc`.
  void apply_to(SceneScreen& sc) const;
};

struct LinkedStackerSlot {
  SuperStackerCtrl* stacker = nullptr;
  float gap = 0.0f;
  int center_index = -1;
  int right_index = -1;
};

class SuperStackerLinkageCtrl {
 public:
  static constexpr int kMaxLinked = 8;

  std::vector<LinkedStackerSlot> slots;
  float max_delta = 0.0f;

  bool add_stacker(SuperStackerCtrl* stacker, float gap = 0.0f, int center_index = -1, int right_index = -1);
  // Runs MeasureDeltas on all linked stackers, distributes slack across
  // [center_index..right_index-1] (+0.5 * slack) and [right_index..N] (+1.0 * slack),
  // equalizes total_delta to max_delta, and runs ApplyLayout on all linked stackers.
  void update();
};

// CMenuCtrl SetDataSource vertical list sizing event ("SIZE%u", RE-05):
// returns "SIZE<min(data_count, max_visible_slots)>" when fire_size_events is true, else empty.
std::string menu_size_event_name(int data_count, int max_visible_slots, bool fire_size_events);

// Computes the visible canvas rectangle of a scene model node, applying RE-05
// BigPaneQuadCrop when the node's material carries UV-offset border cropping.
// Returns false when the node is missing or has degenerate bounds.
bool scene_node_cropped_rect(const SceneDraw& sd, int node, std::array<float, 4>& out_rect,
                             bool* crop_applied = nullptr);

}  // namespace carview

namespace fh1 {
class StringTables;
struct DbParityTables;
}  // namespace fh1

namespace carview {

// Active FH1 string tables and merged DB parity tables for live runtime UI/metadata.
void set_fh1_string_tables(const fh1::StringTables* tables);
const fh1::StringTables& fh1_string_tables();
const fh1::DbParityTables& fh1_db_parity_tables();
bool ensure_fh1_db_parity_tables_loaded(const std::filesystem::path& game_root,
                                        const std::filesystem::path& state_root = {});

}  // namespace carview
