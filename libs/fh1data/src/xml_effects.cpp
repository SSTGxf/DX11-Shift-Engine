#include "fh1data/xml_effects.h"

#include <cstdlib>

#include "fh1data/xml_scan.h"

namespace fh1 {
namespace {

std::array<float, 4> read_rgba(const XmlTag& tok) {
  return {xml_attr_f32(tok, "r", 1.0f), xml_attr_f32(tok, "g", 1.0f), xml_attr_f32(tok, "b", 1.0f),
          xml_attr_f32(tok, "a", 1.0f)};
}

std::array<float, 4> read_v4(const XmlTag& tok) {
  return {xml_attr_f32(tok, "v.x"), xml_attr_f32(tok, "v.y"), xml_attr_f32(tok, "v.z"), xml_attr_f32(tok, "v.w")};
}

void parse_emitter_size(const XmlTag& tok, ParticleSizeSpec& s) {
  s.value_x = xml_attr_f32(tok, "valueX");
  s.value_y = xml_attr_f32(tok, "valueY");
  s.variation_x = xml_attr_f32(tok, "variationX");
  s.variation_y = xml_attr_f32(tok, "variationY");
  s.grow_for_x = xml_attr_f32(tok, "growforX");
  s.grow_for_y = xml_attr_f32(tok, "growforY");
  s.shrink_for_x = xml_attr_f32(tok, "shrinkforX");
  s.shrink_for_y = xml_attr_f32(tok, "shrinkforY");
  s.max_value_x = xml_attr_f32(tok, "maxValueX");
  s.max_value_y = xml_attr_f32(tok, "maxValueY");
  s.end_value_x = xml_attr_f32(tok, "endValueX");
  s.end_value_y = xml_attr_f32(tok, "endValueY");
  s.grow_from = xml_attr_f32(tok, "growFrom");
  s.shrink_to = xml_attr_f32(tok, "shrinkTo");
  s.width = xml_attr_f32(tok, "width");
  s.height = xml_attr_f32(tok, "height");
  s.length = xml_attr_f32(tok, "length");
}

void parse_emitter_prop_tag(const XmlTag& tok, ParticleEffectSpec& out) {
  if (tok.name == "OffAxis") {
    out.off_axis = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "OffPlane") {
    out.off_plane = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "Quantity") {
    out.quantity = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "var")};
  } else if (tok.name == "Velocity") {
    out.velocity = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "EmitTime") {
    out.emit_start = xml_attr_f32(tok, "start");
    out.emit_end = xml_attr_f32(tok, "end");
    out.emit_infinite = xml_attr_bool(tok, "infinite");
  } else if (tok.name == "DisplayUntil") {
    const std::string_view v = xml_attr(tok, "value");
    if (!v.empty()) out.display_until = static_cast<uint32_t>(std::strtoul(std::string(v).c_str(), nullptr, 10));
  } else if (tok.name == "Life") {
    out.life = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "Density") {
    out.density_version = xml_attr_i32(tok, "Version");
    out.density = xml_attr_f32(tok, "value");
  } else if (tok.name == "ParticleShaderType") {
    out.shader_type_version = xml_attr_i32(tok, "Version");
    out.particle_shader_type = std::string(xml_attr(tok, "value"));
  } else if (tok.name == "Animation") {
    out.anim_rate = xml_attr_f32(tok, "rate");
    out.anim_frames_x = xml_attr_i32(tok, "numFramesX", 1);
    out.anim_frames_y = xml_attr_i32(tok, "numFramesY", 1);
  } else if (tok.name == "Gradient") {
    out.gradient_rows = xml_attr_i32(tok, "numGradientRows", 1);
  } else if (tok.name == "RenderInMirror") {
    out.render_in_mirror = xml_attr_bool(tok, "value");
  } else if (tok.name == "Size") {
    parse_emitter_size(tok, out.size);
  } else if (tok.name == "SpinTime") {
    out.spin_time = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "SpinPhase") {
    out.spin_phase = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "SpinAxis") {
    out.spin_axis_type = std::string(xml_attr(tok, "type"));
    out.spin_axis_alternate = xml_attr_bool(tok, "alternate");
    out.spin_axis = {xml_attr_f32(tok, "x"), xml_attr_f32(tok, "y"), xml_attr_f32(tok, "z")};
  } else if (tok.name == "LockTo") {
    out.lock_to_camera = xml_attr_bool(tok, "camera");
  } else if (tok.name == "SurfaceEffectId") {
    out.surface_effect_id = xml_attr_i32(tok, "type");
  }
}

