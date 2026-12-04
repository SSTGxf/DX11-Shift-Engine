// Motorsport Real-Time Multi-Page Telemetry HUD Suite (UI-15).
// Renders authentic FM3/FM4 driving telemetry pages directly onto carview::ui::List:
//   Page 0: General (Power, Torque, Boost, RPM, Gear, Pedal bars)
//   Page 1: Friction Circle & G-Meter (Lat/Lon G + 4-wheel slip/load)
//   Page 2: Suspension Travel & Ride Height (4-corner compression bars)
//   Page 3: Tyres & Heat (4-corner 3-Zone Inner/Mid/Outer thermal gradient + PSI + Wear + Brakes + Fuel)
//   Page 4: Mechanical Damage (6-channel chassis diagram: Engine/Trans/Aero/Susp/Clutch/Steer)
#pragma once

#include <cstdint>

#include "drive/motorsport_sim.h"
#include "drive/vehicle.h"
#include "ui.h"

namespace carview {

enum class TelemetryPage : int {
  kOff = -1,
  kGeneral = 0,
  kFriction = 1,
  kSuspension = 2,
  kTyresHeat = 3,
  kDamage = 4,
};

uint32_t thermal_gradient_color(double temp_c);

void draw_motorsport_telemetry_hud(TelemetryPage page, const drive::Vehicle& vehicle,
                                   const drive::ConsumablesState& consumables, float x, float y, float w, float h,
                                   ui::List& out_list);

}  // namespace carview
