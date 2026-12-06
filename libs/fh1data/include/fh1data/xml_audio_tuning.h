// FH1 / Horizon Rally audio XML parsers: car engine/exhaust DSP tuning
// (`*_ET.xml`, `*_CMT.xml`, `*_HT.xml`), tire surface event maps (`Tires.xml`),
// and dialogue script trigger catalogs (`DialogueScript_*.xml` / trigger zones).
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fh1 {

struct AudioPhysicsCurve {
  std::string section;
  float coeff_rpm = 0.0f;
  float coeff_throttle = 0.0f;
  float coeff_pos_torque = 0.0f;
  float coeff_neg_torque = 0.0f;
  std::array<float, 3> x{0.0f, 0.5f, 1.0f};
  std::array<float, 3> y{0.0f, 0.5f, 1.0f};
};

struct AudioTrashBandSpec {
  int32_t band_index = 1;
  std::string effect_type;
  float input_gain = 0.0f;
  float mix = 0.0f;
  float output_gain = 0.0f;
  float overdrive = 0.0f;
};

struct AudioSurroundPanSpec {
  std::string channel_group;
  float center = 0.0f;
  float left = 0.0f;
  float right = 0.0f;
  float left_rear = 0.0f;
  float right_rear = 0.0f;
  float lfe = 0.0f;
  float pan_3d = 0.0f;
};

struct AudioUpgradeRefs {
  std::string group;
  std::array<std::string, 4> levels;  // L0..L3
};

struct AudioConeSpec {
  float inner_angle = 360.0f;
  float outer_angle = 360.0f;
  float outer_volume = 1.0f;
  float rotate_x = 0.0f;
  float rotate_y = 0.0f;
};

struct AudioOriginTransform {
  std::array<float, 3> xyz{0.0f, 0.0f, 0.0f};
  std::array<float, 3> ijk{0.0f, 0.0f, 0.0f};
};

struct EngineAudioTuningSpec {
  // EngineSettings.
  float audio_rpm_idle = 800.0f;
  float audio_rpm_redline = 7000.0f;
  float drivetrain_spring_f1 = 0.0f;
  float drivetrain_damper_r1 = 0.0f;
  float drivetrain_spring_f2 = 0.0f;
  float drivetrain_damper_r2 = 0.0f;
  float drivetrain_scalar = 1.0f;
  float drivetrain_remote_scalar = 0.0f;
  float drivetrain_clamp = 0.0f;
  bool drivetrain_spring_enabled = false;
  float clutch_engage_point = 1.0f;
  int32_t num_cylinders = 4;
  bool open_cockpit = false;
  std::array<int32_t, 3> blowoff_level{};
  std::array<int32_t, 3> blowoff_choice{};

  // VolumeAdjustments & OtherVolumes.
  float engine_volume = 1.0f;
  float transmission_volume = 1.0f;
  float supercharger_volume = 1.0f;
  float electric_motor_volume = 1.0f;
  float turbo_volume = 1.0f;
  float suspension_volume = 1.0f;
  float backfire_volume = 1.0f;
  float burble_volume = 0.0f;
  float ambient_volume = 1.0f;
  float car_wind_volume = 1.0f;
  float collision_volume = 1.0f;
  float tire_volume = 1.0f;

  // Emission group volumes.
  float emission_engine_ambient = 1.0f;
  float emission_engine_intake = 1.0f;
  float emission_exhaust_l = 1.0f;
  float emission_exhaust_r = 1.0f;

  // Shift & heavy braking dynamics.
  float shift_boost_up_pct = 0.0f;
  float shift_boost_up_time = 0.0f;
  float shift_boost_down_pct = 0.0f;
  float shift_boost_down_time = 0.0f;
  float heavy_braking_sensitivity = 0.0f;
  float heavy_braking_threshold = 0.0f;

  // Exhaust reflection & DSP stages.
  float exhaust_lp_cutoff = 0.0f;
  float exhaust_lp_resonance = 0.0f;
  bool compressor_active = false;
  float compressor_attack = 0.0f;
  float compressor_release = 0.0f;
  float compressor_threshold = 0.0f;
  float compressor_gain_makeup = 0.0f;
  bool distortion_active = false;
  float distortion_vol_comp = 1.0f;
  bool trash_active = false;
  bool trash_use_curves = false;
  float trash_cutoff1 = 0.0f;
  float trash_cutoff2 = 0.0f;
  float trash_vol_comp = 1.0f;
  bool peq_active = false;
  bool focus_peq_active = false;
  bool lowpass_active = false;
  bool pos_load_active = false;
  bool neg_load_active = false;

  // DSP scalar ceilings & envelope settings.
  float dsp_max_scalar = 1.0f;
  float peq_bandwidth_max = 1.0f;
  float peq_freq_max = 1.0f;
  float peq_gain_max = 1.0f;
  float trash_band1_od_max = 1.0f;
  float trash_band2_od_max = 1.0f;
  float trash_band3_od_max = 1.0f;
  float trash_vol_comp_min = 0.0f;
  float attack_time = 0.0f;
  float hold_time = 0.0f;
  float release_time = 0.0f;

  // Spatial cones & listener/origin metadata.
  AudioConeSpec cone;
  AudioOriginTransform origin_position;
  AudioOriginTransform origin_orientation;
  std::vector<AudioTrashBandSpec> trash_bands;
  std::vector<AudioSurroundPanSpec> surround_pans;
  std::vector<AudioUpgradeRefs> upgrades;
  std::vector<AudioPhysicsCurve> curves;
  std::vector<std::string> sections_present;
};

struct TireSurfaceAudioEntry {
  std::string physics_surface;
  std::string lod1_event_group;
  std::string lod2_event_group;
  int32_t surface_index = 0;
};

struct TireSurfaceAudioMap {
  std::vector<TireSurfaceAudioEntry> entries;
};

struct DialogueTriggerEntry {
  std::string trigger_id;
  std::vector<std::pair<std::string, int32_t>> filenames;  // (id, soundbankIndex)
};

struct DialogueTriggerZone {
  std::string name;
  float pos_x = 0.0f;
  float pos_z = 0.0f;
  float radius = 0.0f;
  float max_mph = 0.0f;
};

struct DialogueScriptCatalog {
  std::vector<DialogueTriggerEntry> triggers;
  std::vector<DialogueTriggerZone> zones;
};

bool parse_engine_audio_tuning_xml(std::string_view xml, EngineAudioTuningSpec& out);
bool parse_tire_surface_audio_xml(std::string_view xml, TireSurfaceAudioMap& out);
bool parse_dialogue_script_xml(std::string_view xml, DialogueScriptCatalog& out);

}  // namespace fh1