void parse_behavior_tag(const XmlTag& tok, ParticleEffectSpec& out) {
  if (tok.name == "MotionInheritance") {
    out.motion_inheritance_influence = xml_attr_f32(tok, "influence");
    out.motion_inheritance_mult = xml_attr_f32(tok, "multiplier");
    out.motion_inheritance_offset = xml_attr_f32(tok, "offset");
    out.motion_inheritance_var = xml_attr_f32(tok, "variation");
  } else if (tok.name == "Gravity") {
    out.gravity_strength = xml_attr_f32(tok, "strength");
    out.gravity_decay = xml_attr_f32(tok, "decay");
  } else if (tok.name == "Friction") {
    out.friction_strength = xml_attr_f32(tok, "strength");
    out.friction_start_from = xml_attr_f32(tok, "startFrom");
    out.friction_velocity_kept = xml_attr_f32(tok, "velocityKept", 1.0f);
  } else if (tok.name == "Wind") {
    out.wind.strength = xml_attr_f32(tok, "strength");
    out.wind.decay = xml_attr_f32(tok, "decay");
    out.wind.frequency = xml_attr_f32(tok, "frequency");
    out.wind.scale = xml_attr_f32(tok, "scale");
    out.wind.turbulence = xml_attr_f32(tok, "turbulence");
    out.wind.direction = {xml_attr_f32(tok, "direction.x"), xml_attr_f32(tok, "direction.y"),
                          xml_attr_f32(tok, "direction.z"), xml_attr_f32(tok, "direction.w")};
  } else if (tok.name == "BubbleMotion") {
    out.has_bubble_motion = true;
  } else if (tok.name == "Amplitude") {
    out.bubble_amplitude = {xml_attr_f32(tok, "value"), xml_attr_f32(tok, "variation")};
  } else if (tok.name == "ParticleSpawn") {
    out.particle_spawn_type = std::string(xml_attr(tok, "type"));
  }
}

void parse_render_tag(const XmlTag& tok, ParticleEffectSpec& out) {
  if (tok.name == "ParticleType") {
    out.particle_type = std::string(xml_attr(tok, "value"));
    out.dynamic_lighting = xml_attr_bool(tok, "dynamic_lighting");
    out.zsort = xml_attr_bool(tok, "zsort");
    out.max_screen_size = xml_attr_f32(tok, "max_screen_size");
    out.force_edge_on_fade_off = xml_attr_bool(tok, "forceEdgeOnFadeOff");
    out.facing_matches_velocity = xml_attr_bool(tok, "facingMatchesVelocity");
  } else if (tok.name == "light_influence") {
    out.light_influence = read_v4(tok);
  } else if (tok.name == "HeadLightPower") {
    out.headlight_power = xml_attr_f32(tok, "value");
  } else if (tok.name == "specular_light_influence") {
    out.specular_light_influence = read_v4(tok);
  } else if (tok.name == "Texture") {
    out.texture = std::string(xml_attr(tok, "value"));
  } else if (tok.name == "Texture2") {
    out.texture2 = std::string(xml_attr(tok, "value"));
  } else if (tok.name == "BlendType") {
    out.material.blend_type = std::string(xml_attr(tok, "value"));
  } else if (tok.name == "RGBStart") {
    out.material.rgb_start = read_rgba(tok);
  } else if (tok.name == "RGBMid") {
    out.material.rgb_mid = read_rgba(tok);
  } else if (tok.name == "RGBEnd") {
    out.material.rgb_end = read_rgba(tok);
  } else if (tok.name == "NearFade") {
    out.material.near_fade = xml_attr_f32(tok, "nearFade");
  } else if (tok.name == "FadeInTo") {
    out.material.fade_in_to = xml_attr_f32(tok, "fadeInTo");
  } else if (tok.name == "FadeOutFrom") {
    out.material.fade_out_from = xml_attr_f32(tok, "fadeOutFrom");
  }
}

