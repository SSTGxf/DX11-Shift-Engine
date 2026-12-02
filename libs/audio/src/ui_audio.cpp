#include "audio/ui_audio.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>

#include "audio/sfx_engine.h"
#include "cars/mods.h"

namespace audio {
namespace {

bool iequal(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
  return true;
}

bool icontains(std::string_view hay, std::string_view needle) noexcept {
  if (needle.empty() || hay.size() < needle.size()) return false;
  for (size_t i = 0; i + needle.size() <= hay.size(); ++i) {
    bool ok = true;
    for (size_t j = 0; j < needle.size(); ++j) {
      const unsigned char ca = static_cast<unsigned char>(hay[i + j]);
      const unsigned char cb = static_cast<unsigned char>(needle[j]);
      const unsigned char la = (ca >= 'A' && ca <= 'Z') ? static_cast<unsigned char>(ca + 32u) : ca;
      const unsigned char lb = (cb >= 'A' && cb <= 'Z') ? static_cast<unsigned char>(cb + 32u) : cb;
      if (la != lb) {
        ok = false;
        break;
      }
    }
    if (ok) return true;
  }
  return false;
}

// Collects all wavetable variation entries of a sound definition (up to kMaxLayerVariations)
// so multi-sample UI events randomize cleanly without repeating entry 0 every time.
void collect_wavetables(const FevProject& proj, uint16_t sound_def,
                        std::vector<UiAudioCatalog::Variation>& out) {
  if (sound_def >= proj.sound_defs.size()) return;
  for (const auto& en : proj.sound_defs[sound_def].entries) {
    if (int(out.size()) >= UiAudioCatalog::kMaxLayerVariations) break;
    if (en.entry_type != 0 || en.wavebank_name.empty()) continue;
    const auto bank = cars::mods::resolve(proj.dir / (en.wavebank_name + ".fsb"));
    bool dup = false;
    for (const auto& existing : out) {
      if (existing.bank == bank && existing.subsound == en.subsound_index) {
        dup = true;
        break;
      }
    }
    if (dup) continue;
    UiAudioCatalog::Variation v;
    v.bank = bank;
    v.subsound = en.subsound_index;
    v.weight = std::max(1.0f, float(en.weight));
    out.push_back(std::move(v));
  }
}

// The sounds an event plays at rest: every instance audible with each
// parameter at its minimum, one per layer (preserving all wavetable variations)
// and placed by the layer's pan.
std::vector<UiAudioCatalog::Layer> resting_layers(const FevProject& proj, const FevEvent& ev) {
  std::vector<UiAudioCatalog::Layer> out;
  auto add = [&](uint16_t sound_def, float gain, const FevLayer* ly) {
    UiAudioCatalog::Layer l;
    collect_wavetables(proj, sound_def, l.variations);
    if (l.variations.empty()) return;
    l.bank = l.variations[0].bank;
    l.subsound = l.variations[0].subsound;
    l.gain = gain;
    if (ly) fev_layer_pan(*ly, l.left, l.right);
    out.push_back(std::move(l));
  };
  if (ev.is_simple()) {
    // A simple event's instances are its random alternatives: collect all of them
    // into one layer's variation pool so anti-repeat randomization picks across them.
    if (!ev.simple_instances.empty()) {
      UiAudioCatalog::Layer l;
      const auto& first = ev.simple_instances.front();
      l.gain = std::max(0.0f, ev.volume) * std::max(0.0f, first.volume);
      for (const auto& si : ev.simple_instances) {
        if (int(l.variations.size()) >= UiAudioCatalog::kMaxLayerVariations) break;
        collect_wavetables(proj, si.sound_def_index, l.variations);
      }
      if (!l.variations.empty()) {
        l.bank = l.variations[0].bank;
        l.subsound = l.variations[0].subsound;
        out.push_back(std::move(l));
      }
    }
    return out;
  }
  std::array<FevInstanceLevel, 32> lv{};
  const int n = evaluate_fev_event(ev, nullptr, 0, lv.data(), int(lv.size()));
  for (int i = 0; i < n; ++i) {
    const auto& l = lv[size_t(i)];
    if (l.gain > 0.0f) add(l.sound_def, l.gain, &ev.layers[l.layer]);
  }
  return out;
}

}  // namespace

void fev_layer_pan(const FevLayer& layer, float& left, float& right) {
  constexpr float kCentre = 0.70710678f;
  left = right = kCentre;
  for (const auto& e : layer.envelopes)
    if (e.parent_index < 0 && e.dsp_name == "Speaker Level") return;  // an LFE stem
  for (size_t r = 0; r < layer.envelopes.size(); ++r) {
    const auto& root = layer.envelopes[r];
    if (root.parent_index >= 0 || !root.dsp_name.empty() || !(root.flags & kFevEnvSurroundPan)) continue;
    float lr = 0.5f, fb = 1.0f;
    auto take = [&](const FevEnvelope& e) {
      const float y = std::clamp(e.eval(0.0f), 0.0f, 1.0f);
      if (e.dsp_param_index == 0) lr = y;
      else if (e.dsp_param_index == 1) fb = y;
    };
    take(root);
    for (const auto& e : layer.envelopes)
      if (e.parent_index == int32_t(r)) take(e);
    // Constant-power left/right; a rear stem folds into its side at -3 dB.
    constexpr float kHalfPi = 1.57079633f;
    const float rear = kCentre + (1.0f - kCentre) * fb;
    left = std::max(0.0f, std::sin(lr * kHalfPi)) * rear;
    right = std::max(0.0f, std::cos(lr * kHalfPi)) * rear;
    return;
  }
}

std::string_view ui_cue_play_name(UiCue cue, UiRaceKind kind) {
  switch (cue) {
    case UiCue::kAccept: return ui_play::kAccept;
    case UiCue::kCancel: return ui_play::kCancel;
    case UiCue::kMove: return ui_play::kGridScroll;
    case UiCue::kError: return ui_play::kDenyAccess;
    case UiCue::kMenuOpen: return ui_play::kMenuVisible;
    case UiCue::kPause: return ui_play::kPause;
    case UiCue::kUnPause: return ui_play::kUnPause;
    case UiCue::kVscroll: return ui_play::kVscroll;
    case UiCue::kRewindTapeStart: return "Skip";  // ui4audio binds Skip to Mulligan/TapeStart
    case UiCue::kCountdown321:
      switch (kind) {
        case UiRaceKind::kShowcase: return "321MomentStartShowcase";
        case UiRaceKind::kStreet: return "321MomentStartStreet";
        default: return "321MomentStartFestival";
      }
    case UiCue::kCountdownTick:
      switch (kind) {
        case UiRaceKind::kShowcase: return "321CountShowCase";
        case UiRaceKind::kStreet: return "321CountFestival";  // clean tick fallback (ui4audio lacks a dedicated street tick)
        default: return "321CountFestival";
      }
    case UiCue::kCountdownGo:
      switch (kind) {
        case UiRaceKind::kShowcase: return "321GoShowcase";
        case UiRaceKind::kStreet: return "321GoStreet";
        default: return "321GoFestival";
      }
    case UiCue::kRaceFinish:
      switch (kind) {
        case UiRaceKind::kShowcase: return "RaceCompleteShowcase";
        case UiRaceKind::kStreet: return "RaceCompleteStreet";
        case UiRaceKind::kNemesis: return "RaceCompleteNemesis";
        default: return "RaceCompleteFestival";
      }
    // A lap line is a checkpoint: ui4audio has no lap cue of its own.
    case UiCue::kCheckpoint:
    case UiCue::kLap: return "CheckpointPassed";
    case UiCue::kSignSmash: return "Hud_Collection";
    case UiCue::kSkillAward: return "Skills_Slam";
    case UiCue::kSkillMultiplier: return "Multi_Slam";
    case UiCue::kSkillBank: return "Bank_Into_Pool";
    case UiCue::kSkillBreak: return "Lose_Points";
    case UiCue::kRankUp: return "Hud_FameLevelUp";
    case UiCue::kAchievementReward: return "Hud_GeneralNotificationAppear";
    case UiCue::kSpeedCamera: return "SpeedTrapFlash";
    case UiCue::kPhotoShutter: return ui_play::kTakePhotoAccept;
    case UiCue::kPurchase: return "Hud_Buy";
    case UiCue::kCarAdded: return "CarAddedToGarage";
    case UiCue::kH2hGo: return "RaceEncounter_Go";
    case UiCue::kH2hLoss: return "RaceEncounter_Lost";
    // Per wristband: ui_wristband_unlock_play(level) (the host knows the level).
    case UiCue::kWristbandUnlock:
    case UiCue::kRewindTapeStop: return {};
  }
  return {};
}

std::string_view ui_cue_event_path(UiCue cue) {
  // The rewind controller plays the tape's stop itself (no ui4audio entry).
  if (cue == UiCue::kRewindTapeStop) return "UIInGame/UI/Mulligan/TapeStop";
  return {};
}

std::string ui_wristband_unlock_play(int level) {
  const int l = std::clamp(level, 1, 7);
  return "CS_WristbandUnlock0" + std::to_string(l);
}

std::vector<std::string> engine_ui_play_names() {
  std::vector<std::string> out;
  auto add = [&](std::string_view s) {
    if (s.empty()) return;
    for (const auto& o : out)
      if (iequal(o, s)) return;
    out.emplace_back(s);
  };
  for (int c = 0; c <= int(UiCue::kVscroll); ++c)
    for (int k = 0; k <= int(UiRaceKind::kNemesis); ++k) add(ui_cue_play_name(UiCue(c), UiRaceKind(k)));
  for (int l = 1; l <= 7; ++l) add(ui_wristband_unlock_play(l));
  for (std::string_view s :
       {ui_play::kAccept, ui_play::kCancel, ui_play::kDenyAccess, ui_play::kGridScroll, ui_play::kVscroll,
        ui_play::kHscroll, ui_play::kTab, ui_play::kSliderStepIncrement, ui_play::kSliderStepDecrement,
        ui_play::kSpinner, ui_play::kSpinnerEnd, ui_play::kToggleView, ui_play::kMenuVisible, ui_play::kMenuHide,
        ui_play::kPause, ui_play::kUnPause, ui_play::kPopUp, ui_play::kPopupError, ui_play::kMapSnap,
        ui_play::kMapRouteAdd, ui_play::kMapRouteRemove, ui_play::kTakePhotoAccept, ui_play::kCameraFocus,
        ui_play::kLoadingScreen})
    add(s);
  return out;
}

bool is_cutscene_ui_event(std::string_view path) {
  return path.size() > kCutsceneUiGroup.size() && path[kCutsceneUiGroup.size()] == '/' &&
         iequal(path.substr(0, kCutsceneUiGroup.size()), kCutsceneUiGroup);
}

int UiAudioCatalog::resolve_event(std::string_view path) const {
  const int at = find_event(path);
  if (at < 0) return kUnknown;
  return events_[size_t(at)].playable ? at : kSilent;
}

int UiAudioCatalog::find_event(std::string_view path) const {
  for (size_t i = 0; i < events_.size(); ++i)
    if (iequal(events_[i].path, path)) return int(i);
  return kUnknown;
}

int UiAudioCatalog::Layer::pick_variation_sample(uint32_t& rng_state, int& last_picked_sample) const noexcept {
  if (variations.size() <= 1) return sample;
  if (rng_state == 0u) rng_state = 0x9E3779B9u;
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  rng_state ^= rng_state << 5;
  float total_w = 0.0f;
  for (const auto& v : variations) {
    if (v.sample < 0 || v.sample == last_picked_sample) continue;
    total_w += std::max(1.0f, v.weight);
  }
  if (total_w <= 0.0f) {
    // All eligible samples matched last_picked_sample; allow repeat fallback.
    last_picked_sample = sample;
    return sample;
  }
  const float u = float(rng_state & 0x00FFFFFFu) * (1.0f / 16777216.0f);
  float pick = u * total_w;
  int chosen = sample;
  for (const auto& v : variations) {
    if (v.sample < 0 || v.sample == last_picked_sample) continue;
    chosen = v.sample;
    pick -= std::max(1.0f, v.weight);
    if (pick <= 0.0f) break;
  }
  last_picked_sample = chosen;
  return chosen;
}

bool UiAudioCatalog::is_stereo_fanfare_path(std::string_view path) noexcept {
  return icontains(path, "321momentstart") || icontains(path, "racecomplete") ||
         icontains(path, "racefinish") || icontains(path, "cs_wristbandunlock") ||
         icontains(path, "wristbandunlock") || is_cutscene_ui_event(path);
}

UiAudioCatalog::DynamicEval UiAudioCatalog::evaluate_dynamic(const Event& ev, float param_val) noexcept {
  DynamicEval res{};
  if (!ev.has_dynamic_params || !ev.fev_event.is_complex() || ev.fev_event.params.empty()) return res;
  std::array<float, 8> raw{};
  const size_t np = std::min(ev.fev_event.params.size(), raw.size());
  for (size_t i = 0; i < np; ++i) raw[i] = ev.fev_event.params[i].min_val;
  // Drive the primary parameter (or param 0) with param_val (e.g. countdown elapsed seconds).
  size_t drive_idx = 0;
  for (size_t i = 0; i < np; ++i) {
    if ((ev.fev_event.params[i].flags & 0x02u) != 0u) {
      drive_idx = i;
      break;
    }
  }
  raw[drive_idx] = std::clamp(param_val, ev.fev_event.params[drive_idx].min_val, ev.fev_event.params[drive_idx].max_val);
  std::array<FevInstanceLevel, 16> lv{};
  const int n = evaluate_fev_event(ev.fev_event, raw.data(), np, lv.data(), int(lv.size()));
  float sum_g = 0.0f;
  for (int i = 0; i < n; ++i) {
    sum_g += lv[size_t(i)].gain;
    if (lv[size_t(i)].has_pitch_env && i == 0) {
      res.pitch_scale = std::clamp(std::exp2((lv[size_t(i)].pitch_env - 0.5f) * kFevPitchEnvOctaves), 0.25f, 4.0f);
    }
    if (lv[size_t(i)].has_lowpass) {
      res.lowpass_norm = std::min(res.lowpass_norm, lv[size_t(i)].lowpass_norm);
      res.has_lowpass = true;
    }
  }
  if (ev.resting_gain > 1e-4f) {
    res.gain_scale = std::clamp(sum_g / ev.resting_gain, 0.0f, 4.0f);
  }
  return res;
}

int UiAudioCatalog::intern(const std::string& path, const std::vector<const FevProject*>& projects, bool looping) {
  if (const int at = find_event(path); at >= 0) {
    events_[size_t(at)].looping = events_[size_t(at)].looping || looping;
    return at;
  }
  Event e;
  e.path = path;
  e.looping = looping;
  for (const FevProject* proj : projects) {
    const FevEvent* ev = proj ? proj->find_event(path) : nullptr;
    if (!ev) continue;
    e.layers = resting_layers(*proj, *ev);
    float rest_sum = 0.0f;
    for (auto& l : e.layers) {
      l.sample = samples_++;
      rest_sum += l.gain;
      if (!l.variations.empty()) {
        l.variations[0].sample = l.sample;
        for (size_t vi = 1; vi < l.variations.size(); ++vi) {
          l.variations[vi].sample = samples_++;
        }
      }
    }
    if (ev->is_complex() && !ev->params.empty()) {
      e.fev_event = *ev;
      e.has_dynamic_params = true;
      e.resting_gain = rest_sum;
    }
    e.on_disc = true;
    e.playable = !e.layers.empty();
    break;
  }
  events_.push_back(std::move(e));
  return int(events_.size()) - 1;
}

void UiAudioCatalog::build(const UiAudioMap& map, const std::vector<const FevProject*>& projects) {
  map_ = map;
  events_.clear();
  samples_ = 0;
  auto add_entries = [&](const std::vector<UiAudioEntry>& list) {
    for (const auto& e : list)
      if (!e.is_blank()) intern(e.full_path(), projects, e.is_looping);
  };
  add_entries(map_.defaults);
  for (const auto& [name, list] : map_.overrides) add_entries(list);
  for (int c = 0; c <= int(UiCue::kVscroll); ++c) {
    const std::string_view p = ui_cue_event_path(UiCue(c));
    if (!p.empty()) intern(std::string(p), projects, false);
  }
  for (const FevProject* proj : projects)
    if (proj)
      for (const FevEvent& ev : proj->events)
        if (is_cutscene_ui_event(ev.path)) intern(ev.path, projects, false);
}

bool UiAudioCatalog::load(const std::filesystem::path& game_root, std::string* error) {
  UiAudioMap map;
  if (!map.load(game_root, error)) return false;
  const auto audio_dir = game_root / "media" / "audio";
  FevProject ui, general;
  const bool have_ui = load_fev(audio_dir / "UI" / "UIInGame" / "UIInGame.fev", ui, error);
  const bool have_general = load_fev(audio_dir / "gamemodes" / "General.fev", general, nullptr);
  std::vector<const FevProject*> projects;
  if (have_ui) projects.push_back(&ui);
  if (have_general) projects.push_back(&general);
  build(map, projects);
  return have_ui;
}

int UiAudioCatalog::resolve(std::string_view play, std::string_view scene) const {
  const UiAudioEntry* e = map_.resolve(play, scene);
  if (!e) return kUnknown;
  if (e->is_blank()) return kSilent;
  const int at = find_event(e->full_path());
  if (at < 0 || !events_[size_t(at)].playable) return kSilent;
  return at;
}

}  // namespace audio
