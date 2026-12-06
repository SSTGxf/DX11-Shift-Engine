#include "fh1data/xml_audio_tuning.h"

#include <algorithm>
#include <iterator>

#include "fh1data/xml_scan.h"

namespace fh1 {
namespace {

constexpr std::string_view kKnownAudioSections[] = {
    "Advanced",
    "Bandwidth",
    "Basic",
    "Car",
    "CenterFrequency",
    "Chassis",
    "Cockpit",
    "CutoffFrequency",
    "Default",
    "Distance",
    "EmissionGroup0",
    "EmissionGroup1",
    "EmissionGroup2",
    "Engine",
    "EngineAmbient",
    "EngineIntake",
    "Exhaust",
    "ExhaustL",
    "ExhaustR",
    "Expander",
    "Follow",
    "Front",
    "Gain",
    "Gameplay",
    "GlobalCarVolume",
    "HarmonicTunings",
    "IntakeChuffVolume",
    "L0",
    "L1",
    "L2",
    "L3",
    "Level",
    "Listener",
    "LoadPEQ",
    "MaxGain",
    "Replay",
    "Resonance",
    "Transmission",
    "Volume",
    "inputgain",
    "mix",
    "outputgain",
    "overdrive",
};

void parse_engine_settings(const XmlTag& tok, EngineAudioTuningSpec& out) {
  out.audio_rpm_idle = xml_attr_f32(tok, "audio_rpm_idle", 800.0f);
  out.audio_rpm_redline = xml_attr_f32(tok, "audio_rpm_redline", 7000.0f);
  out.drivetrain_spring_f1 = xml_attr_f32(tok, "drivetrain_springF1");
  out.drivetrain_damper_r1 = xml_attr_f32(tok, "drivetrain_damperR1");
  out.drivetrain_spring_f2 = xml_attr_f32(tok, "drivetrain_springF2");
  out.drivetrain_damper_r2 = xml_attr_f32(tok, "drivetrain_damperR2");
  out.drivetrain_scalar = xml_attr_f32(tok, "drivetrain_scalar", 1.0f);
  out.drivetrain_remote_scalar = xml_attr_f32(tok, "drivetrain_remote_scalar");
  out.drivetrain_clamp = xml_attr_f32(tok, "drivetrain_clamp");
  out.drivetrain_spring_enabled = xml_attr_bool(tok, "drivetrain_spring_enabled");
  out.clutch_engage_point = xml_attr_f32(tok, "clutch_engage_point", 1.0f);
  out.num_cylinders = xml_attr_i32(tok, "num_cylinders", 4);
  out.open_cockpit = xml_attr_bool(tok, "opencockpit");
  out.blowoff_level = {xml_attr_i32(tok, "blowoffL1Level"), xml_attr_i32(tok, "blowoffL2Level"),
                       xml_attr_i32(tok, "blowoffL3Level")};
  out.blowoff_choice = {xml_attr_i32(tok, "blowoffL1Choice"), xml_attr_i32(tok, "blowoffL2Choice"),
                        xml_attr_i32(tok, "blowoffL3Choice")};
}

void parse_volumes_and_dynamics(const XmlTag& tok, EngineAudioTuningSpec& out) {
  if (tok.name == "VolumeAdjustments") {
    out.engine_volume = xml_attr_f32(tok, "EngineVolume", out.engine_volume);
    out.transmission_volume = xml_attr_f32(tok, "TransmissionVolume", out.transmission_volume);
    out.supercharger_volume = xml_attr_f32(tok, "SuperChargerVolume", out.supercharger_volume);
    out.electric_motor_volume = xml_attr_f32(tok, "ElectricMotorVolume", out.electric_motor_volume);
    out.turbo_volume = xml_attr_f32(tok, "TurboVolume", out.turbo_volume);
    out.suspension_volume = xml_attr_f32(tok, "SuspensionVolume", out.suspension_volume);
    out.backfire_volume = xml_attr_f32(tok, "BackfireVolume", out.backfire_volume);
    out.burble_volume = xml_attr_f32(tok, "BurbleVolume", out.burble_volume);
  } else if (tok.name == "OtherVolumes") {
    out.ambient_volume = xml_attr_f32(tok, "AmbientVolume", out.ambient_volume);
    out.car_wind_volume = xml_attr_f32(tok, "CarWindVolume", out.car_wind_volume);
    out.collision_volume = xml_attr_f32(tok, "CollisionVolume", out.collision_volume);
    out.electric_motor_volume = xml_attr_f32(tok, "ElectricMotorVolume", out.electric_motor_volume);
    out.supercharger_volume = xml_attr_f32(tok, "SuperChargerVolume", out.supercharger_volume);
    out.suspension_volume = xml_attr_f32(tok, "SuspensionVolume", out.suspension_volume);
    out.tire_volume = xml_attr_f32(tok, "TireVolume", out.tire_volume);
    out.transmission_volume = xml_attr_f32(tok, "TransmissionVolume", out.transmission_volume);
    out.turbo_volume = xml_attr_f32(tok, "TurboVolume", out.turbo_volume);
  } else if (tok.name == "EmissionGroupVolumes") {
    out.emission_engine_ambient = xml_attr_f32(tok, "EngineAmbient", 1.0f);
    out.emission_engine_intake = xml_attr_f32(tok, "EngineIntake", 1.0f);
    out.emission_exhaust_l = xml_attr_f32(tok, "ExhaustL", 1.0f);
    out.emission_exhaust_r = xml_attr_f32(tok, "ExhaustR", 1.0f);
  } else if (tok.name == "ShiftVolumeScalar") {
    out.shift_boost_up_pct = xml_attr_f32(tok, "ShiftVolBoostUpPct");
    out.shift_boost_up_time = xml_attr_f32(tok, "ShiftVolBoostUpTime");
    out.shift_boost_down_pct = xml_attr_f32(tok, "ShiftVolBoostDownPct");
    out.shift_boost_down_time = xml_attr_f32(tok, "ShiftVolBoostDownTime");
  } else if (tok.name == "HeavyBraking") {
    out.heavy_braking_sensitivity = xml_attr_f32(tok, "HeavyBrakingSensitivity");
    out.heavy_braking_threshold = xml_attr_f32(tok, "HeavyBrakingThreshold");
  } else if (tok.name == "ExhaustReflection") {
    out.exhaust_lp_cutoff = xml_attr_f32(tok, "LPCutoff");
    out.exhaust_lp_resonance = xml_attr_f32(tok, "LPResonance");
  }
}

void parse_dsp_stage_tag(const XmlTag& tok, EngineAudioTuningSpec& out) {
  if (tok.name == "Compressor") {
    out.compressor_active = xml_attr_bool(tok, "Active");
    out.compressor_attack = xml_attr_f32(tok, "Attack");
    out.compressor_release = xml_attr_f32(tok, "Release");
    out.compressor_threshold = xml_attr_f32(tok, "Threshold");
    out.compressor_gain_makeup = xml_attr_f32(tok, "GainMakeup");
  } else if (tok.name == "Distortion") {
    out.distortion_active = xml_attr_bool(tok, "Active");
    out.distortion_vol_comp = xml_attr_f32(tok, "VolumeCompensate", 1.0f);
  } else if (tok.name == "TrashDSP") {
    out.trash_active = xml_attr_bool(tok, "Active");
    out.trash_use_curves = xml_attr_bool(tok, "UseCurves");
    out.trash_cutoff1 = xml_attr_f32(tok, "Cutoff1");
    out.trash_cutoff2 = xml_attr_f32(tok, "Cutoff2");
    out.trash_vol_comp = xml_attr_f32(tok, "VolumeCompensate", 1.0f);
  } else if (tok.name == "Band1" || tok.name == "Band2" || tok.name == "Band3") {
    AudioTrashBandSpec b;
    b.band_index = (tok.name == "Band1") ? 1 : (tok.name == "Band2" ? 2 : 3);
    b.effect_type = std::string(xml_attr(tok, "effecttype"));
    b.input_gain = xml_attr_f32(tok, "inputgain");
    b.mix = xml_attr_f32(tok, "mix");
    b.output_gain = xml_attr_f32(tok, "outputgain");
    b.overdrive = xml_attr_f32(tok, "overdrive");
    out.trash_bands.push_back(std::move(b));
  } else if (tok.name == "DSPScalar") {
    out.dsp_max_scalar = xml_attr_f32(tok, "DSPMaxScalar", 1.0f);
    out.peq_bandwidth_max = xml_attr_f32(tok, "PEQBandwidthMax", 1.0f);
    out.peq_freq_max = xml_attr_f32(tok, "PEQFreqMax", 1.0f);
    out.peq_gain_max = xml_attr_f32(tok, "PEQGainMax", 1.0f);
    out.trash_band1_od_max = xml_attr_f32(tok, "TrashBand1ODMax", 1.0f);
    out.trash_band2_od_max = xml_attr_f32(tok, "TrashBand2ODMax", 1.0f);
    out.trash_band3_od_max = xml_attr_f32(tok, "TrashBand3ODMax", 1.0f);
    out.trash_vol_comp_min = xml_attr_f32(tok, "TrashVolCompMin");
  } else if (tok.name == "Settings") {
    out.attack_time = xml_attr_f32(tok, "AttackTime");
    out.hold_time = xml_attr_f32(tok, "HoldTime");
    out.release_time = xml_attr_f32(tok, "ReleaseTime");
  } else if (tok.name == "PEQ") {
    out.peq_active = xml_attr_bool(tok, "Active");
  } else if (tok.name == "FocusPEQ") {
    out.focus_peq_active = xml_attr_bool(tok, "Active");
  } else if (tok.name == "Lowpass") {
    out.lowpass_active = xml_attr_bool(tok, "Active");
  } else if (tok.name == "PosLoad") {
    out.pos_load_active = xml_attr_bool(tok, "Active");
  } else if (tok.name == "NegLoad") {
    out.neg_load_active = xml_attr_bool(tok, "Active");
  }
}

void parse_spatial_and_pan_tag(const XmlTag& tok, EngineAudioTuningSpec& out) {
  if (tok.name == "SurroundPanEngineAmbient" || tok.name == "SurroundPanEngineIntake" ||
      tok.name == "SurroundPanExhaustL" || tok.name == "SurroundPanExhaustR") {
    AudioSurroundPanSpec p;
    p.channel_group = tok.name;
    p.center = xml_attr_f32(tok, "Center");
    p.left = xml_attr_f32(tok, "Left");
    p.right = xml_attr_f32(tok, "Right");
    p.left_rear = xml_attr_f32(tok, "LeftRear");
    p.right_rear = xml_attr_f32(tok, "RightRear");
    p.lfe = xml_attr_f32(tok, "Lfe");
    p.pan_3d = xml_attr_f32(tok, "Pan3d");
    out.surround_pans.push_back(std::move(p));
  } else if (tok.name == "Cone") {
    out.cone.inner_angle = xml_attr_f32(tok, "innerAngle", 360.0f);
    out.cone.outer_angle = xml_attr_f32(tok, "outerAngle", 360.0f);
    out.cone.outer_volume = xml_attr_f32(tok, "outerVolume", 1.0f);
    out.cone.rotate_x = xml_attr_f32(tok, "rotateX");
    out.cone.rotate_y = xml_attr_f32(tok, "rotateY");
  } else if (tok.name == "OriginPosition" || tok.name == "OriginOrientation") {
    auto& dst = (tok.name == "OriginPosition") ? out.origin_position : out.origin_orientation;
    dst.xyz = {xml_attr_f32(tok, "x"), xml_attr_f32(tok, "y"), xml_attr_f32(tok, "z")};
    dst.ijk = {xml_attr_f32(tok, "i"), xml_attr_f32(tok, "j"), xml_attr_f32(tok, "k")};
  }
}

}  // namespace

bool parse_engine_audio_tuning_xml(std::string_view xml, EngineAudioTuningSpec& out) {
  out = EngineAudioTuningSpec{};
  std::string current_section;
  AudioPhysicsCurve pending_curve;
  bool has_pending_coeff = false;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.closing) continue;
    if (std::find(std::begin(kKnownAudioSections), std::end(kKnownAudioSections), tok.name) !=
        std::end(kKnownAudioSections)) {
      current_section = tok.name;
      out.sections_present.push_back(tok.name);
    }
    if (tok.name == "EngineSettings") {
      parse_engine_settings(tok, out);
    } else if (tok.name == "Upgrade") {
      AudioUpgradeRefs u;
      u.group = current_section;
      u.levels = {std::string(xml_attr(tok, "L0")), std::string(xml_attr(tok, "L1")), std::string(xml_attr(tok, "L2")),
                  std::string(xml_attr(tok, "L3"))};
      out.upgrades.push_back(std::move(u));
    } else if (tok.name == "PhysicsCoeff") {
      pending_curve = AudioPhysicsCurve{};
      pending_curve.section = current_section;
      pending_curve.coeff_rpm = xml_attr_f32(tok, "RPM");
      pending_curve.coeff_throttle = xml_attr_f32(tok, "Throttle");
      pending_curve.coeff_pos_torque = xml_attr_f32(tok, "PosTorque");
      pending_curve.coeff_neg_torque = xml_attr_f32(tok, "NegTorque");
      has_pending_coeff = true;
    } else if (tok.name == "ThreePointCurve") {
      if (!has_pending_coeff) {
        pending_curve = AudioPhysicsCurve{};
        pending_curve.section = current_section;
      }
      pending_curve.x = {xml_attr_f32(tok, "x0"), xml_attr_f32(tok, "x1"), xml_attr_f32(tok, "x2")};
      pending_curve.y = {xml_attr_f32(tok, "y0"), xml_attr_f32(tok, "y1"), xml_attr_f32(tok, "y2")};
      out.curves.push_back(std::move(pending_curve));
      has_pending_coeff = false;
    } else {
      parse_volumes_and_dynamics(tok, out);
      parse_dsp_stage_tag(tok, out);
      parse_spatial_and_pan_tag(tok, out);
    }
  }
  return !out.sections_present.empty() || !out.curves.empty() || !out.trash_bands.empty() || !out.surround_pans.empty();
}

