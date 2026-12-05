// The original's screens around a race (race_flow.h) in the drive session:
// the marker's event summary and car select, the grid's title card and menu,
// and the rewards from the finish banner to the load back to free roam.
#include "drive_session.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "race/rewards.h"
#include "race_screens.h"
#include "world/collision.h"

namespace carview {

namespace {

using S = race_flow::Screen;

race_flow::Kind race_kind(const DriveApp& app) {
  if (!app.race) return race_flow::Kind::kFestival;
  if (app.race->rivals_solo()) return race_flow::Kind::kRivals;
  if (app.race->is_stage()) return race_flow::Kind::kRally;
  if (const auto* ev = app.career_catalog.find_event(app.race_event)) return race_flow::kind_of_style(ev->style);
  return race_flow::Kind::kFestival;
}

bool event_has_intro_cinematic(const race::CareerEvent& ev) {
  if (ev.style == 6 || ev.style == 5 || ev.style == 3) return true;
  if (race::find_boss_by_event(ev.horizon_id) != nullptr) return true;
  if (race::find_showcase_by_event(ev.horizon_id) != nullptr) return true;
  return false;
}

void retire_active_rally_to_hub(DriveApp& app) {
  if (app.race && app.race->is_stage() && app.rally_session.active()) {
    app.rally_session.retire();
    app.active_loaner_car_id = 0;
    app.rally_service_open = false;
    app.rally_results_open = false;
    app.rally_hub_open = true;
  }
  if (app.active_rivals.return_to_rally_hub) {
    app.active_rivals.return_to_rally_hub = false;
    app.active_loaner_car_id = 0;
    app.rally_hub_open = true;
  }
}

}  // namespace

// --- The event summary (festival_event_entry_flow) ------------------------

void DriveSession::open_event_summary(const race::CareerEvent& ev) {
  event_car_selected = 0;
  event_car_specs = true;
  event_car_media.clear();
  event_summary_hud = event_ticket(ev, &event_cars);
  summary_event = &ev;
  summary_restrictions = false;
  summary_opened_at = vehicle.time();
  entry_screens.start(race_flow::entry_steps(event_summary_hud.eligible));
  events_page.close();
  app.audio_host.trigger_ui(audio::UiCue::kAccept);
}

EventSummaryHud DriveSession::event_ticket(const race::CareerEvent& ev,
                                           std::vector<EventCar>* cars) {
  int64_t cid = 0;
  int clid = 2;
  current_car_info(cid, clid);
  const auto names = app.class_name_list();
  const bool any_car = slice12.trainer.effective_any_car();
  const auto elig = app.career_catalog.check_eligibility(ev, cid, clid, names, any_car);
  // Car select lists the garage's eligible cars (ShowRegisterEventCarScreen).
  // When "Any Car in Any Event" cheat is active, include every owned car plus
  // guarantee the player's current car is offered even if not matched in garage.
  std::vector<EventCar> eligible_cars;
  if ((!elig.eligible || any_car) && app.have_garage) {
    bool has_current = false;
    for (const auto& gc : app.career_garage.cars) {
      const int gcls = app.class_bands.empty() ? gc.class_id : garage::class_of(gc.performance_index, app.class_bands);
      if (!app.career_catalog.check_eligibility(ev, gc.car_id, gcls, names, any_car).eligible) continue;
      if (auto it = app.baked_ids.find(gc.car_id); it != app.baked_ids.end()) {
        if (lower_ascii(it->second) == lower_ascii(app.car)) has_current = true;
        EventCar ec{carview::car_name(it->second), it->second, gc.car_id, gc.performance_index};
        ec.garage_id = gc.id;
        ec.colour_seq = gc.colour;
        if (gc.cached_stats.speed_rating > 0.0 || gc.cached_stats.handling_rating > 0.0 ||
            gc.cached_stats.accel_rating > 0.0) {
          ec.has_stats = true;
          ec.stats = {float(gc.cached_stats.speed_rating), float(gc.cached_stats.handling_rating),
                      float(gc.cached_stats.accel_rating), float(gc.cached_stats.launch_rating),
                      float(gc.cached_stats.braking_rating)};
        }
        eligible_cars.push_back(std::move(ec));
      }
    }
    if (any_car && !has_current && !app.car.empty()) {
      double cur_pi = 500.0;
      if (const auto* spec = app.career_catalog.find_car_by_media(app.car)) cur_pi = spec->stock_pi;
      EventCar ec{carview::car_name(app.car), app.car, cid, cur_pi};
      eligible_cars.push_back(std::move(ec));
    }
    // Retail FH1 parity (Q130): order eligible cars by class / PI ascending.
    std::stable_sort(eligible_cars.begin(), eligible_cars.end(), [&](const EventCar& a, const EventCar& b) {
      const int ca = app.class_bands.empty() ? 0 : garage::class_of(a.raw_pi, app.class_bands);
      const int cb = app.class_bands.empty() ? 0 : garage::class_of(b.raw_pi, app.class_bands);
      if (ca != cb) return ca < cb;
      if (std::fabs(a.raw_pi - b.raw_pi) > 1e-6) return a.raw_pi < b.raw_pi;
      return a.name < b.name;
    });
  }

  EventSummaryHud h;
  h.style = ev.style;
  h.name = race::resolve_event_display_title(&ev);
  h.type = event_type_text(ev.style);
  h.ticket = event_ticket_texture(ev.style, ev.ticket);
  if (!ev.track_name_ref.empty()) {
    const std::string tn = carview::game_text(ev.track_name_ref);
    if (tn != ev.track_name_ref) h.track = tn;
  }
  h.track_info = event_track_info(ev.track_surface, ev.laps > 1);
  // Only non-qualifier Festival races (style 1, level >= 0) award wristband
  // points; Heats qualifier (level < 0) awards the Yellow Wristband directly,
  // and Showcases / Street / Showdowns / Headlines pay cash/prize car only.
  const bool is_heats = (ev.style == 1 && ev.level < 0);
  h.points = (ev.style == 1 && ev.level >= 0) ? app.wristbands.points_for(ev.level, 1) : 0;
  h.credits = int64_t(std::llround(ev.cash_prize));
  if (is_heats) {
    h.prize_heading = text_of(race_text::kHorizonHeatsInfo);
    const std::string l1 = text_of(race_text::kHorizonHeatsReward1);
    const std::string l2 = text_of(race_text::kHorizonHeatsReward2);
    h.prize_wristband = l2.empty() ? l1 : (l1 + "\n" + l2);
  } else if (ev.style == 3) {
    h.prize_heading = text_of(race_text::kShowcaseInstructions);
  } else if (ev.style == 2 || ev.style == 5 || ev.style == 6) {
    h.prize_heading = text_of(race_text::kWinnerTakes);
  }
  if (ev.target_class > 0 && size_t(ev.target_class) < names.size()) h.car_class = names[size_t(ev.target_class)];
  if (!ev.restriction_desc_ref.empty()) {
    const std::string rd = carview::game_text(ev.restriction_desc_ref);
    if (rd != ev.restriction_desc_ref) h.restriction = rd;
  }
  if (!h.car_class.empty()) h.restriction_detail = format1(text_of(race_text::kClassOrBelow), h.car_class);
  h.eligible = elig.eligible;
  h.eligibility = text_of(elig.eligible             ? race_text::kCurrentCarEligible
                          : !eligible_cars.empty() ? race_text::kGarageCarsEligible
                                                   : race_text::kNoCarsEligible);
  if (elig.uses_loaner && elig.loaner_car_id > 0) {
    if (const auto* cs = app.career_catalog.find_car(elig.loaner_car_id)) h.provided_car = carview::car_name(cs->media_name);
    h.eligibility.clear();
  }
  if (const int best = app.career_catalog.best_place(ev, app.career); best > 0)
    h.best_finish = std::to_string(best) + place_suffix(best);
  if (cars) *cars = std::move(eligible_cars);
  return h;
}

void DriveSession::close_event_summary() {
  entry_screens.stop();
  summary_event = nullptr;
  summary_restrictions = false;
  summary_buy_car_popup = false;
}

bool DriveSession::open_event_purchase_autoshow(const race::CareerEvent& ev) {
  if (!app.have_garage || !app.parts_db.valid() ||
      app.parts_db.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
    notice = "loading parts database, try again in a second";
    notice_until = vehicle.time() + 3.0;
    return false;
  }
  const auto db = app.parts_db.get();
  if (!db) return false;
  const auto names = app.class_name_list();
  const bool any_car_auto = slice12.trainer.effective_any_car();
  autoshow.set_event_purchase_mode(true);
  autoshow.only_cars = [&](int64_t car_id) -> bool {
    const auto* spec = app.career_catalog.find_car(car_id);
    if (!spec) return false;
    const int stock_cls = app.class_bands.empty() ? spec->stock_class
                                                  : garage::class_of(spec->stock_pi, app.class_bands);
    return app.career_catalog.check_eligibility(ev, car_id, stock_cls, names, any_car_auto).eligible;
  };
  std::string why;
  const double price_mult = slice12.trainer.pacing.effective_price_multiplier();
  const bool ready = autoshow.open(*db, app.all_baked, why, app.career.credits, false,
                                   slice12.trainer.hidden_cars, price_mult, &app.career_garage);
  autoshow.only_cars = nullptr;
  if (!ready) {
    autoshow.set_event_purchase_mode(false);
    notice = text_of(race_text::kNoCarsEligible);
    notice_until = vehicle.time() + 3.0;
    app.audio_host.trigger_ui(audio::UiCue::kCancel);
    return false;
  }
  event_purchase_target = &ev;
  close_event_summary();
  app.audio_host.trigger_ui(audio::UiCue::kAccept);
  return true;
}

void DriveSession::event_summary_accept() {
  switch (entry_screens.screen()) {
    case S::kEventSummary:
      if (summary_buy_car_popup) {
        summary_buy_car_popup = false;
        if (summary_event) open_event_purchase_autoshow(*summary_event);
        return;
      }
      if (summary_restrictions) {
        summary_restrictions = false;
        app.audio_host.trigger_ui(audio::UiCue::kAccept);
        return;
      }
      if (entry_screens.steps().size() > 2 && event_cars.empty()) {
        // Retail FH1 parity (career_event_activations.xml): offer to go to the Autoshow
        // to buy an eligible car via H_MESSAGE_POPUP ("BUY CAR?").
        summary_buy_car_popup = true;
        app.audio_host.trigger_ui(audio::UiCue::kAccept);
        return;
      }
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      entry_screens.next();
      return;
    case S::kCarSelect: {
      // The final slot after eligible garage cars is "BUY NEW CAR" (HORIZON RECOMMENDS).
      const int buy_slot = int(event_cars.size());
      if (event_car_selected == buy_slot || event_cars.empty()) {
        if (summary_event) open_event_purchase_autoshow(*summary_event);
        return;
      }
      event_car_media = event_cars[size_t(std::clamp(event_car_selected, 0, int(event_cars.size()) - 1))].media;
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      entry_screens.next();
      return;
    }
    default: return;
  }
}

void DriveSession::event_summary_back() {
  switch (entry_screens.screen()) {
    case S::kEventSummary:
      app.audio_host.trigger_ui(audio::UiCue::kCancel);
      if (summary_buy_car_popup) summary_buy_car_popup = false;
      else if (summary_restrictions) summary_restrictions = false;
      else close_event_summary();
      return;
    case S::kCarSelect:
      app.audio_host.trigger_ui(audio::UiCue::kCancel);
      entry_screens.start(race_flow::entry_steps(event_summary_hud.eligible));
      return;
    default: return;
  }
}

void DriveSession::event_summary_move(int by) {
  if (entry_screens.screen() != S::kCarSelect) return;
  const int total_tiles = int(event_cars.size()) + 1;  // eligible garage cars + BUY NEW CAR
  if (total_tiles <= 0) return;
  event_car_selected = wrap_row(event_car_selected, by, total_tiles);
  app.audio_host.trigger_ui(audio::UiCue::kMove);
}

void DriveSession::event_summary_restrictions() {
  if (entry_screens.screen() == S::kCarSelect) {
    // Y TOGGLE: the selected car's panel.
    event_car_specs = !event_car_specs;
    app.audio_host.trigger_ui(audio::UiCue::kMove);
    return;
  }
  if (entry_screens.screen() != S::kEventSummary) return;
  summary_restrictions = !summary_restrictions;
  app.audio_host.trigger_ui(audio::UiCue::kMove);
}

// --- The race ---------------------------------------------------------------

void DriveSession::update_race_screens(double dt) {
  // The entry: after the fade (or immediately when a Boss/Showcase/Finale intro
  // cinematic exists), the event loads.
  if (entry_screens.active()) {
    const bool fading = entry_screens.screen() == S::kEntryFade;
    const bool skip_intro_fade = fading && summary_event && event_has_intro_cinematic(*summary_event);
    if (skip_intro_fade) {
      entry_screens.stop();
    } else {
      entry_screens.update(dt);
    }
    if (fading && !entry_screens.active()) {
      const race::CareerEvent* ev = summary_event;
      const std::string car = event_car_media;
      int64_t chosen_gid = 0;
      if (!car.empty() && event_car_selected >= 0 && size_t(event_car_selected) < event_cars.size() &&
          event_cars[size_t(event_car_selected)].media == car) {
        chosen_gid = event_cars[size_t(event_car_selected)].garage_id;
      }
      close_event_summary();
      int64_t saved_selected = 0;
      std::string saved_pre_car;
      int64_t saved_pre_gid = 0;
      bool selected_event_car = false;
      if (ev && chosen_gid > 0 && app.have_garage) {
        saved_selected = app.career_garage.selected;
        saved_pre_car = app.pre_loaner_car;
        saved_pre_gid = app.pre_loaner_garage_id;
        if (app.pre_loaner_car.empty()) {
          app.pre_loaner_car = app.car;
          app.pre_loaner_garage_id = saved_selected;
        }
        app.career_garage.selected = chosen_gid;
        selected_event_car = true;
      }
      const bool entered = ev && try_enter_event(*ev, car);
      if (!entered && selected_event_car) {
        app.career_garage.selected = saved_selected;
        app.pre_loaner_car = saved_pre_car;
        app.pre_loaner_garage_id = saved_pre_gid;
      }
      if (entered && !running && !skip_intro_fade) entry_black = true;
    }
  }
  event_summary_hud.screen = entry_screens.screen();
  event_summary_hud.t = vehicle.time() - summary_opened_at;
  event_summary_hud.restrictions_view = summary_restrictions;
  event_summary_hud.buy_car_popup = summary_buy_car_popup;
  event_summary_hud.cars.clear();
  for (const auto& c : event_cars) event_summary_hud.cars.push_back(c.name);
  event_summary_hud.car_selected = event_car_selected;
  // Car select on the car list (108_C_BUY_CARSELECT, 11_car_select_orig.png).
  if (entry_screens.screen() == S::kCarSelect) {
    namespace t = carview::car_list_text;
    CarListHud& cl = event_summary_hud.car_list;
    cl = CarListHud{};
    cl.title = text_of(t::kCarSelect);
    for (const auto& c : event_cars) {
      CarTile tile;
      tile.car_id = c.car_id;
      cl.tiles.push_back(std::move(tile));
    }
    // Retail parity (Q97 / Q130): include a "BUY NEW CAR" action tile to open
    // HORIZON RECOMMENDS filtered to cars eligible for this event.
    {
      CarTile buy_tile;
      buy_tile.state = CarTileState::kBuyCar;
      buy_tile.label = "BUY NEW CAR";
      buy_tile.cursor = text_of(t::kHorizonRecommends);
      cl.tiles.push_back(std::move(buy_tile));
    }
    const int n_tiles = int(cl.tiles.size());
    cl.selected = std::clamp(event_car_selected, 0, std::max(0, n_tiles - 1));
    if (cl.selected < int(event_cars.size()) && event_car_specs) {
      const auto& c = event_cars[size_t(cl.selected)];
      cl.details = car_list_details(c.car_id, c.raw_pi);
      if (cl.details.valid && c.has_stats) cl.details.stats = c.stats;
    }
    cl.prompts = {{"A", text_of(t::kSelect)}, {"B", text_of(t::kBack)}, {"Y", text_of(t::kToggle)}};
  }
  event_summary_hud.fade =
      entry_screens.screen() == S::kEntryFade ? std::clamp(entry_screens.elapsed() / race_flow::timing::kEntryFade, 0.0, 1.0)
                                              : 0.0;

  // base_festival_race_flow.xml speaks (radiodj.post_race) before the
  // results, then nothing over the rewards: the campaign's post-race call-in
  // waits from the finish until free roam.
  app.campaign.flow().dialogs().set_held(app.race && !app.headless && app.race->player_finished());
  sync_h2h_screens(dt);
  if (!app.race || app.headless) {
    race_screens.stop();
    if (race_cuts.active()) race_cuts.stop();
    race_cut_name.clear();
    // Headless runs have no screens to step through: the campaign's outro
    // (finale, boss, showcase) follows the finish at once.
    if (app.race && app.headless && app.race->player_finished())
      apply_campaign_action(app.campaign.on_post_race_done(app.fmv_player, &app.audio_host));
    rally_post_tick(dt, {});
    return;
  }
  race_screens.update(dt);
  // A wristband to collect: if freshly crossed this race, let the bar fill to
  // 100% (2.35s) before holding the PLEASE WAIT collect reveal (kPointsCollect).
  if (race_screens.screen() == S::kPoints && wristband_to_collect()) {
    const int awarded = app.race ? app.race->hud_info().wristband : 0;
    const int after = app.career.wristband_points;
    const int before = after - awarded;
    const int cur_i = std::clamp(app.collected_wristband, 0, int(app.wristbands.levels.size()) - 1);
    const int band_hi =
        size_t(cur_i + 1) < app.wristbands.levels.size() ? app.wristbands.levels[size_t(cur_i + 1)].first : -1;
    const bool freshly_crossed = (awarded > 0 && band_hi > 0 && before < band_hi && after >= band_hi);
    const double need_t = (freshly_crossed ? 2.35 : 0.0) + race_flow::timing::kPointsCollect;
    if (race_screens.elapsed() >= need_t) race_screens.next();
  }
  // The pre-race: the count starts when the flow reaches it.
  if (grid_menu_open && race_screens.screen() == S::kCountdown) {
    grid_menu_open = false;
    pre_race_blend_t = 0.0;
    pre_race_flash_t = 0.0;
    race_screens.stop();
    const double go_delay = app.race ? std::max(0.0, -app.race->session().clock()) : 0.0;
    rewind_buf.start_session(vehicle.time() + go_delay);
  }
  if (race_quitting) {
    // QUIT RACE: after the black-out, the load (kDone holds the black).
    if (race_screens.screen() == S::kDone && !app.leave_race) {
      app.leave_race = true;
      running = false;
    }
  } else {
    // Gate Festival race_screens whenever Rally post-stage UI is active so
    // Festival result screens never fire behind Rally Service/Results/Champion UI.
    const bool rally_ui_active =
        app.rally_service_open || app.rally_results_open || rally_champion_cut ||
        (app.race->is_stage() && app.rally_session.active() && app.race->player_finished());
    if (rally_ui_active) {
      if (race_screens.active()) race_screens.stop();
    } else {
      // The finish: the banner when the player crosses the line.
      if (!grid_menu_open && !race_screens.active() && results_page == 0 && app.race->player_finished())
        race_screens.start({S::kFinishBanner});
      if (race_screens.screen() == S::kDone && !app.leave_race) finish_race_screens();
    }
  }
  sync_race_cutscene();
  const auto cut_events = race_cuts.update(dt, app.audio_host.telemetry().vo_playing);
  if (!race_cuts.active()) race_cutscene_hide_driver = false;
  for (const auto* ev : cut_events) {
    if (!ev) continue;
    switch (ev->type) {
      case cutscene::EventType::kShowDriver:
        if (ev->has("Hide")) race_cutscene_hide_driver = (ev->number("Hide") != 0.0);
        else if (ev->has("Show")) race_cutscene_hide_driver = (ev->number("Show") == 0.0);
        else if (ev->has("show")) race_cutscene_hide_driver = (ev->number("show") == 0.0);
        else race_cutscene_hide_driver = false;
        break;
      case cutscene::EventType::kVoiceOver:
        if (!ev->attr("event").empty()) app.audio_host.trigger_vo(ev->attr("event"), false);
        break;
      case cutscene::EventType::kMixSnapshot:
        if (!ev->attr("snapshot").empty()) app.audio_host.activate_mix_snapshot(ev->attr("snapshot"));
        break;
      case cutscene::EventType::kAudio:
        if (!ev->attr("event").empty()) {
          const std::string grp = ev->attr("group");
          const std::string evt = ev->attr("event");
          if (grp.empty() || !app.audio_host.play_ui_event(grp + "/" + evt)) app.audio_host.play_ui(evt);
        }
        break;
      default:
        break;
    }
  }
  rally_post_tick(dt, cut_events);
  rally_pep_talk_tick();
}

void DriveSession::sync_h2h_screens(double dt) {
  if (app.race || app.headless || !festival_mgr) {
    h2h_screens.stop();
    h2h_was_active = false;
    return;
  }
  const freeroam::HeadToHeadHud hh = festival_mgr->hud(vehicle.time());
  // The challenge starts: the intro names the rival, the car and the reward.
  if (hh.active && !h2h_was_active) {
    h2h_name = hh.opponent_name, h2h_class = hh.opponent_class, h2h_pi = hh.opponent_pi;
    h2h_reward = hh.wager_credits;
    h2h_make.clear(), h2h_car.clear();
    for (const auto& c : festival_mgr->cars()) {
      if (!c.in_h2h) continue;
      if (c.spec.car_id > 0) {
        const CarListDetails d = car_list_details(c.spec.car_id);
        h2h_car = d.model;
        // "2012 Jaguar": the make after the year.
        const size_t sp = d.year_make.find(' ');
        h2h_make = sp == std::string::npos ? d.year_make : d.year_make.substr(sp + 1);
      }
      if (h2h_car.empty()) h2h_car = carview::car_name(c.spec.car_media);
      break;
    }
    h2h_screens.start({S::kEncounterIntro});
  }
  h2h_was_active = hh.active;
  // The finish: a win shows the banner and the cash; a loss nothing.
  if (hh.finish_banner && hh.finish_at > h2h_finish_seen) {
    h2h_finish_seen = hh.finish_at;
    race_flow::PostFacts f;
    f.kind = race_flow::Kind::kHeadToHead;
    f.won = hh.finish_won;
    f.credits = hh.finish_credits;
    auto steps = race_flow::post_steps(f);
    if (steps.size() > 1) {
      h2h_reward = hh.finish_credits;
      h2h_screens.start(std::move(steps));
    }
  }
  h2h_screens.update(dt);
  if (h2h_screens.screen() == S::kDone) h2h_screens.stop();
}

void DriveSession::sync_race_cutscene() {
  // The cutscene each step of the flow plays (game_festival_race_flow.xml,
  // game_race_flow_states.xml); steps without one keep the last.
  if (rally_champion_cut) return;  // the Rally's champion sequence owns the view
  const char* want = nullptr;
  switch (race_screens.screen()) {
    case S::kTitleCard: want = "prerace_intro"; break;
    case S::kGridMenu: want = "prerace_looping_01"; break;
    case S::kRivalIntro: want = "nemesis_show"; break;
    case S::kFinishBanner: want = "postrace_finishline"; break;
    case S::kCashReward: want = "postrace_transition_01"; break;
    case S::kPoints: want = "postrace_transition_02"; break;
    case S::kRewardCar: want = "postrace_rewardcar_transition_01"; break;
    default: break;
  }
  if (!want && app.race && app.race->is_stage() && app.race->player_finished()) {
    bool rally_banner_open = (app.rally_service_open && !app.rally_service_table);
    if (!rally_banner_open && app.rally_results_open && !app.rally_results_state.show_table) {
      const auto steps = carview::rally_post_steps(app.rally_results_state);
      if (app.rally_results_state.step >= 0 && size_t(app.rally_results_state.step) < steps.size() &&
          steps[size_t(app.rally_results_state.step)] == carview::RallyPostStep::kBanner) {
        rally_banner_open = true;
      }
    }
    if (rally_banner_open || (!app.rally_service_open && !app.rally_results_open)) {
      want = "postrace_finishline";
    }
  }
  // START RACE: the count runs over prerace_countdown (its Follow cut hands
  // the view back to the driving camera).
  const bool pre = race_cut_name == "prerace_intro" || race_cut_name == "prerace_looping_01" ||
                   race_cut_name == "nemesis_show";
  if (!want && pre && !grid_menu_open && !race_screens.active() && !app.race->player_finished())
    want = "prerace_countdown";
  if (!want || race_cut_name == want) return;
  race_cut_name = want;
  race_cutscene_hide_driver = false;
  const auto* cev = app.have_career_catalog ? app.career_catalog.find_event(app.race_event) : nullptr;
  if (!race_cuts.load_race(app.game_root_of(), cev ? cev->track_dev_name : std::string{})) return;
  DriveWorldHost* h = &host;
  race_cuts.set_ground_query([h](double x, double y_hint, double z, double& out_y) {
    return cutscene_ground_snap(h->ground, x, y_hint, z, out_y);
  });
  race_cuts.set_eye_clearance_query([h](double x, double eye_y, double z, double& out_y) {
    return cutscene_eye_ground(h->ground, x, eye_y, z, out_y);
  });
  race_cuts.set_car_body_offset_y(double(info.lift));
  race_cuts.set_car_body_bounds(
      car_body_bounds(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(), info.lift));
  race_cuts.set_right_hand_drive(info.part_positions[9][0] > 0.05f);
  // The route's frames the cams target (start_location_00, ...): headings
  // from their facings.
  std::vector<std::pair<std::string, cutscene::Frame>> nodes;
  for (const auto& t : app.race->route().transforms)
    nodes.push_back({t.name, {{t.x, t.y, t.z}, std::atan2(t.fx, t.fz) * 180.0 / 3.14159265358979323846}});
  race_cuts.set_scene_nodes(std::move(nodes));
  race_cuts.set_car_parts(car_parts(vehicle, host.showroom.bounds_min(), host.showroom.bounds_max(),
                                    &info.part_positions[9], info.lift));
  if (!race_cuts.play_race(want)) {
    race_cuts.stop();
  } else if (race_cut_name == "prerace_countdown") {
    pre_race_blend_t = -1.0;
  }
}

bool DriveSession::race_cutscene_camera(drive::CameraView& out) const {
  if (!app.race) return false;
  const drive::Vec3 vp = vehicle.position();
  const drive::Vec3 vf = drive::rotate(vehicle.orientation(), {0, 0, 1});
  const double car_h = std::atan2(vf.x, vf.z);
  if (race_cuts.active()) {
    drive::CameraView cv{};
    if (race_cuts.camera(vehicle_cutscene_frame(vehicle), cv)) {
      const bool finite = std::isfinite(cv.eye[0]) && std::isfinite(cv.eye[1]) && std::isfinite(cv.eye[2]) &&
                          std::isfinite(cv.forward[0]) && std::isfinite(cv.forward[1]) && std::isfinite(cv.forward[2]);
      if (finite && (!rally_champion_cut || std::hypot(cv.eye[0] - vp.x, cv.eye[2] - vp.z) <= 250.0)) {
        out = cv;
        return true;
      }
    }
  }
  if (rally_champion_cut) {
    // Safe ColoradoDirt orbit hero camera fallback around the champion car so
    // Rally_Champion_Cutscene never degrades into a 9.2 s black screen.
    const double t = app.rally_results_state.step_t;
    const double angle = car_h + 0.55 + t * 0.42;
    constexpr double kRadius = 6.2;
    const double ex = vp.x + std::sin(angle) * kRadius;
    const double ez = vp.z + std::cos(angle) * kRadius;
    double ey = vp.y + 1.55 + 0.25 * std::sin(t * 0.65);
    if (host.ground) {
      double gy = ey;
      if (world::ground_height(*host.ground, ex, ez, ey + 6.0, gy)) {
        ey = std::max(ey, gy + 0.75);
      }
    }
    const double tx = vp.x;
    const double ty = vp.y + 0.75;
    const double tz = vp.z;
    double fx = tx - ex, fy = ty - ey, fz = tz - ez;
    const double fl = std::max(1e-6, std::sqrt(fx * fx + fy * fy + fz * fz));
    out = drive::CameraView{};
    out.eye = {ex, ey, ez};
    out.forward = {fx / fl, fy / fl, fz / fl};
    out.up = {0.0, 1.0, 0.0};
    out.fov_degrees = 42.0;
    out.near_clip = 0.25;
    out.interior = false;
    return true;
  }
  return false;
}

void DriveSession::grid_menu_accept() {
  switch (kGridRows[size_t(std::clamp(grid_menu_selected, 0, int(std::size(kGridRows)) - 1))]) {
    case GridRow::kStartRace:
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      race_screens.next();
      if (race_screens.screen() == S::kCountdown || !race_screens.active()) {
        grid_menu_open = false;
        pre_race_blend_t = 0.0;
        pre_race_flash_t = 0.0;
        race_screens.stop();
        const double go_delay = app.race ? std::max(0.0, -app.race->session().clock()) : 0.0;
        rewind_buf.start_session(vehicle.time() + go_delay);
      }
      return;
    case GridRow::kDifficulty:
      // The original's difficulty screen (300_I_OPT_ASSISTS_DIFFICULTY):
      // A SAVE, B CANCEL back to the grid; its rows reach the race live.
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      open_options_page(carview::OptionsPage::kDifficulty);
      return;
    case GridRow::kOptions:
      open_hub_menu(carview::HubMenu::kOptions);
      return;
    case GridRow::kQuitRace:
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      begin_race_quit();
      return;
  }
}

void DriveSession::race_continue() {
  if (results_table) return;  // the table takes only B
  if (!race_screens.active()) return;
  switch (race_screens.screen()) {
    case S::kFinishBanner: {
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      // RACE-05: the original updates and saves the profile on the finish
      // banner's done exit, so Continue is what pays the race.
      commit_race_award();
      const RaceHud hi = app.race->hud_info();
      race_flow::PostFacts f;
      f.kind = race_kind(app);
      f.crossed_line = hi.place > 0 && hi.finish_time > 0;
      f.won = hi.place == 1;
      f.credits = hi.credits;
      f.career_xp_event = hi.wristband > 0 && f.kind != race_flow::Kind::kRivals;
      f.reward_car = !won_car_name.empty();
      f.event_car = !app.event_car_name.empty();
      f.first_time_career = app.campaign.ftc_active();
      race_screens.start(race_flow::post_steps(f));
      race_screens.next();  // past the banner
      results_page = 1;
      points_at = vehicle.time();
      // PrepareForRewardsFlow: the AI cars go and the car waits at the
      // post-race location (post_race_location_00).
      if (race_flow::hides_opponents(f.kind)) app.race->set_rivals_solo(true);
      // place, not reset: the vehicle's clock runs on (the notices and the
      // screens' timers read it), and the fall check starts from here.
      double at[4];
      if (app.race->post_race_spawn(at)) {
        double gy = at[1];
        if (host.ground) world::ground_height(*host.ground, at[0], at[2], at[1] + 4.0, gy);
        vehicle.place({at[0], gy + 0.05, at[2]}, at[3]);
        drawn_before = vehicle.pose();
        have_touch = true;
        last_touch_y = vehicle.position().y;
        camera_pull = CameraPull{};
        notice_until = 0;
      }
      return;
    }
    case S::kCashReward:
      if (!race_screens.ready()) return;
      [[fallthrough]];
    case S::kPoints:
      if (race_screens.screen() == S::kPoints && (!race_screens.ready() || wristband_to_collect())) return;
      [[fallthrough]];
    case S::kRewardCar:
    case S::kTombola:
    case S::kRivalOffer:
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      race_screens.next();
      return;
    case S::kStayInCar:
      // YES: the event's car stays for free roam; preserve the exact selected
      // garage car ID when it already matches app.car (avoiding clobbering
      // duplicate copies of the same model).
      app.audio_host.trigger_ui(audio::UiCue::kAccept);
      if (app.have_garage) {
        const std::string cur_low = lower_ascii(app.car);
        bool selected_matches = false;
        if (const garage::Car* sc = app.career_garage.selected_car()) {
          if (auto it = app.baked_ids.find(sc->car_id);
              it != app.baked_ids.end() && lower_ascii(it->second) == cur_low) {
            selected_matches = true;
          }
        }
        if (!selected_matches) {
          for (const auto& gc : app.career_garage.cars) {
            if (auto it = app.baked_ids.find(gc.car_id);
                it != app.baked_ids.end() && lower_ascii(it->second) == cur_low) {
              app.career_garage.selected = gc.id;
              selected_matches = true;
              break;
            }
          }
        }
        if (selected_matches) app.write_career_garage();
      }
      app.pre_loaner_car.clear();
      app.pre_loaner_garage_id = 0;
      race_screens.next();
      return;
    default: return;
  }
}

bool DriveSession::wristband_to_collect() const {
  // As the points page's band_up (drive_hud_sync).
  return app.have_career_catalog && !app.wristbands.levels.empty() &&
         app.career_catalog.pending_wristband(app.career.wristband_points, app.collected_wristband) >= 0;
}

bool DriveSession::popup_backdrop() const {
  return menu.popup_open() || summary_buy_car_popup || race_screens.screen() == S::kStayInCar ||
         rally_entry != carview::RallyEntryPopup::kNone || autoshow.buy_confirm_open();
}

void DriveSession::race_back() {
  if (race_screens.screen() == S::kStayInCar) {
    app.audio_host.trigger_ui(audio::UiCue::kCancel);
    race_screens.next();
  }
}

void DriveSession::begin_race_quit() {
  // interim (SPEC_QUESTIONS Q172): QUIT RACE, from the grid or the pause
  // menu, fades to black as the race's other exits do before the load
  // (post_steps with quit: kBlackOut, kDone).
  grid_menu_open = false;
  retire_active_rally_to_hub(app);
  if (app.headless) {
    // No screens headless (update_race_screens stops them): out at once.
    app.leave_race = true;
    running = false;
    return;
  }
  race_flow::PostFacts f;
  f.kind = race_kind(app);
  f.quit = true;
  race_screens.start(race_flow::post_steps(f));
  race_quitting = true;
}

void DriveSession::finish_race_screens() {
  // The flow stays on kDone (drawn black) until the session ends: stopped
  // here, the last frames before the load fell back to the engine's own
  // results page.
  results_page = 0;
  app.event_car_name.clear();
  if (app.active_rivals.return_to_rally_hub) {
    app.active_rivals.return_to_rally_hub = false;
    app.active_loaner_car_id = 0;
    app.rally_hub_open = true;
  }
  // Defer victory cinematic/VO handoff until the free-roam session finishes
  // initializing so dispatch_action_media() runs cleanly without session teardown.
  app.campaign.defer_post_race_done();
  if (!app.race->post_race_spawn(app.spawn)) {
    const drive::Vec3 at = vehicle.position();
    const drive::Vec3 f = drive::rotate(vehicle.orientation(), {0, 0, 1});
    app.spawn[0] = at.x, app.spawn[1] = at.y, app.spawn[2] = at.z, app.spawn[3] = std::atan2(f.x, f.z);
  }
  app.have_spawn = true;
  app.leave_race = true;
  running = false;
}

}  // namespace carview
