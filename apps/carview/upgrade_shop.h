// carview: Dak's Garage / Upgrade Shop (SPEC-GARAGE-UPGRADES).
// Full 8-category workshop: Engine, Platform & Handling, Drivetrain,
// Tires & Rims (incl. 285+ aftermarket List_Wheels rims), Aero & Appearance,
// Conversions (Engine/Drivetrain/Body/Aspiration), Auto Upgrade (target class
// E..R1), and 35-slider Car Tuning. Recomputes PI & 5-stat diffs live.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "cars/physics.h"
#include "cars/visual_setup.h"
#include "garage/garage.h"
#include "garage/pi_calc.h"
#include "garage/rally_kit.h"
#include "garage/tuning.h"

namespace carview {

enum class ShopCategory {
  kEngine = 0,
  kPlatform,
  kDrivetrain,
  kTiresRims,
  kAero,
  kConversions,
  kAutoUpgrade,
  kTuning,
  kCount
};

const char* shop_category_name(ShopCategory cat);

class UpgradeShop {
 public:
  // Opens the Upgrade Shop for `garage_id`. When `phys_settings`, `pi_cfg`,
  // and `bands` are provided, live PI & 5-stat diff previews, Auto Upgrade,
  // and PI recompute on fit are active. When `auto_upgrade_mode` is true,
  // opens directly into the dedicated Auto-Upgrade wizard (568_C_UPG_WIZ_SEARCH)
  // filtered to valid retail FH1 upgrade classes (current-top through R1).
  bool open(const cars::PartsDb& db, garage::Garage& g, int64_t garage_id, std::string& why,
            const cars::PhysicsSettings* phys_settings = nullptr, const garage::PiConfig* pi_cfg = nullptr,
            const std::vector<garage::ClassBand>* bands = nullptr, double price_multiplier = 1.0,
            int discount_percent = 0, bool auto_upgrade_mode = false, bool metric_units = false);
  void set_metric_units(bool metric);
  bool metric_units() const { return metric_units_; }
  bool is_auto_upgrade_mode() const { return auto_upgrade_only_ || category_ == ShopCategory::kAutoUpgrade; }
  bool auto_upgrade_only() const { return auto_upgrade_only_; }
  int stats_view_mode() const { return stats_view_mode_; }
  void cycle_stats_view() { stats_view_mode_ = (stats_view_mode_ + 1) % 3; }
  bool confirm_open() const { return confirm_open_; }
  void open_confirm() { confirm_open_ = true; rally_kit_confirm_open_ = false; }
  void close_confirm() { confirm_open_ = false; }
  // Horizon Rally Conversion Kit inspection & confirmation popup in Dak's Workshop.
  void set_rally_installed(bool installed) { rally_installed_ = installed; }
  bool rally_installed() const { return rally_installed_; }
  garage::RallyKitStatus rally_kit_status() const;
  bool rally_kit_available() const;
  bool rally_kit_confirm_open() const { return rally_kit_confirm_open_; }
  void open_rally_kit_confirm() {
    if (rally_kit_available()) {
      rally_kit_confirm_open_ = true;
      confirm_open_ = false;
    }
  }
  void close_rally_kit_confirm() { rally_kit_confirm_open_ = false; }
  bool rally_kit_include_aero() const { return rally_kit_include_aero_; }
  void toggle_rally_kit_aero() { rally_kit_include_aero_ = !rally_kit_include_aero_; }
  std::string rally_kit_confirm_title() const;
  std::string rally_kit_confirm_body(int discount_percent, int64_t credits) const;
  int64_t pending_fit_cost(int discount_percent) const;
  bool can_fit_selected() const;
  std::string confirm_title() const;
  std::string confirm_body(int discount_percent, int64_t credits) const;
  const std::vector<int>& auto_targets() const { return auto_targets_; }
  void set_discount_percent(int pct) {
    const int clamped = std::clamp(pct, 0, 100);
    if (discount_percent_ != clamped) {
      discount_percent_ = clamped;
      auto_plan_cache_.clear();
    }
  }
  // Retail FH1: upgrade discounts come from Discount Signs (0..100%) ONLY (never Affinity stacking).
  void set_signs_discount_percent(int pct) {
    signs_discount_override_ = true;
    const int clamped = std::clamp(pct, 0, 100);
    if (discount_percent_ != clamped) {
      discount_percent_ = clamped;
      auto_plan_cache_.clear();
    }
  }
  bool has_signs_discount_override() const { return signs_discount_override_; }
  int effective_discount_percent(int passed_discount) const {
    return signs_discount_override_ ? discount_percent_ : std::clamp(passed_discount, 0, 100);
  }
  void close() { open_ = false; }
  bool is_open() const { return open_; }

  // Category tab navigation.
  void move_category(int by);
  void set_category(ShopCategory cat);
  ShopCategory category() const { return category_; }

  // Navigation within the active category (slots/parts, auto-upgrade class, or tuning slider).
  void move_slot(int by);
  void move_part(int by);
  void select_row(size_t idx) {
    const size_t cur = selected_row();
    if (idx != cur) move_slot(int(idx) - int(cur));
  }