enum class EffectSection { kRoot, kEmitter, kBehavior, kRender };

}  // namespace

bool parse_particle_effect_xml(std::string_view xml, ParticleEffectSpec& out) {
  out = ParticleEffectSpec{};
  bool in_effect = false;
  bool in_material = false;
  EffectSection sec = EffectSection::kRoot;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "Effect") {
      if (tok.closing) {
        in_effect = false;
      } else {
        in_effect = true;
        out.version = xml_attr_i32(tok, "Version");
        out.budget = xml_attr_i32(tok, "budget");
        out.lower_budget = xml_attr_i32(tok, "lowerbudget");
      }
      continue;
    }
    if (!in_effect) continue;
    if (tok.name == "TimeOfDayData" && !tok.closing) {
      out.tod_start_h = xml_attr_i32(tok, "startH");
      out.tod_start_m = xml_attr_i32(tok, "startM");
      out.tod_end_h = xml_attr_i32(tok, "endH", 24);
      out.tod_end_m = xml_attr_i32(tok, "endM");
    } else if (tok.name == "EmitterProperties") {
      sec = tok.closing ? EffectSection::kRoot : EffectSection::kEmitter;
      if (!tok.closing) out.emitter_type = std::string(xml_attr(tok, "type"));
    } else if (tok.name == "Behavior") {
      sec = tok.closing ? EffectSection::kRoot : EffectSection::kBehavior;
    } else if (tok.name == "Render") {
      sec = tok.closing ? EffectSection::kRoot : EffectSection::kRender;
    } else if (tok.name == "Material") {
      in_material = !tok.closing;
    } else if (!tok.closing) {
      (void)in_material;
      if (sec == EffectSection::kEmitter)
        parse_emitter_prop_tag(tok, out);
      else if (sec == EffectSection::kBehavior)
        parse_behavior_tag(tok, out);
      else if (sec == EffectSection::kRender)
        parse_render_tag(tok, out);
    }
  }
  return out.version > 0 || !out.emitter_type.empty() || !out.particle_type.empty();
}

bool parse_composite_effect_xml(std::string_view xml, CompositeEffectSpec& out) {
  out = CompositeEffectSpec{};
  bool in_composite = false;
  CompositeSubEffect* cur = nullptr;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "Composite") {
      in_composite = !tok.closing;
      continue;
    }
    if (!in_composite) continue;
    if (tok.name == "RepeatPeriod" && !tok.closing) {
      out.repeat_period = xml_attr_f32(tok, "time");
    } else if (tok.name == "Effect") {
      cur = tok.closing ? nullptr : &out.effects.emplace_back();
    } else if (cur && !tok.closing) {
      if (tok.name == "EmitterName")
        cur->emitter_name = std::string(xml_attr(tok, "name"));
      else if (tok.name == "FileName")
        cur->file_name = std::string(xml_attr(tok, "name"));
      else if (tok.name == "PosOffset")
        cur->pos_offset = read_v4(tok);
      else if (tok.name == "StartOffset")
        cur->start_offset = xml_attr_f32(tok, "time");
      else if (tok.name == "FinishOffset")
        cur->finish_offset = xml_attr_f32(tok, "time");
    }
  }
  return !out.effects.empty() || out.repeat_period > 0.0f;
}

bool parse_track_effects_xml(std::string_view xml, TrackSystemEffects& out) {
  out = TrackSystemEffects{};
  bool in_track = false;
  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "Track") {
      in_track = !tok.closing;
      continue;
    }
    if (in_track && !tok.closing && tok.name == "SystemEffect") {
      TrackSystemEffectEntry e;
      e.file = std::string(xml_attr(tok, "file"));
      e.system_name = std::string(xml_attr(tok, "system_name"));
      if (!e.file.empty() || !e.system_name.empty()) out.system_effects.push_back(std::move(e));
    }
  }
  return !out.system_effects.empty();
}

}  // namespace fh1