bool parse_tire_surface_audio_xml(std::string_view xml, TireSurfaceAudioMap& out) {
  out = TireSurfaceAudioMap{};
  bool in_tires = false;
  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "Tires") {
      in_tires = !tok.closing;
      continue;
    }
    if (in_tires && !tok.closing && tok.name == "SurfaceMap") {
      TireSurfaceAudioEntry e;
      e.physics_surface = std::string(xml_attr(tok, "PhysicsSurface"));
      e.lod1_event_group = std::string(xml_attr(tok, "Lod1EventGroup"));
      e.lod2_event_group = std::string(xml_attr(tok, "Lod2EventGroup"));
      e.surface_index = xml_attr_i32(tok, "SurfaceIndex");
      out.entries.push_back(std::move(e));
    }
  }
  return !out.entries.empty();
}

bool parse_dialogue_script_xml(std::string_view xml, DialogueScriptCatalog& out) {
  out = DialogueScriptCatalog{};
  bool in_script = false;
  DialogueTriggerEntry* cur_trig = nullptr;
  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "DialogueScript") {
      in_script = !tok.closing;
      continue;
    }
    if (!tok.closing && tok.name == "TriggerZone") {
      DialogueTriggerZone z;
      z.name = std::string(xml_attr(tok, "name"));
      z.pos_x = xml_attr_f32(tok, "position.x");
      z.pos_z = xml_attr_f32(tok, "position.z");
      z.radius = xml_attr_f32(tok, "radius");
      z.max_mph = xml_attr_f32(tok, "maxMPH");
      out.zones.push_back(std::move(z));
      continue;
    }
    if (!in_script) continue;
    if (tok.name == "Trigger") {
      if (tok.closing) {
        cur_trig = nullptr;
      } else {
        DialogueTriggerEntry e;
        e.trigger_id = std::string(xml_attr(tok, "id"));
        out.triggers.push_back(std::move(e));
        cur_trig = tok.self_closing ? nullptr : &out.triggers.back();
      }
    } else if (cur_trig && !tok.closing && tok.name == "Filename") {
      cur_trig->filenames.emplace_back(std::string(xml_attr(tok, "id")), xml_attr_i32(tok, "soundbankIndex"));
    }
  }
  return !out.triggers.empty() || !out.zones.empty();
}

}  // namespace fh1
