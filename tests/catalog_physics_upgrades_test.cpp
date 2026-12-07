// Wave D1: Schema-adaptive gamedb.slt physics/upgrade/swap synthetic SQLite tests.
#include <sqlite3.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "shift/catalog/racing_catalog.h"

namespace {

int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  if (!cond) {
    std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
    ++g_failures;
  }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

std::vector<uint8_t> build_sqlite_bytes(std::string_view sql) {
  sqlite3* db = nullptr;
  CHECK(sqlite3_open(":memory:", &db) == SQLITE_OK);
  char* err = nullptr;
  const int rc = sqlite3_exec(db, std::string(sql).c_str(), nullptr, nullptr, &err);
  if (rc != SQLITE_OK) {
    std::fprintf(stderr, "sqlite build error: %s\n", err ? err : "?");
    sqlite3_free(err);
    CHECK(false);
  }
  sqlite3_int64 sz = 0;
  unsigned char* raw = sqlite3_serialize(db, "main", &sz, 0);
  CHECK(raw != nullptr && sz > 0);
  std::vector<uint8_t> out(raw, raw + sz);
  sqlite3_free(raw);
  sqlite3_close(db);
  return out;
}

// Synthetic ForzaTech-shaped gamedb.slt with two distinct vehicles:
//   - Car 101 ("LIGHT_RWD_COUPE"): lightweight 1120 kg NA RWD 4-cyl sports coupe (PI 480)
//   - Car 202 ("HEAVY_AWD_SUPER"): heavy 1640 kg twin-turbo AWD V10 supercar (PI 845)
//   - Plus Engine Swap 1099 (V8 swap) for Car 101, AWD Drivetrain Swap for Car 101,
//     Twin Turbo & Centrifugal Supercharger aspiration swaps, and full List_Upgrade* tables.
std::vector<uint8_t> make_rich_physics_gamedb() {
  std::string sql = R"SQL(
    CREATE TABLE RoadTrips (Id INTEGER PRIMARY KEY); CREATE TABLE Perks (Id INTEGER PRIMARY KEY);
 CREATE TABLE List_CarMake (
      ID INTEGER PRIMARY KEY, DisplayName TEXT, ManufacturerCode TEXT, CountryID INTEGER, IconPath TEXT );
    INSERT INTO List_CarMake VALUES (1, 'Apex', 'APX', 1, ''), (2, 'Veloce', 'VEL', 2, '');
 CREATE TABLE List_Cylinders ( Id INTEGER PRIMARY KEY, NumCylinders INTEGER, DisplayName TEXT, IsRotary INTEGER
    ); INSERT INTO List_Cylinders VALUES (1, 4, '4', 0), (4, 8, '8', 0), (5, 10, '10', 0);
 CREATE TABLE List_Aspiration ( Id INTEGER PRIMARY KEY, Name TEXT ); INSERT INTO List_Aspiration VALUES
      (1, 'Natural'), (2, 'Turbo'), (3, 'Twin Turbo'), (6, 'CSC');
 CREATE TABLE List_TireBrand ( Id INTEGER PRIMARY KEY, DisplayName TEXT ); INSERT INTO List_TireBrand VALUES
      (1, 'Apex Street'), (2, 'Veloce Corsa');
 CREATE TABLE Data_Car ( Id INTEGER PRIMARY KEY, MakeID INTEGER, Year INTEGER, DisplayName TEXT,
      ModelShort TEXT, MediaName TEXT, ClassID INTEGER, BaseCost INTEGER, PerformanceIndex REAL,
      DriveTypeID INTEGER, CurbWeight REAL, WeightDistribution REAL, NumGears INTEGER, SimPeakPower REAL,
      SimPeakTorque REAL, SimRedlineAngVel REAL, BodyAeroLongitudinalDrag REAL,
      BodyAeroForwardDownforceFront REAL, BodyAeroForwardDownforceRear REAL, FrontTireWidthMM REAL,
      FrontTireAspect REAL, FrontWheelDiameterIN REAL, RearTireWidthMM REAL, RearTireAspect REAL,
      RearWheelDiameterIN REAL, FrontStockRideHeight REAL, RearStockRideHeight REAL,
      OffRoadEnginePowerScale REAL, OffRoadFrontWheelGripScale REAL, OffRoadRearWheelGripScale REAL,
      SimLatGees120MPH REAL, CylinderID INTEGER, AspirationTypeId INTEGER, TireBrandID INTEGER,
      IsSelectable INTEGER, IsDrivable INTEGER ); INSERT INTO Data_Car VALUES
      (101, 1, 2013, 'Apex Light Coupe', 'Light Coupe', 'LIGHT_RWD_COUPE', 3, 28000, 0.480, 2,
       1120.0, 0.51, 6, 1550.0, 215.0, 785.40, 0.30, 5.0, 10.0,
       215.0, 45.0, 17.0, 225.0, 45.0, 17.0, 0.145, 0.150, 0.88, 0.85, 0.84, 0.94, 1, 1, 1, 1, 1),
      (202, 2, 2015, 'Veloce GT-X', 'GT-X', 'HEAVY_AWD_SUPER', 7, 240000, 0.846, 3,
       1640.0, 0.43, 7, 4850.0, 620.0, 890.12, 0.35, 38.0, 72.0,
       255.0, 35.0, 20.0, 325.0, 30.0, 20.0, 0.115, 0.120, 0.92, 0.95, 0.95, 1.24, 5, 3, 2, 1, 1);
 CREATE TABLE List_UpgradeCarBody (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, CarBodyID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER
    ); INSERT INTO List_UpgradeCarBody VALUES (1010, 101, 101000, 0, 1, 0), (2020, 202, 202000, 0, 1, 0);
 CREATE TABLE Data_CarBody ( Id INTEGER PRIMARY KEY, ModelWheelbase REAL, ModelFrontTrackOuter REAL,
      ModelRearTrackOuter REAL, ModelFrontStockRideHeight REAL, ModelRearStockRideHeight REAL );
    INSERT INTO Data_CarBody VALUES (101000, 2.57, 1.74, 1.76, 0.145, 0.150),
      (202000, 2.68, 1.94, 2.02, 0.115, 0.120);
 CREATE TABLE List_UpgradeCarBodyWeight (
      Id INTEGER PRIMARY KEY, CarBodyId INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      Mass REAL, CMBackFront REAL, CMHeight REAL, CMLeftRight REAL, BlockDimX REAL, BlockDimY REAL, BlockDimZ REAL
    ); INSERT INTO List_UpgradeCarBodyWeight VALUES
      (10110, 101000, 0, 1, 0,     1120.0, 0.51, 0.46, 0.50, 1.75, 1.25, 4.24),
      (10111, 101000, 1, 0, 1800,  1065.0, 0.51, 0.455, 0.50, 1.75, 1.25, 4.24),
      (10112, 101000, 2, 0, 4800,  1005.0, 0.505, 0.45, 0.50, 1.75, 1.25, 4.24),
      (10113, 101000, 3, 0, 11500,  935.0, 0.50, 0.44, 0.50, 1.75, 1.25, 4.24),
      (20210, 202000, 0, 1, 0,     1640.0, 0.43, 0.41, 0.50, 1.96, 1.15, 4.52),
      (20211, 202000, 3, 0, 14000, 1420.0, 0.43, 0.40, 0.50, 1.96, 1.15, 4.52);
 CREATE TABLE List_UpgradeCarBodyChassisStiffness (
      Id INTEGER PRIMARY KEY, CarbodyId INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, CMHeightDiff REAL, FrontLongFrictionScale REAL, RearLongFrictionScale REAL,
      FrontLatFrictionScale REAL, RearLatFrictionScale REAL );
    INSERT INTO List_UpgradeCarBodyChassisStiffness VALUES
      (10120, 101000, 0, 1, 0,    0.0,  1.0, 1.00, 1.00, 1.00, 1.00),
      (10123, 101000, 3, 0, 6200, 14.0, 1.0, 1.04, 1.04, 1.05, 1.05);
 CREATE TABLE Data_Engine (
      EngineID INTEGER PRIMARY KEY, DisplayName TEXT, Displacement REAL, MomentInertia REAL,
      PeakPowerKW REAL, PeakTorqueNM REAL, RedlineRPM REAL ); INSERT INTO Data_Engine VALUES
      (1001, '2.0L Boxer-4',  1998.0, 0.11, 155.0, 215.0, 7500.0),
      (1099, '6.2L V8 Swap',  6162.0, 0.19, 345.0, 595.0, 6800.0),
      (2002, '5.2L Twin-Turbo V10', 5204.0, 0.16, 485.0, 620.0, 8500.0);
 CREATE TABLE List_UpgradeEngine (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, EngineID INTEGER, Level INTEGER, IsStock INTEGER,
      Price INTEGER, MassDiff REAL, WeightDistDiff REAL ); INSERT INTO List_UpgradeEngine VALUES
      (3001, 101, 1001, 0, 1, 0,     0.0,  0.0), (3002, 101, 1099, 1, 0, 26000, 48.0, 0.025),
      (3010, 202, 2002, 0, 1, 0,     0.0,  0.0);
 CREATE TABLE List_TorqueCurve (
      TorqueCurveID INTEGER PRIMARY KEY, TorqueScale REAL, ZeroThrottleTorqueScale REAL, NumTorqueValues INTEGER,
      v0 REAL, v1 REAL, v2 REAL, v3 REAL, v4 REAL, v5 REAL, v6 REAL, v7 REAL, v8 REAL );
    INSERT INTO List_TorqueCurve VALUES
      (501, 215.0, 0.14, 9, 0.55, 0.72, 0.86, 0.94, 1.00, 0.98, 0.94, 0.89, 0.78),
      (502, 240.0, 0.14, 9, 0.54, 0.70, 0.85, 0.95, 1.00, 1.00, 0.97, 0.93, 0.85),
      (599, 595.0, 0.16, 9, 0.65, 0.82, 0.94, 1.00, 0.99, 0.96, 0.91, 0.84, 0.72),
      (602, 470.0, 0.15, 9, 0.58, 0.76, 0.90, 0.97, 1.00, 0.99, 0.96, 0.92, 0.83);
 CREATE TABLE List_UpgradeEngineCamshaft (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER, MassDiff REAL,
      TorqueCurveFullThrottleID INTEGER, TorqueCurveMaxRPM REAL, StallRPM REAL, StartRPM REAL, RedlineRPM REAL
    ); INSERT INTO List_UpgradeEngineCamshaft VALUES
      (4001, 1001, 0, 1, 0,    0.0, 501, 8000.0, 850.0, 2800.0, 7500.0),
      (4002, 1001, 1, 0, 1800, -1.0, 501, 8200.0, 900.0, 3000.0, 7750.0),
      (4003, 1001, 2, 0, 4200, -2.0, 502, 8500.0, 950.0, 3200.0, 8100.0),
      (4004, 1001, 3, 0, 9600, -3.5, 502, 9000.0, 1050.0, 3500.0, 8600.0),
      (4099, 1099, 0, 1, 0,    0.0, 599, 7400.0, 780.0, 2400.0, 6800.0),
      (4202, 2002, 0, 1, 0,    0.0, 602, 9200.0, 950.0, 3400.0, 8500.0);
 CREATE TABLE List_UpgradeEngineExhaust (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineExhaust VALUES
      (4100, 1001, 0, 1, 0,     0.0, 1.00), (4101, 1001, 1, 0, 1000, -4.0, 1.03),
      (4102, 1001, 2, 0, 2400, -8.0, 1.06), (4103, 1001, 3, 0, 4900, -13.0, 1.10);
 CREATE TABLE List_UpgradeEngineIntake (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineIntake VALUES
      (4200, 1001, 0, 1, 0,    0.0, 1.00), (4201, 1001, 1, 0, 750,  -1.0, 1.025),
      (4202, 1001, 2, 0, 1700, -2.5, 1.050), (4203, 1001, 3, 0, 3600, -4.0, 1.080);
 CREATE TABLE List_UpgradeEngineFuelSystem (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineFuelSystem VALUES
      (4300, 1001, 0, 1, 0,    0.0, 1.00), (4303, 1001, 3, 0, 3200, -1.5, 1.05);
 CREATE TABLE List_UpgradeEngineValves (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineValves VALUES
      (4310, 1001, 0, 1, 0,    0.0, 1.00), (4313, 1001, 3, 0, 3800, -1.0, 1.045);
 CREATE TABLE List_UpgradeEngineDisplacement (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineDisplacement VALUES
      (4320, 1001, 0, 1, 0,    0.0, 1.00), (4323, 1001, 3, 0, 4800, 2.0, 1.07);
 CREATE TABLE List_UpgradeEnginePistonsCompression (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEnginePistonsCompression VALUES
      (4330, 1001, 0, 1, 0,    0.0, 1.00), (4333, 1001, 3, 0, 4400, -2.0, 1.06);
 CREATE TABLE List_UpgradeEngineOilCooling (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, TorqueScale REAL ); INSERT INTO List_UpgradeEngineOilCooling VALUES
      (4340, 1001, 0, 1, 0,    0.0, 1.00), (4343, 1001, 3, 0, 1800, 3.0, 1.02);
 CREATE TABLE List_UpgradeEngineFlywheel (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, MomentInertia REAL ); INSERT INTO List_UpgradeEngineFlywheel VALUES
      (4350, 1001, 0, 1, 0,    0.0, 0.09), (4353, 1001, 3, 0, 2600, -5.0, 0.045);
 CREATE TABLE List_UpgradeEngineIntercooler (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, MaxScaleScale REAL ); INSERT INTO List_UpgradeEngineIntercooler VALUES
      (4360, 1001, 0, 1, 0,    0.0, 1.00), (4363, 1001, 3, 0, 3200, 5.0, 1.08),
      (4370, 2002, 0, 1, 0,    0.0, 1.00);
 CREATE TABLE List_UpgradeEngineTurboTwin (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, MinScale REAL, MaxScale REAL, RobScale REAL, MomentInertia REAL,
      PowerMinScale REAL, PowerMaxScale REAL ); INSERT INTO List_UpgradeEngineTurboTwin VALUES
      (4501, 1001, 1, 0, 14500, 20.0, 1.06, 1.38, 0.96, 16.0, 10.0, 122.0),
      (4502, 1001, 2, 0, 18500, 22.0, 1.08, 1.50, 0.96, 17.0, 10.0, 128.0),
      (4503, 1001, 3, 0, 24000, 24.0, 1.10, 1.65, 0.95, 18.0, 10.0, 135.0),
      (4600, 2002, 0, 1, 0,     0.0,  1.05, 1.32, 0.97, 15.0, 10.0, 130.0);
 CREATE TABLE List_UpgradeEngineCSC (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, ZeroRPMScale REAL, RedlineRPMScale REAL, RobScale REAL );
    INSERT INTO List_UpgradeEngineCSC VALUES (4551, 1001, 1, 0, 11000, 17.0, 1.05, 1.32, 0.96);
 CREATE TABLE List_NAEngineUpgradeTorque (
      Id INTEGER PRIMARY KEY, EngineID INTEGER, Level INTEGER, TorqueScale REAL );
    INSERT INTO List_NAEngineUpgradeTorque VALUES (1, 1001, 0, 1.00), (2, 1001, 3, 1.03);
 CREATE TABLE OptionalRallyUpgrades ( Id INTEGER PRIMARY KEY, Ordinal INTEGER, RallyKitAvailable INTEGER );
    INSERT INTO OptionalRallyUpgrades VALUES (1, 101, 1);
 CREATE TABLE Data_Drivetrain ( DrivetrainID INTEGER PRIMARY KEY, DrivetypeID INTEGER );
  )SQL";
  sql += R"SQL(
    INSERT INTO Data_Drivetrain VALUES (5001, 2), (5002, 3), (5202, 3);
 CREATE TABLE List_UpgradeDrivetrain (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER,
      Price INTEGER, MassDiff REAL, WeightDistDiff REAL ); INSERT INTO List_UpgradeDrivetrain VALUES
      (5101, 101, 5001, 0, 1, 0,     0.0,  0.0), (5102, 101, 5002, 1, 0, 12500, 42.0, 0.025),
      (5200, 202, 5202, 0, 1, 0,     0.0,  0.0);
 CREATE TABLE List_UpgradeDrivetrainTransmission (
      Id INTEGER PRIMARY KEY, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, FinalDriveRatio REAL, NumGears INTEGER, GearShiftTime REAL, MomentInertia REAL,
      GearRatio0 REAL, GearRatio1 REAL, GearRatio2 REAL, GearRatio3 REAL,
      GearRatio4 REAL, GearRatio5 REAL, GearRatio6 REAL, GearRatio7 REAL, GearRatio8 REAL );
    INSERT INTO List_UpgradeDrivetrainTransmission VALUES
      (6001, 5001, 0, 1, 0,    0.0,  4.10, 7, 0.18, 0.08, -3.44, 3.63, 2.19, 1.54, 1.21, 1.00, 0.77, 0.0, 0.0),
      (6002, 5001, 1, 0, 1500, -2.0, 4.10, 7, 0.13, 0.07, -3.44, 3.55, 2.22, 1.58, 1.24, 1.01, 0.80, 0.0, 0.0),
      (6003, 5001, 3, 0, 7200, -7.0, 4.30, 7, 0.06, 0.05, -3.30, 3.40, 2.28, 1.66, 1.30, 1.05, 0.84, 0.0, 0.0),
      (6011, 5002, 0, 1, 0,    0.0,  3.90, 7, 0.16, 0.08, -3.38, 3.58, 2.15, 1.50, 1.18, 0.96, 0.76, 0.0, 0.0),
      (6013, 5002, 3, 0, 7500, -7.0, 4.15, 7, 0.06, 0.05, -3.25, 3.35, 2.24, 1.63, 1.27, 1.03, 0.82, 0.0, 0.0),
      (6200, 5202, 0, 1, 0,    0.0,  3.45, 8, 0.08, 0.06, -3.12, 3.90, 2.65, 1.94, 1.48, 1.18, 0.96, 0.78, 0.0);
 CREATE TABLE List_UpgradeDrivetrainDifferential (
      Id INTEGER PRIMARY KEY, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER, MassDiff REAL,
      RearToqueSplit REAL, FrontLimitedSlipTorqueAccel REAL, FrontLimitedSlipTorqueDecel REAL,
      RearLimitedSlipTorqueAccel REAL, RearLimitedSlipTorqueDecel REAL,
      CenterLimitedSlipTorqueAccel REAL, CenterLimitedSlipTorqueDecel REAL );
    INSERT INTO List_UpgradeDrivetrainDifferential VALUES
      (6101, 5001, 0, 1, 0,    0.0, 1.00, 0.0,   0.0,   420.0,  210.0,  0.0,   0.0),
      (6103, 5001, 3, 0, 5200, -2.5, 1.00, 0.0,   0.0,   1400.0, 820.0,  0.0,   0.0),
      (6111, 5002, 0, 1, 0,    0.0, 0.65, 480.0, 220.0, 680.0,  340.0,  850.0, 420.0),
      (6113, 5002, 3, 0, 5600, -2.5, 0.68, 980.0, 490.0, 1500.0, 880.0, 1650.0, 820.0),
      (6210, 5202, 0, 1, 0,    0.0, 0.70, 560.0, 280.0, 1100.0, 600.0, 1200.0, 650.0);
 CREATE TABLE List_UpgradeDrivetrainClutch (
      Id INTEGER PRIMARY KEY, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, ClutchMaxTorque REAL, ClutchInTime REAL, ClutchOutTime REAL );
    INSERT INTO List_UpgradeDrivetrainClutch VALUES (6201, 5001, 0, 1, 0,    0.0,  360.0, 0.14, 0.16),
      (6202, 5001, 1, 0, 900,  -1.5, 480.0, 0.11, 0.12), (6203, 5001, 3, 0, 4200, -5.5, 920.0, 0.06, 0.07),
      (6211, 5002, 0, 1, 0,    0.0,  520.0, 0.12, 0.14), (6213, 5002, 3, 0, 4500, -5.5, 1050.0, 0.06, 0.07),
      (6220, 5202, 0, 1, 0,    0.0,  950.0, 0.07, 0.08);
 CREATE TABLE List_UpgradeDrivetrainDriveline (
      Id INTEGER PRIMARY KEY, DrivetrainID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, MomentInertia REAL ); INSERT INTO List_UpgradeDrivetrainDriveline VALUES
      (6301, 5001, 0, 1, 0,    0.0, 0.05), (6303, 5001, 3, 0, 2800, -4.5, 0.025);
 CREATE TABLE List_UpgradeBrakes (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, BrakeTorqueSlider REAL, BrakeBiasSlider REAL, GameFrictionScaleBraking REAL );
    INSERT INTO List_UpgradeBrakes VALUES (7001, 101, 0, 1, 0,    0.0,  0.50, 0.56, 1.00),
      (7002, 101, 1, 0, 1200, -2.0, 0.58, 0.55, 1.06), (7003, 101, 2, 0, 2900, -5.0, 0.66, 0.54, 1.13),
      (7004, 101, 3, 0, 6100, -9.0, 0.78, 0.53, 1.22), (7200, 202, 0, 1, 0,    0.0,  0.72, 0.52, 1.18);
 CREATE TABLE List_SpringDamperPhysics ( SpringDamperPhysicsID INTEGER PRIMARY KEY,
      DefSpringRate REAL, DefDampenBumpRate REAL, DefDampenReboundRate REAL, DefRideHeight REAL );
    INSERT INTO List_SpringDamperPhysics VALUES (8001, 30.0, 2.4, 3.6, 0.145), (8002, 32.0, 2.5, 3.8, 0.150),
      (8003, 52.0, 4.1, 6.2, 0.105), (8004, 56.0, 4.3, 6.5, 0.110), (8201, 46.0, 3.6, 5.4, 0.115),
      (8202, 50.0, 3.8, 5.8, 0.120);
 CREATE TABLE List_UpgradeSpringDamper (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, FrontSpringDamperPhysicsID INTEGER, RearSpringDamperPhysicsID INTEGER );
    INSERT INTO List_UpgradeSpringDamper VALUES (8101, 101, 0, 1, 0,    0.0,  8001, 8002),
      (8103, 101, 3, 0, 6800, -9.0, 8003, 8004), (8200, 202, 0, 1, 0,    0.0,  8201, 8202);
 CREATE TABLE List_AntiSwayPhysics ( AntiSwayPhysicsID INTEGER PRIMARY KEY, DefSwaybarStiffness REAL );
    INSERT INTO List_AntiSwayPhysics VALUES (8501, 11.0), (8502, 10.0), (8503, 21.0), (8504, 19.5),
      (8601, 17.5), (8602, 16.5);
 CREATE TABLE List_UpgradeAntiSwayFront (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, AntiSwayPhysicsID INTEGER ); INSERT INTO List_UpgradeAntiSwayFront VALUES
      (8701, 101, 0, 1, 0,    0.0,  8501), (8703, 101, 3, 0, 3100, -2.5, 8503),
      (8710, 202, 0, 1, 0,    0.0,  8601);
 CREATE TABLE List_UpgradeAntiSwayRear (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, AntiSwayPhysicsID INTEGER ); INSERT INTO List_UpgradeAntiSwayRear VALUES
      (8801, 101, 0, 1, 0,    0.0,  8502), (8803, 101, 3, 0, 3100, -2.5, 8504),
      (8810, 202, 0, 1, 0,    0.0,  8602);
 CREATE TABLE List_TireFrictionCurve (
      FrictionCurveID INTEGER PRIMARY KEY, FrictionScale REAL, NumCurveValues INTEGER,
      v0 REAL, v1 REAL, v2 REAL, v3 REAL, v4 REAL ); INSERT INTO List_TireFrictionCurve VALUES
      (9001, 1.00, 5, 0.0, 0.65, 1.00, 0.94, 0.85), (9002, 1.12, 5, 0.0, 0.68, 1.00, 0.95, 0.86),
      (9003, 1.26, 5, 0.0, 0.72, 1.00, 0.96, 0.88);
 CREATE TABLE List_TireFrictionMultiCurve (
      FrictionMultiCurveID INTEGER PRIMARY KEY, MaxSlip REAL, MinLoadCurve REAL, MaxLoadCurve REAL, LoadClamp REAL,
      TireFrictionCurveID0 INTEGER, TireFrictionCurveID1 INTEGER );
    INSERT INTO List_TireFrictionMultiCurve VALUES (9101, 16.0, 10.0, 1000.0, 5000.0, 9001, 9001),
      (9102, 16.0, 10.0, 1000.0, 5000.0, 9002, 9002), (9103, 16.0, 10.0, 1000.0, 5000.0, 9003, 9003);
 CREATE TABLE List_TireCompound ( TireCompoundID INTEGER PRIMARY KEY, TireBrandID INTEGER,
      TorqueFreeLatFrictionScale REAL, TorqueFreeLongFrictionScaleBrake REAL, TireMod_FrictionScale REAL,
      FrictionMultiCurveLateralID INTEGER, FrictionMultiCurveLongitudinalID INTEGER );
    INSERT INTO List_TireCompound VALUES (9201, 1, 1.00, 1.00, 1.00, 9101, 9101),
      (9202, 1, 1.06, 1.04, 1.00, 9102, 9102), (9203, 2, 1.12, 1.10, 1.05, 9103, 9103);
 CREATE TABLE List_UpgradeTireCompound (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      TireCompoundID INTEGER, TireBrandID INTEGER ); INSERT INTO List_UpgradeTireCompound VALUES
      (9301, 101, 0, 1, 0,    9201, 1), (9302, 101, 1, 0, 2200, 9202, 1), (9303, 101, 3, 0, 9600, 9203, 2),
      (9400, 202, 0, 1, 0,    9203, 2);
 CREATE TABLE List_AeroPhysics (
      AeroPhysicsID INTEGER PRIMARY KEY, Drag0 REAL, Drag1 REAL, Downforce0 REAL, Downforce1 REAL, DefaultTuneSlider REAL
    ); INSERT INTO List_AeroPhysics VALUES (9501, 4.0,  11.0,  45.0,  115.0, 0.5),
      (9502, 7.0,  19.0,  80.0,  210.0, 0.5);
 CREATE TABLE List_UpgradeCarBodyFrontBumper (
      Id INTEGER PRIMARY KEY, CarBodyID INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, AeroPhysicsID INTEGER ); INSERT INTO List_UpgradeCarBodyFrontBumper VALUES
      (9601, 101000, 0, 1, 0,    0.0, 0), (9603, 101000, 3, 0, 3200, 2.0, 9501);
 CREATE TABLE List_UpgradeRearWing (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      MassDiff REAL, AeroPhysicsID INTEGER ); INSERT INTO List_UpgradeRearWing VALUES
      (9701, 101, 0, 1, 0,    0.0, 0), (9703, 101, 3, 0, 4800, 4.0, 9502);
  )SQL";
  return build_sqlite_bytes(sql);
}

// Minimal FM3/FM4-style synthetic DB missing most List_Upgrade* tables to verify
// schema-adaptive alias lookup & deterministic upgrade/swap fallback.
std::vector<uint8_t> make_minimal_fallback_gamedb() {
  return build_sqlite_bytes(R"SQL(
    CREATE TABLE List_DigitalGauges (Id INTEGER PRIMARY KEY); CREATE TABLE Data_Car (
      Id INTEGER PRIMARY KEY, MakeID INTEGER, Year INTEGER, DisplayName TEXT, MediaName TEXT,
      PerformanceIndex REAL, DriveTypeID INTEGER, CurbWeight REAL, WeightDistribution REAL,
      NumGears INTEGER, SimPeakPower REAL, SimPeakTorque REAL, SimRedlineAngVel REAL,
      BodyAeroLongitudinalDrag REAL, SimLatGees120MPH REAL, IsSelectable INTEGER, IsDrivable INTEGER );
    INSERT INTO Data_Car VALUES (501, 1, 1998, 'Classic Hatch', 'CLASSIC_HATCH_98', 360.0, 1, 1080.0, 0.61, 5,
       1320.0, 178.0, 816.81, 0.33, 0.88, 1, 1);
 CREATE TABLE List_UpgradeWeightReduction (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER, Mass REAL );
    INSERT INTO List_UpgradeWeightReduction VALUES (1, 501, 0, 1, 0,     1080.0), (2, 501, 3, 0, 10500,  910.0);
 CREATE TABLE List_UpgradeTransmission (
      Id INTEGER PRIMARY KEY, Ordinal INTEGER, Level INTEGER, IsStock INTEGER, Price INTEGER,
      FinalDriveRatio REAL, NumGears INTEGER, GearShiftTime REAL,
      Gear0 REAL, Gear1 REAL, Gear2 REAL, Gear3 REAL, Gear4 REAL, Gear5 REAL, Gear6 REAL );
    INSERT INTO List_UpgradeTransmission VALUES
      (10, 501, 0, 1, 0,    4.40, 6, 0.19, -3.20, 3.23, 2.11, 1.46, 1.11, 0.85, 0.0),
      (11, 501, 3, 0, 6800, 4.55, 7, 0.06, -3.10, 3.35, 2.28, 1.65, 1.28, 1.03, 0.84);
  )SQL");
}

void test_seven_forward_gears_with_negative_reverse() {
  shift::catalog::ForzaSqliteCatalog cat;
  CHECK(cat.open_bytes(make_rich_physics_gamedb()));
  CHECK(cat.apply_sql_patch("UPDATE List_UpgradeDrivetrainTransmission SET NumGears=7 WHERE Id=6200;", "test"));
  shift::catalog::CatalogCarPhysicsRows rows;
  CHECK(cat.query_car_physics_rows(202, {}, rows));
  CHECK(rows.num_gears == 7);
  CHECK(rows.forward_gear_ratios().size() == 7u);
  CHECK(std::fabs(rows.gear_ratios[0] + 3.12) < 1e-6);
  CHECK(std::fabs(rows.gear_ratios[7] - 0.78) < 1e-6);
}

void test_stock_physics_row_extraction() {
  shift::catalog::ForzaSqliteCatalog cat;
  std::string err;
  CHECK(cat.open_bytes(make_rich_physics_gamedb(), "", &err));
  CHECK(cat.schema_info().detected_profile == "fh2");

  // 1. Lightweight NA RWD coupe (by id and by media_name)
  shift::catalog::CatalogCarPhysicsRows rwd;
  CHECK(cat.query_car_physics_rows(101, {}, rwd, &err));
  CHECK(rwd.loaded_from_db);
  CHECK(rwd.car_id == 101);
  CHECK(rwd.media_name == "LIGHT_RWD_COUPE");
  CHECK(rwd.drivetrain_layout == 1);  // RWD
  CHECK(rwd.aspiration_code == 'N');
  CHECK(rwd.has_rally_upgrades);
  CHECK(rwd.tire_brand_name == "Apex Street");
  CHECK(std::fabs(rwd.curb_mass_kg - 1120.0) < 0.5);
  CHECK(std::fabs(rwd.weight_dist_front - 0.51) < 1e-4);
  CHECK(std::fabs(rwd.cog_height_m - 0.46) < 1e-4);
  CHECK(std::fabs(rwd.wheelbase_m - 2.57) < 1e-4);
  CHECK(std::fabs(rwd.front_track_width_m - 1.74) < 1e-4);
  CHECK(std::fabs(rwd.rear_track_width_m - 1.76) < 1e-4);
  CHECK(std::fabs(rwd.front_tire_width_mm - 215.0) < 0.1);
  CHECK(std::fabs(rwd.rear_tire_width_mm - 225.0) < 0.1);
  CHECK(std::fabs(rwd.front_rim_diameter_in - 17.0) < 0.1);
  CHECK(std::fabs(rwd.redline_rpm - 7500.0) < 1.0);
  CHECK(std::fabs(rwd.idle_rpm - 850.0) < 1.0);
  CHECK(rwd.num_gears == 6);
  CHECK(std::fabs(rwd.final_drive - 4.10) < 1e-4);
  CHECK(rwd.gear_ratios[0] < -3.0);
  CHECK(std::fabs(rwd.gear_ratios[1] - 3.63) < 1e-4);
  CHECK(std::fabs(rwd.gear_ratios[6] - 0.77) < 1e-4);
  CHECK(rwd.forward_gear_ratios().size() == 6u);
  CHECK(rwd.peak_torque_nm > 205.0 && rwd.peak_torque_nm < 225.0);
  CHECK(rwd.peak_power_kw > 135.0 && rwd.peak_power_kw < 175.0);
  CHECK(rwd.curve("torque") != nullptr && rwd.curve("torque")->size() == 9u);
  CHECK(rwd.curve("lat0") != nullptr && rwd.curve("lat0")->size() == 5u);
  CHECK(rwd.stock_pi == 480 && rwd.performance_index == 480);
  CHECK(rwd.front_spring_rate_n_per_m > 30000.0);
  CHECK(rwd.front_arb_stiffness > 10000.0);

  // Media-name overload returns identical results.
  shift::catalog::CatalogCarPhysicsRows rwd_by_media;
  CHECK(cat.query_car_physics_rows("light_rwd_coupe", {}, rwd_by_media, &err));
  CHECK(rwd_by_media.car_id == rwd.car_id);
  CHECK(std::fabs(rwd_by_media.curb_mass_kg - rwd.curb_mass_kg) < 1e-6);
  CHECK(std::fabs(rwd_by_media.peak_power_kw - rwd.peak_power_kw) < 1e-6);

  // 2. Heavy twin-turbo AWD supercar
  shift::catalog::CatalogCarPhysicsRows awd;
  CHECK(cat.query_car_physics_rows(202, {}, awd, &err));
  CHECK(awd.loaded_from_db);
  CHECK(awd.car_id == 202);
  CHECK(awd.drivetrain_layout == 2);  // AWD
  CHECK(awd.aspiration_code == 'T');
  CHECK(awd.boost_max_psi > 14.0);
  CHECK(awd.tire_brand_name == "Veloce Corsa");
  CHECK(std::fabs(awd.curb_mass_kg - 1640.0) < 0.5);
  CHECK(awd.curb_mass_kg > rwd.curb_mass_kg + 400.0);
  CHECK(awd.peak_power_kw > rwd.peak_power_kw * 2.5);
  CHECK(awd.peak_torque_nm > rwd.peak_torque_nm * 2.5);
  CHECK(awd.redline_rpm > rwd.redline_rpm + 500.0);
  CHECK(awd.num_gears == 7);
  CHECK(awd.forward_gear_ratios().size() == 7u);
  CHECK(std::fabs(awd.awd_rear_torque_split - 0.70) < 1e-4);
  CHECK(awd.front_downforce_n > rwd.front_downforce_n * 4.0);
  CHECK(awd.rear_downforce_n > rwd.rear_downforce_n * 4.0);
  CHECK(awd.tire_grip_scale > rwd.tire_grip_scale + 0.10);
  CHECK(awd.performance_index == 845);
  CHECK(awd.performance_index > rwd.performance_index + 300);

  // Unknown car ID / media name fails cleanly.
  shift::catalog::CatalogCarPhysicsRows missing;
  CHECK(!cat.query_car_physics_rows(99999, {}, missing, &err));
  CHECK(!cat.query_car_physics_rows("NO_SUCH_CAR", {}, missing, &err));
}

void test_upgrade_catalog_enumeration() {
  using shift::catalog::UpgradeCategory;

  shift::catalog::ForzaSqliteCatalog cat;
  std::string err;
  CHECK(cat.open_bytes(make_rich_physics_gamedb(), "", &err));

  shift::catalog::CatalogCarUpgrades upg;
  CHECK(cat.query_car_upgrades(101, upg, &err));
  CHECK(upg.car_id == 101);
  CHECK(upg.media_name == "LIGHT_RWD_COUPE");
  CHECK(upg.stock_pi == 480);

  // Every standard category and swap category must be enumerated cleanly.
  const UpgradeCategory required_cats[] = {
      UpgradeCategory::kEngine,         UpgradeCategory::kExhaust,        UpgradeCategory::kIntake,
      UpgradeCategory::kAspiration,     UpgradeCategory::kTurbo,          UpgradeCategory::kBrakes,
      UpgradeCategory::kSuspension,     UpgradeCategory::kAntiRollBars,   UpgradeCategory::kWeightReduction,
      UpgradeCategory::kTires,          UpgradeCategory::kTransmission,   UpgradeCategory::kDifferential,
      UpgradeCategory::kClutch,         UpgradeCategory::kAero,           UpgradeCategory::kEngineSwap,
      UpgradeCategory::kDrivetrainSwap, UpgradeCategory::kAspirationSwap,
  };
  for (UpgradeCategory c : required_cats) {
    const auto opts = upg.options_for(c);
    CHECK(opts.size() >= 2u);
  }

  // Verify DB-backed exhaust options carry exact TorqueScale / MassDiff / positive PI delta.
  const auto exhausts = upg.options_for(UpgradeCategory::kExhaust);
  CHECK(exhausts.size() == 4u);
  CHECK(exhausts[0].is_stock && exhausts[0].from_db && exhausts[0].pi_delta == 0);
  CHECK(exhausts[3].level == 3 && exhausts[3].from_db);
  CHECK(exhausts[3].mass_delta_kg < -10.0);
  CHECK(exhausts[3].torque_scale > 1.08);
  CHECK(exhausts[3].pi_delta > exhausts[1].pi_delta);

  // Verify DB-backed weight reduction options report negative mass_delta_kg.
  const auto weights = upg.options_for(UpgradeCategory::kWeightReduction);
  CHECK(weights.size() == 4u);
  CHECK(weights[3].mass_delta_kg < -150.0);
  CHECK(weights[3].pi_delta > 0);

  // Verify DB-backed Engine Swap (6.2L V8 Swap), Drivetrain Swap (AWD), and Aspiration Swaps (Twin Turbo, CSC).
  const auto eng_swaps = upg.options_for(UpgradeCategory::kEngineSwap);
  CHECK(eng_swaps.size() == 2u);
  CHECK(eng_swaps[1].from_db && eng_swaps[1].swap_engine_id.has_value() && *eng_swaps[1].swap_engine_id == 1099);
  CHECK(eng_swaps[1].power_scale > 1.8);
  CHECK(eng_swaps[1].pi_delta > 50);

  const auto dt_swaps = upg.options_for(UpgradeCategory::kDrivetrainSwap);
  CHECK(dt_swaps.size() == 2u);
  CHECK(dt_swaps[0].drivetrain_override.has_value() && *dt_swaps[0].drivetrain_override == 1);  // Stock RWD
  CHECK(dt_swaps[1].drivetrain_override.has_value() && *dt_swaps[1].drivetrain_override == 2);  // AWD Conversion
  CHECK(dt_swaps[1].from_db && dt_swaps[1].price_cr == 12500);

  const auto asp_swaps = upg.options_for(UpgradeCategory::kAspirationSwap);
  bool has_tt = false;
  bool has_csc = false;
  for (const auto& o : asp_swaps) {
    if (o.aspiration_override &&
        *o.aspiration_override == static_cast<int32_t>(shift::catalog::AspirationSwapKind::kTwinTurbo)) {
      has_tt = true;
      CHECK(o.from_db && o.power_scale > 1.30 && o.pi_delta > 30);
    }
    if (o.aspiration_override &&
        *o.aspiration_override == static_cast<int32_t>(shift::catalog::AspirationSwapKind::kSuperchargerCSC)) {
      has_csc = true;
      CHECK(o.from_db && o.power_scale > 1.25);
    }
  }
  CHECK(has_tt && has_csc);

  // Media-name overload works identically.
  shift::catalog::CatalogCarUpgrades upg_media;
  CHECK(cat.query_car_upgrades("LIGHT_RWD_COUPE", upg_media, &err));
  CHECK(upg_media.options.size() == upg.options.size());
}

void test_fitted_upgrades_swaps_and_monotonic_pi() {
  using shift::catalog::AspirationSwapKind;
  using shift::catalog::CatalogCarPhysicsRows;
  using shift::catalog::CatalogFittedParts;
  using shift::catalog::DrivetrainSwapKind;
  using shift::catalog::UpgradeCategory;

  shift::catalog::ForzaSqliteCatalog cat;
  std::string err;
  CHECK(cat.open_bytes(make_rich_physics_gamedb(), "", &err));

  // Progressive build stages on Car 101 (lightweight NA RWD coupe -> Race AWD Twin-Turbo monster).
  CatalogCarPhysicsRows s0_stock;
  CHECK(cat.query_car_physics_rows(101, {}, s0_stock, &err));

  // Stage 1: Race Weight Reduction + Race Exhaust + Race Intake
  CatalogFittedParts f1;
  f1.set_level(UpgradeCategory::kWeightReduction, 3);
  f1.set_level(UpgradeCategory::kExhaust, 3);
  f1.set_level(UpgradeCategory::kIntake, 3);
  CatalogCarPhysicsRows s1;
  CHECK(cat.query_car_physics_rows(101, f1, s1, &err));
  CHECK(s1.curb_mass_kg < s0_stock.curb_mass_kg - 180.0);
  CHECK(s1.peak_power_kw > s0_stock.peak_power_kw * 1.15);
  CHECK(s1.peak_torque_nm > s0_stock.peak_torque_nm * 1.15);
  CHECK(s1.performance_index > s0_stock.performance_index);

  // Stage 2: + Race Tires + Race Brakes + Race Suspension + Race ARBs + Race Aero
  CatalogFittedParts f2 = f1;
  f2.set_level(UpgradeCategory::kTires, 3);
  f2.set_level(UpgradeCategory::kBrakes, 3);
  f2.set_level(UpgradeCategory::kSuspension, 3);
  f2.set_level(UpgradeCategory::kAntiRollBars, 3);
  f2.set_level(UpgradeCategory::kAero, 3);
  CatalogCarPhysicsRows s2;
  CHECK(cat.query_car_physics_rows(101, f2, s2, &err));
  CHECK(s2.tire_grip_scale > s1.tire_grip_scale * 1.15);
  CHECK(s2.brake_friction_scale > s1.brake_friction_scale * 1.15);
  CHECK(s2.front_downforce_n > s1.front_downforce_n + 400.0);
  CHECK(s2.rear_downforce_n > s1.rear_downforce_n + 800.0);
  CHECK(s2.front_spring_rate_n_per_m > s1.front_spring_rate_n_per_m * 1.4);
  CHECK(s2.front_arb_stiffness > s1.front_arb_stiffness * 1.5);
  CHECK(s2.cog_height_m < s1.cog_height_m);
  CHECK(s2.performance_index > s1.performance_index);

  // Stage 3: + AWD Drivetrain Swap + Race Transmission + Race Differential + Race Clutch
  CatalogFittedParts f3 = f2;
  f3.drivetrain_swap_id = static_cast<int64_t>(DrivetrainSwapKind::kAWD);
  f3.set_level(UpgradeCategory::kTransmission, 3);
  f3.set_level(UpgradeCategory::kDifferential, 3);
  f3.set_level(UpgradeCategory::kClutch, 3);
  CatalogCarPhysicsRows s3;
  CHECK(cat.query_car_physics_rows(101, f3, s3, &err));
  CHECK(s3.drivetrain_layout == 2);  // Switched RWD -> AWD!
  CHECK(static_cast<int>(std::llround(s3.get_value("Data_Drivetrain.DrivetypeID", 0.0))) == 3);
  CHECK(s3.awd_rear_torque_split > 0.50 && s3.awd_rear_torque_split < 0.85);
  CHECK(s3.diff_front_accel_lock > 500.0);
  CHECK(s3.diff_center_lock > 1000.0);
  CHECK(s3.gear_shift_time_s < s0_stock.gear_shift_time_s * 0.5);
  CHECK(s3.clutch_max_torque_nm > s0_stock.clutch_max_torque_nm * 2.0);
  // Even after +42 kg AWD hardware, Race Weight Reduction keeps total mass well below stock!
  CHECK(s3.curb_mass_kg < s0_stock.curb_mass_kg - 100.0);
  CHECK(s3.performance_index > s2.performance_index);

  // Stage 4: + Twin Turbo Aspiration Swap + Race Turbo + Race Engine Cams/Internals
  CatalogFittedParts f4 = f3;
  f4.aspiration_swap_id = static_cast<int64_t>(AspirationSwapKind::kTwinTurbo);
  f4.set_level(UpgradeCategory::kTurbo, 3);
  f4.set_level(UpgradeCategory::kEngine, 3);
  CatalogCarPhysicsRows s4;
  CHECK(cat.query_car_physics_rows(101, f4, s4, &err));
  CHECK(s4.aspiration_code == 'T');
  CHECK(s4.aspiration_type_id == static_cast<int32_t>(AspirationSwapKind::kTwinTurbo));
  CHECK(s4.boost_max_psi > 20.0);
  CHECK(s4.boost_scale_max > 1.35);
  CHECK(s4.redline_rpm > s0_stock.redline_rpm + 900.0);
  CHECK(s4.peak_power_kw > s3.peak_power_kw * 1.45);
  CHECK(s4.peak_torque_nm > s3.peak_torque_nm * 1.35);
  CHECK(s4.curb_mass_kg < s0_stock.curb_mass_kg - 80.0);
  CHECK(s4.drivetrain_layout == 2);
  CHECK(s4.front_downforce_n > s0_stock.front_downforce_n + 400.0);
  CHECK(s4.rear_downforce_n > s0_stock.rear_downforce_n + 800.0);
  CHECK(s4.tire_grip_scale > s0_stock.tire_grip_scale * 1.15);
  CHECK(s4.performance_index > s3.performance_index);

  // Strictly monotonic PI rise across every build stage!
  CHECK(s0_stock.performance_index < s1.performance_index);
  CHECK(s1.performance_index < s2.performance_index);
  CHECK(s2.performance_index < s3.performance_index);
  CHECK(s3.performance_index < s4.performance_index);

  // Verify raw cars::CarPhysics-compatible keys are populated for drive::apply_physics.
  CHECK(s4.has_value("List_UpgradeCarBodyWeight.Mass"));
  CHECK(std::fabs(s4.get_value("List_UpgradeCarBodyWeight.Mass") - s4.curb_mass_kg) < 1e-6);
  CHECK(s4.has_value("List_UpgradeEngineTurboTwin.MaxScale"));
  CHECK(s4.has_value("List_TorqueCurve.TorqueScale"));
  CHECK(s4.has_value("FrontBumperAero.Downforce1"));
  CHECK(s4.has_value("RearWingAero.Downforce1"));

  // Stage 5: Engine Swap (6.2L V8) directly via DB swap ID
  CatalogFittedParts f_v8;
  f_v8.engine_swap_id = 3002;
  CatalogCarPhysicsRows s_v8;
  CHECK(cat.query_car_physics_rows(101, f_v8, s_v8, &err));
  CHECK(s_v8.active_engine_id == 1099);
  CHECK(s_v8.curb_mass_kg > s0_stock.curb_mass_kg + 40.0);
  CHECK(s_v8.peak_torque_nm > s0_stock.peak_torque_nm * 2.2);
  CHECK(s_v8.peak_power_kw > s0_stock.peak_power_kw * 1.9);
  CHECK(s_v8.performance_index > s0_stock.performance_index + 80);
}

void test_schema_adaptive_fallback_and_aliases() {
  using shift::catalog::AspirationSwapKind;
  using shift::catalog::CatalogCarPhysicsRows;
  using shift::catalog::CatalogCarUpgrades;
  using shift::catalog::CatalogFittedParts;
  using shift::catalog::DrivetrainSwapKind;
  using shift::catalog::UpgradeCategory;

  shift::catalog::ForzaSqliteCatalog cat;
  std::string err;
  CHECK(cat.open_bytes(make_minimal_fallback_gamedb(), "", &err));
  CHECK(cat.schema_info().detected_profile == "fm3");

  // Stock FWD hatch with alias tables List_UpgradeWeightReduction & List_UpgradeTransmission.
  CatalogCarPhysicsRows stock;
  CHECK(cat.query_car_physics_rows(501, {}, stock, &err));
  CHECK(stock.loaded_from_db);
  CHECK(stock.drivetrain_layout == 0);  // FWD
  CHECK(std::fabs(stock.curb_mass_kg - 1080.0) < 0.5);
  CHECK(stock.num_gears == 5);
  CHECK(std::fabs(stock.final_drive - 4.40) < 1e-4);
  CHECK(stock.performance_index == 360);

  // Enumeration falls back cleanly for absent tables while reading alias tables from DB.
  CatalogCarUpgrades upg;
  CHECK(cat.query_car_upgrades(501, upg, &err));
  const auto wt_opts = upg.options_for(UpgradeCategory::kWeightReduction);
  CHECK(wt_opts.size() == 2u && wt_opts[1].from_db && std::fabs(wt_opts[1].mass_delta_kg - (-170.0)) < 0.5);
  const auto tr_opts = upg.options_for(UpgradeCategory::kTransmission);
  CHECK(tr_opts.size() == 2u && tr_opts[1].from_db);
  const auto exh_opts = upg.options_for(UpgradeCategory::kExhaust);
  CHECK(exh_opts.size() == 4u && !exh_opts[3].from_db);  // Synthesized fallback
  const auto dt_opts = upg.options_for(UpgradeCategory::kDrivetrainSwap);
  CHECK(dt_opts.size() >= 2u);
  const auto asp_opts = upg.options_for(UpgradeCategory::kAspirationSwap);
  CHECK(asp_opts.size() >= 3u);

  // Fit DB weight/trans + synthesized exhaust/tires/aero + AWD swap + Twin Turbo swap.
  CatalogFittedParts fit;
  fit.set_level(UpgradeCategory::kWeightReduction, 3);
  fit.set_level(UpgradeCategory::kTransmission, 3);
  fit.set_level(UpgradeCategory::kExhaust, 3);
  fit.set_level(UpgradeCategory::kTires, 3);
  fit.set_level(UpgradeCategory::kAero, 3);
  fit.drivetrain_swap_id = static_cast<int64_t>(DrivetrainSwapKind::kAWD);
  fit.aspiration_swap_id = static_cast<int64_t>(AspirationSwapKind::kTwinTurbo);

  CatalogCarPhysicsRows modded;
  CHECK(cat.query_car_physics_rows(501, fit, modded, &err));
  CHECK(modded.drivetrain_layout == 2);  // FWD -> AWD
  CHECK(modded.aspiration_code == 'T');
  CHECK(modded.num_gears == 6);  // Upgraded from 5-speed to 6-speed DB race trans
  CHECK(modded.curb_mass_kg < stock.curb_mass_kg - 80.0);
  CHECK(modded.peak_power_kw > stock.peak_power_kw * 1.30);
  CHECK(modded.peak_torque_nm > stock.peak_torque_nm * 1.30);
  CHECK(modded.tire_grip_scale > stock.tire_grip_scale * 1.15);
  CHECK(modded.front_downforce_n + modded.rear_downforce_n > 1500.0);
  CHECK(modded.curve("torque") != nullptr && modded.curve("torque")->size() >= 10u);
  CHECK(modded.performance_index > stock.performance_index + 150);
}

void test_visual_geometry() {
  using shift::catalog::CatalogCarVisualGeometry;
  shift::catalog::ForzaSqliteCatalog cat;
  std::string error;
  const auto bytes = build_sqlite_bytes(R"SQL(
    CREATE TABLE Data_Car(Id INTEGER, MediaName TEXT, BodyID INTEGER, StockWheelID INTEGER,
      FrontTireWidthMM REAL, RearTireWidthMM REAL, FrontTireAspect REAL, RearTireAspect REAL,
      FrontWheelDiameterIN REAL, RearWheelDiameterIN REAL, FrontStockRideHeight REAL,
      RearStockRideHeight REAL, CaliperRGBFront INTEGER, CaliperRGBRear INTEGER,
      CaliperAngleFront REAL, CaliperAngleRear REAL);
    INSERT INTO Data_Car VALUES(1,'test',42,7,225,275,40,35,18,19,0.12,NULL,0,16711680,0,0.5);
    CREATE TABLE List_Wheels(Id INTEGER, MediaName TEXT, BrakeDrawOffset REAL);
    INSERT INTO List_Wheels VALUES(7,'Stock_Rim',-0.02);
    CREATE TABLE Data_CarBody(Id INTEGER, ModelFrontTrackOuter REAL, ModelRearTrackOuter REAL,
      ModelWheelbase REAL, BottomCenterWheelbasePosY REAL,
      ModelFrontStockRideHeight REAL, ModelRearStockRideHeight REAL);
    INSERT INTO Data_CarBody VALUES(42,1.8,1.9,2.7,-0.1,0.2,0.15);
    CREATE TABLE CarTrackOffsets(Id INTEGER, FrontOffset REAL, RearOffset REAL);
    INSERT INTO CarTrackOffsets VALUES(1,0,-0.01);
    CREATE TABLE CarPartPositions(Ordinal INTEGER, PartId INTEGER, PartPosX REAL, PartPosY REAL, PartPosZ REAL);
    INSERT INTO CarPartPositions VALUES(1,5,-0.8,0.3,1.3),(1,6,0.8,0.3,1.3),
      (1,7,0.8,0.3,-1.4),(1,8,-0.8,0.3,-1.4),(1,9,-0.4,0.5,0);
  )SQL");
  CHECK(cat.open_bytes(bytes, "fh2", &error));
  CatalogCarVisualGeometry vg;
  CHECK(cat.query_car_visual_geometry(1, vg));
  CHECK(vg.wheel_media == "stock_rim");
  CHECK(vg.tyre_width_mm[0] == 225 && vg.tyre_width_mm[1] == 275);
  CHECK(vg.tyre_aspect[0] == 40 && vg.rim_inches[1] == 19);
  CHECK(vg.ride_height[0] && std::fabs(*vg.ride_height[0] - 0.12f) < 1e-6f);
  CHECK(vg.ride_height[1] && std::fabs(*vg.ride_height[1] - 0.15f) < 1e-6f);
  CHECK(vg.caliper_rgb[0] == 0 && vg.caliper_rgb[1] == 16711680u);
  CHECK(vg.caliper_angle[0] == 0 && vg.caliper_angle[1] == 0.5f);
  CHECK(vg.track_outer[0] && std::fabs(*vg.track_outer[0] - 1.8f) < 1e-6f);
  CHECK(vg.track_offset[0] == 0 && vg.track_offset[1] && *vg.track_offset[1] < 0);
  CHECK(vg.wheelbase == 2.7f && vg.bottom_center_wheelbase_pos_y == -0.1f);
  CHECK(vg.brake_draw_offset == -0.02f);
  CHECK(vg.has_part_position[5] && vg.has_part_position[7] && vg.has_part_position[9]);
  CHECK(vg.part_positions[5][2] == 1.3f && vg.part_positions[7][2] == -1.4f);
  CHECK(!cat.query_car_visual_geometry(99, vg));
  CHECK(vg.wheel_media.empty() && !vg.wheelbase);
}
void test_visual_geometry_sparse_schema() {
  shift::catalog::ForzaSqliteCatalog cat;
  shift::catalog::CatalogCarVisualGeometry vg;
  CHECK(!cat.query_car_visual_geometry(1, vg));
  const auto bytes = build_sqlite_bytes(R"SQL(
    CREATE TABLE Data_Car(Id INTEGER, MediaName TEXT); INSERT INTO Data_Car VALUES(1,'sparse');
    CREATE TABLE List_UpgradeCarBody(Ordinal INTEGER, CarBodyID INTEGER, Level INTEGER, IsStock INTEGER);
    INSERT INTO List_UpgradeCarBody VALUES(1,12,0,0),(1,13,2,1);
    CREATE TABLE Data_CarBody(Id INTEGER, ModelWheelbase REAL); INSERT INTO Data_CarBody VALUES(12,8),(13,2.5);
  )SQL");
  CHECK(cat.open_bytes(bytes));
  CHECK(cat.query_car_visual_geometry(1, vg));
  CHECK(vg.wheelbase == 2.5f);
  CHECK(!vg.rim_inches[0] && !vg.track_offset[0] && !vg.has_part_position[5]);
  CHECK(cat.apply_sql_patch("ALTER TABLE List_UpgradeCarBody DROP COLUMN IsStock;", "test"));
  CHECK(cat.query_car_visual_geometry(1, vg));
  CHECK(vg.wheelbase == 8.0f);
  CHECK(
      cat.apply_sql_patch("DROP TABLE List_UpgradeCarBody; ALTER TABLE Data_CarBody RENAME COLUMN Id TO Ordinal;"
                          "UPDATE Data_CarBody SET Ordinal=1 WHERE Ordinal=12;",
                          "test"));
  CHECK(cat.query_car_visual_geometry(1, vg));
  CHECK(vg.wheelbase == 8.0f);
}
}  // namespace

int main() {
  test_visual_geometry();
  test_visual_geometry_sparse_schema();
  test_stock_physics_row_extraction();
  test_seven_forward_gears_with_negative_reverse();
  test_upgrade_catalog_enumeration();
  test_fitted_upgrades_swaps_and_monotonic_pi();
  test_schema_adaptive_fallback_and_aliases();

  if (g_failures != 0) {
    std::fprintf(stderr, "catalog_physics_upgrades_test: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("catalog_physics_upgrades_test: all checks passed\n");
  return 0;
}