  // Fits the shown part / conversion, applies Auto Upgrade, or resets Tuning slider.
  bool fit(int discount_percent, int64_t& credits, std::string& message);
  // Inspects / plans / installs the full Horizon Rally Conversion Kit (tyres, suspension, transmission, aero).
  garage::RallyKitPlan rally_kit_plan(int discount_percent, bool include_optional_aero = true) const;
  bool fit_rally_kit(int discount_percent, int64_t& credits, std::string& message, bool include_optional_aero = true);
  // Sells an owned non-fitted non-stock part for 50% resale value (cleaning up orphaned sub-parts).
  bool sell_shown_part(int64_t& credits, std::string& message);
  // True when the car has an aftermarket forced-induction conversion fitted.
  bool has_forced_induction_conversion_fitted() const;
  // Explicitly removes any fitted forced-induction conversion & intercooler (reverts to NA).
  bool revert_to_naturally_aspirated(std::string& message);
  // Resets all tuning sliders back to stock defaults (when on Tuning tab).
  void reset_tuning();

  // Whether any part or tuning changed since opening (signals car rebuild / save).
  bool changed() const { return changed_; }
  bool visual_dirty() const { return visual_dirty_; }
  void clear_visual_dirty() { visual_dirty_ = false; }

  // Live PI & 5-stat preview (current car vs hovered part / auto-upgrade target).
  const garage::PiResult& current_pi() const { return current_pi_; }
  const garage::PiResult& preview_pi() const { return preview_pi_; }
  bool has_preview_pi() const { return has_preview_pi_; }
  const garage::AutoUpgradePlan& auto_plan() const { return auto_plan_; }

  // Current category/slot inspection for rich 3D hub rendering.
  struct SlotView {
    std::string label;
    std::string part_label;
    std::string state;  // "FITTED", "OWNED", "STOCK", or "<price> CR"
    int level = 0;
    int64_t price = 0;
    bool fitted = false;
    bool owned = false;
    bool is_stock = false;
    int part_enum = -1;
    std::string unlock_hint;  // for locked Tuning sliders: required Level 3 (Race) part
  };
  std::vector<SlotView> visible_rows(int discount_percent) const;
  size_t selected_row() const;
  int active_part_enum() const;  // -1 for Auto Upgrade / Tuning

  // Tuning sliders state (when category() == kTuning).
  const std::vector<garage::TuneSlider>& tuning_sliders() const { return sliders_; }
  size_t selected_slider() const { return slider_index_; }

  // Builds a VisualSetup reflecting the currently hovered part (live 3D preview!).
  bool preview_visual(cars::VisualSetup& out) const;

  // Legacy pause-menu text panel helper.
  void fill(const std::vector<garage::ClassBand>& bands, int discount_percent, int64_t credits, std::string& title,
            std::vector<std::string>& lines, int& selected) const;

 private:
  struct Slot {
    int part_enum = 0;
    std::string column;
    std::string table;
    std::string display_label;
    ShopCategory category = ShopCategory::kEngine;
    std::vector<cars::PartRow> parts;
    std::vector<std::string> part_names;  // authentic localized FH1 part/swap/rim names
    size_t shown = 0;
  };

  bool reload_slots(std::string& why);
  void invalidate_pi_cache();
  const garage::AutoUpgradePlan& get_or_plan_auto_upgrade(int target_class, int eff_disc) const;
  void refresh_current_and_preview();
  size_t fitted_index(const Slot& s) const;
  std::vector<size_t> category_slot_indices(ShopCategory cat) const;

  const cars::PartsDb* db_ = nullptr;
  garage::Garage* garage_ = nullptr;
  int64_t garage_id_ = 0;
  const cars::PhysicsSettings* phys_settings_ = nullptr;
  const garage::PiConfig* pi_cfg_ = nullptr;
  const std::vector<garage::ClassBand>* bands_ = nullptr;
  double price_multiplier_ = 1.0;
  int discount_percent_ = 0;
  bool signs_discount_override_ = false;

  std::vector<Slot> slots_;
  ShopCategory category_ = ShopCategory::kEngine;
  size_t selected_in_cat_ = 0;

  // Auto Upgrade targets (class IDs 1..9 = E..R1).
  std::vector<int> auto_targets_;
  size_t auto_index_ = 0;
  garage::AutoUpgradePlan auto_plan_;

  // Memoized PI & Auto-Upgrade plans for the currently fitted car state (invalidated on open/fit/sell/revert).
  bool current_pi_valid_ = false;
  mutable std::map<std::pair<int, int>, garage::AutoUpgradePlan> auto_plan_cache_;
  mutable std::map<std::pair<int, int64_t>, garage::PiResult> part_preview_cache_;

  // Tuning sliders.
  std::vector<garage::TuneSlider> sliders_;
  size_t slider_index_ = 0;

  garage::PiResult current_pi_;
  garage::PiResult preview_pi_;
  bool has_preview_pi_ = false;
  bool open_ = false;
  bool auto_upgrade_only_ = false;
  int stats_view_mode_ = 0;  // 0 = Ratings, 1 = Tech Specs, 2 = Performance & Dyno
  bool confirm_open_ = false;
  bool rally_installed_ = true;
  bool rally_kit_confirm_open_ = false;
  bool rally_kit_include_aero_ = true;
  bool changed_ = false;
  bool visual_dirty_ = false;
  bool metric_units_ = false;
};

}  // namespace carview
