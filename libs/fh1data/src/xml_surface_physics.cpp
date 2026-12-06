#include "fh1data/xml_surface_physics.h"

#include <algorithm>
#include <iterator>

#include "fh1data/xml_scan.h"

namespace fh1 {
namespace {

constexpr std::string_view kCanonicalSurfaces[] = {
    "Asphalt",
    "Dirt",
    "Grass",
    "GuardRail",
    "ConcreteBarrier",
    "Asphault2",
    "RumbleStrip",
    "CarAluminum",
    "CarCarbonFiber",
    "Invisible",
    "Brick",
    "RubberTire",
    "RubberCone",
    "Grasscrete",
    "WireFence",
    "Wood",
    "SafetyPlastic",
    "CarPartAluminum",
    "CarPartCarbonFiber",
    "RubberTireSpringy",
    "AsphaultNoPenalty",
    "Asphault2NoPenalty",
    "HayBails",
    "Gravel",
    "Sand",
    "SlowGrass",
    "SlowAsphault",
    "Quicksand",
    "Concrete",
    "Concrete2",
    "CarPartAluminumSmall",
    "CarPartCarbonFiberSmall",
    "BrakeMarkerPlastic",
    "FoamBarrier",
    "ConcreteNoPenalty",
    "Concrete2NoPenalty",
    "ConcreteSlow",
    "Concrete2Slow",
    "BrickNoPenalty",
    "BumpyAsphaltSlight",
    "BumpyAsphaltModerate",
    "BumpyAsphaltExtreme",
    "BumpyConcreteSlight",
    "BumpyConcreteModerate",
    "BumpyConcreteExtreme",
    "ConcreteHighFriction",
    "CobblestoneBig",
    "CobblestoneBig2",
    "CobblestoneSmall",
    "CameraCollision",
    "Leaf1",
    "Leaf2",
    "Leaf3",
    "Leaf4",
    "Leaf5",
    "GravelBits",
    "Litter",
    "Trackway",
    "BowlingPin",
    "BowlingPinGold",
    "SmashableWood",
    "SmashableMetal",
    "SmashableConcrete",
    "SmashablePlastic",
    "SmashableRoadCone",
    "SmashableParasol",
    "SmashableSpeedCameraBox",
    "SmashableSpeedCameraPole",
    "RallyGrass",
    "Dirt2",
    "Dirt3",
    "RallyGravel",
};

constexpr std::string_view kKnownCategories[] = {
    "Car",       "Cone",       "Tire",  "HardWorld",  "SoftWorld",   "RumbleStrip", "TireWall",
    "GuardRail", "GenCollObj", "Pylon", "SoccerBall", "NoCollision", "Smashable",
};

bool is_known_category(std::string_view name) {
  return std::find(std::begin(kKnownCategories), std::end(kKnownCategories), name) != std::end(kKnownCategories);
}

uint8_t clamp_channel(float v) {
  if (v <= 0.0f) return 0;
  if (v >= 255.0f) return 255;
  return static_cast<uint8_t>(v + 0.5f);
}

void parse_category_pair_node(const XmlTag& tok, std::vector<SurfaceCategoryPair>& out) {
  SurfaceCategoryPair pair;
  pair.category0 = std::string(xml_attr(tok, "Category0"));
  pair.category1 = std::string(xml_attr(tok, "Category1"));
  pair.friction_coefficient = xml_attr_f32(tok, "FrictionCoefficient", 0.5f);
  pair.has_low_speed_friction = xml_has_attr(tok, "LowSpeedFrictionCoefficient");
  pair.low_speed_friction_coefficient = xml_attr_f32(tok, "LowSpeedFrictionCoefficient", 0.0f);
  pair.elasticity = xml_attr_f32(tok, "Elasticity", 0.1f);
  pair.friction_noise_freq_scale = xml_attr_f32(tok, "FrictionNoiseFreqScale", 0.0f);
  pair.friction_noise_input0 = xml_attr_f32(tok, "FrictionNoiseInputNoise0", 0.0f);
  pair.friction_noise_input1 = xml_attr_f32(tok, "FrictionNoiseInputNoise1", 0.0f);
  pair.friction_noise_output_add0 = xml_attr_f32(tok, "FrictionNoiseOutputFricAdd0", 0.0f);
  pair.friction_noise_output_add1 = xml_attr_f32(tok, "FrictionNoiseOutputFricAdd1", 0.0f);
  out.push_back(std::move(pair));
}

void parse_car_world_mod_tag(const XmlTag& tok, CarWorldCollFricMods& mods) {
  const float v = xml_attr_f32(tok, "value");
  if (tok.name == "CarUpAxisY0")
    mods.car_up_axis_y0 = v;
  else if (tok.name == "CarUpAxisY1")
    mods.car_up_axis_y1 = v;
  else if (tok.name == "FrictionScale0")
    mods.friction_scale0 = v;
  else if (tok.name == "FrictionScale1")
    mods.friction_scale1 = v;
  else if (tok.name == "CarDamageScalar")
    mods.car_damage_scalar = v;
  else if (tok.name == "ChaseCamSpringMultiplier")
    mods.chase_cam_spring_multiplier = v;
}

bool parse_surface_noise_tag(const XmlTag& tok, SurfaceNoiseParams& n) {
  const float v = xml_attr_f32(tok, "value");
  if (tok.name == "SurfaceNoiseNormLoadScale0") {
    n.norm_load_scale0 = v;
  } else if (tok.name == "SurfaceNoiseNormLoadScale1") {
    n.norm_load_scale1 = v;
  } else if (tok.name == "SurfaceNoiseNormLoadScaleTorque0") {
    n.norm_load_scale_torque0 = v;
  } else if (tok.name == "SurfaceNoiseNormLoadScaleTorque1") {
    n.norm_load_scale_torque1 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqMax0") {
    n.rand_freq_max0 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqMax1") {
    n.rand_freq_max1 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqMin0") {
    n.rand_freq_min0 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqMin1") {
    n.rand_freq_min1 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqSpeedScale0") {
    n.rand_freq_speed_scale0 = v;
  } else if (tok.name == "SurfaceNoiseRandFreqSpeedScale1") {
    n.rand_freq_speed_scale1 = v;
  } else if (tok.name == "SurfaceNoiseSpeedScale0") {
    n.speed_scale0 = v;
  } else if (tok.name == "SurfaceNoiseSpeedScale1") {
    n.speed_scale1 = v;
  } else if (tok.name == "SurfaceNoiseSpeedScaleTorque0") {
    n.speed_scale_torque0 = v;
  } else if (tok.name == "SurfaceNoiseSpeedScaleTorque1") {
    n.speed_scale_torque1 = v;
  } else if (tok.name == "SurfaceNoiseTorqueScale") {
    n.torque_scale = v;
  } else if (tok.name == "SurfaceNoiseTorqueVel") {
    n.torque_vel = v;
  } else {
    return false;
  }
  return true;
}

void parse_surface_detail_tag(const XmlTag& tok, bool in_debug_color, SurfacePhysicsDetail& s) {
  if (parse_surface_noise_tag(tok, s.noise)) return;
  const float v = xml_attr_f32(tok, "value");
  if (in_debug_color) {
    if (tok.name == "ColorRed") s.debug_color[0] = clamp_channel(v);
    if (tok.name == "ColorGreen") s.debug_color[1] = clamp_channel(v);
    if (tok.name == "ColorBlue") s.debug_color[2] = clamp_channel(v);
    if (tok.name == "ColorAlpha") s.debug_color[3] = clamp_channel(v);
    return;
  }
  if (tok.name == "HeatTireScale") {
    s.heat_tire_scale = v;
  } else if (tok.name == "MinimumArcadeGripValue") {
    s.minimum_arcade_grip_value = v;
  } else if (tok.name == "OffRoadWetFrictionScale") {
    s.off_road_wet_friction_scale = v;
  } else if (tok.name == "OffRoadWetPeakSA") {
    s.off_road_wet_peak_sa = v;
  } else if (tok.name == "SteeringMaxGeesMultiplier") {
    s.steering_max_gees_multiplier = v;
  } else if (tok.name == "ChaseCamSpringMultiplier") {
    s.chase_cam_spring_multiplier = v;
  } else if (tok.name == "CarDamageScalar") {
    s.car_damage_scalar = v;
  } else if (tok.name == "TCSFullEffectMultiplier") {
    s.tcs_full_effect_mult = v;
  } else if (tok.name == "TCSFullSteerSlipScaleAWDMultiplier") {
    s.tcs_full_steer_slip_awd = v;
  } else if (tok.name == "TCSFullSteerSlipScaleFWDMultiplier") {
    s.tcs_full_steer_slip_fwd = v;
  } else if (tok.name == "TCSFullSteerSlipScaleRWDMultiplier") {
    s.tcs_full_steer_slip_rwd = v;
  } else if (tok.name == "LatTorqueScale0") {
    s.lat_torque_scale0 = v;
  } else if (tok.name == "LatTorqueScale1") {
    s.lat_torque_scale1 = v;
  } else if (tok.name == "LatTorqueScaleSlipAngle0") {
    s.lat_torque_scale_sa0 = v;
  } else if (tok.name == "LatTorqueScaleSlipAngle1") {
    s.lat_torque_scale_sa1 = v;
  } else if (tok.name == "TorqueLateralCoeff0") {
    s.torque_lateral_coeff0 = v;
  } else if (tok.name == "TorqueLateralCoeff1") {
    s.torque_lateral_coeff1 = v;
  } else if (tok.name == "TorqueLongitudinalCoeff0") {
    s.torque_longitudinal_coeff0 = v;
  } else if (tok.name == "TorqueLongitudinalCoeff1") {
    s.torque_longitudinal_coeff1 = v;
  } else if (tok.name == "TorqueVel0") {
    s.torque_vel0 = v;
  } else if (tok.name == "TorqueVel1") {
    s.torque_vel1 = v;
  }
}

SurfacePhysicsDetail* find_or_add_surface(SurfacePhysicsTable& table, std::string_view name) {
  for (auto& s : table.surfaces) {
    if (s.name == name) return &s;
  }
  SurfacePhysicsDetail d;
  d.name = std::string(name);
  d.canonical_index = find_canonical_fh1_surface_index(name);
  table.surfaces.push_back(std::move(d));
  return &table.surfaces.back();
}

enum class Section { kNone, kList, kCategories, kCatPairs, kCarMods, kDefs };

}  // namespace

std::span<const std::string_view> canonical_fh1_surface_names() {
  return kCanonicalSurfaces;
}

int32_t find_canonical_fh1_surface_index(std::string_view name) {
  for (size_t i = 0; i < std::size(kCanonicalSurfaces); ++i) {
    if (kCanonicalSurfaces[i] == name) return static_cast<int32_t>(i);
  }
  return -1;
}

bool parse_surface_physics_table(std::string_view xml, SurfacePhysicsTable& out) {
  out = SurfacePhysicsTable{};
  Section sec = Section::kNone;
  bool seen_root = false;
  bool in_debug_color = false;
  bool in_friction = false;
  bool in_offroad = false;
  bool in_steer_torque = false;
  SurfacePhysicsDetail* cur = nullptr;

  size_t pos = 0;
  XmlTag tok;
  while (next_xml_tag(xml, pos, tok)) {
    if (tok.name == "Root") {
      seen_root = true;
      continue;
    }
    if (tok.name == "SurfaceTypesList") {
      sec = tok.closing ? Section::kNone : Section::kList;
      continue;
    }
    if (tok.name == "SurfaceCategories") {
      sec = tok.closing ? Section::kNone : Section::kCategories;
      continue;
    }
    if (tok.name == "CategoryToCategoryParams") {
      sec = tok.closing ? Section::kNone : Section::kCatPairs;
      continue;
    }
    if (tok.name == "CarWorldCollFricMods") {
      sec = tok.closing ? Section::kNone : Section::kCarMods;
      continue;
    }
    if (tok.name == "SurfaceTypes") {
      sec = tok.closing ? Section::kNone : Section::kDefs;
      if (tok.closing) cur = nullptr;
      continue;
    }

    if (sec == Section::kList && !tok.closing && tok.name == "SurfaceType") {
      const std::string_view val = xml_attr(tok, "value");
      if (!val.empty()) {
        out.surface_list.emplace_back(val);
        find_or_add_surface(out, val);
      }
      continue;
    }
    if (sec == Section::kCategories && !tok.closing) {
      if (is_known_category(tok.name) || !tok.name.empty()) out.categories.push_back(tok.name);
      continue;
    }
    if (sec == Section::kCatPairs && !tok.closing && tok.name == "Node") {
      parse_category_pair_node(tok, out.category_pairs);
      continue;
    }
    if (sec == Section::kCarMods && !tok.closing) {
      parse_car_world_mod_tag(tok, out.car_world_coll_mods);
      continue;
    }
    if (sec != Section::kDefs) continue;

    if (!cur) {
      if (!tok.closing && (xml_has_attr(tok, "Category") || find_canonical_fh1_surface_index(tok.name) >= 0)) {
        cur = find_or_add_surface(out, tok.name);
        cur->defined = true;
        cur->category = std::string(xml_attr(tok, "Category"));
        if (tok.self_closing) cur = nullptr;
      }
      continue;
    }

    if (tok.closing && tok.name == cur->name) {
      cur = nullptr;
      in_debug_color = false;
      in_friction = false;
      in_offroad = false;
      in_steer_torque = false;
      continue;
    }
    if (tok.name == "DebugColor") {
      in_debug_color = !tok.closing;
    } else if (tok.name == "Friction") {
      in_friction = !tok.closing;
    } else if (tok.name == "Offroad") {
      in_offroad = !tok.closing;
    } else if (tok.name == "SteerTorque") {
      in_steer_torque = !tok.closing;
    } else if (!tok.closing) {
      (void)in_friction;
      (void)in_offroad;
      (void)in_steer_torque;
      parse_surface_detail_tag(tok, in_debug_color, *cur);
    }
  }
  return seen_root || !out.surface_list.empty() || !out.category_pairs.empty() || !out.surfaces.empty();
}

const SurfaceCategoryPair* find_surface_category_pair(const SurfacePhysicsTable& table, std::string_view cat0,
                                                      std::string_view cat1) {
  for (const auto& p : table.category_pairs) {
    if ((p.category0 == cat0 && p.category1 == cat1) || (p.category0 == cat1 && p.category1 == cat0)) {
      return &p;
    }
  }
  return nullptr;
}

}  // namespace fh1
