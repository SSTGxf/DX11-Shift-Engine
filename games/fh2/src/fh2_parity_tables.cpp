// Runtime SQLite table, `.str`, `.fev`, and XML parity index for FH2.
#include "games/fh2/fh2_parity_tables.h"

#include <sqlite3.h>

#include <array>
#include <cstdio>
#include <cstring>

#include "shift/core/string_utils.h"

namespace shift::games::fh2 {
namespace {

struct StmtGuard {
  sqlite3_stmt* st = nullptr;
  ~StmtGuard() {
    if (st) sqlite3_finalize(st);
  }
};

int64_t count_rows(sqlite3* db, const char* sql) {
  if (!db) return -1;
  StmtGuard g;
  if (sqlite3_prepare_v2(db, sql, -1, &g.st, nullptr) != SQLITE_OK) return -1;
  return (sqlite3_step(g.st) == SQLITE_ROW) ? sqlite3_column_int64(g.st, 0) : 0;
}

int64_t probe_query_rows(sqlite3* db, const char* sql) {
  if (!db) return -1;
  StmtGuard g;
  if (sqlite3_prepare_v2(db, sql, -1, &g.st, nullptr) != SQLITE_OK) return -1;
  int64_t n = 0;
  while (sqlite3_step(g.st) == SQLITE_ROW) ++n;
  return n;
}

std::string col_str(sqlite3_stmt* st, int idx) {
  const unsigned char* p = sqlite3_column_text(st, idx);
  return p ? reinterpret_cast<const char*>(p) : std::string{};
}

}  // namespace

std::string Fh2ParityTables::resolve_localized_vo_fev(std::string_view family_prefix, std::string_view locale_code) {
  const std::string loc = locale_code.empty() ? std::string("EN") : shift::core::upper_ascii(locale_code);
  return std::string("media/audio/") + std::string(family_prefix) + loc + ".fev";
}

const std::vector<std::string>& Fh2ParityTables::single_player_string_tables() {
  static const std::vector<std::string> kTables = {
      "aiplayers",
      "an_garage",
      "an_skilltree",
      "carchallengeprogress",
      "careereventbonuses",
      "careereventtypes",
      "careerwristbandlevels",
      "contentoffers",
      "environmenttimeofday",
      "eventhubs",
      "gameoptioncategories",
      "gameoptionpresets",
      "gameoptions",
      "gameoptionvalues",
      "gameplaytypelist",
      "gamestrings",
      "giftcartitles",
      "list_aspiration",
      "list_bucketlistchallenges",
      "list_cartype",
      "list_country",
      "list_cylinders",
      "list_drivetype",
      "list_engineconfig",
      "list_engineplacement",
      "list_familybody",
      "list_familymodel",
      "list_familyspecial",
      "list_partmanufacturer",
      "list_region",
      "list_specialcolors",
      "livery_categories",
      "livery_decals",
      "livery_vinylnames",
      "profileimport",
      "racefeats",
      "satnavcommands",
      "teamcolors",
      "timeofdaydescriptions",
      "titleupdate",
      "titleupdate2",
      "tuningsaveload",
      "uihyperlinks",
      "upgradeareas",
      "upgradecar",
      "upgrades_flow",
      "upgradetypes",
      "upgradewizard",
  };
  return kTables;
}

const std::vector<std::string>& Fh2ParityTables::single_player_ambient_fev_banks() {
  static const std::vector<std::string> kBanks = {
      "AMB_Airfield.fev",     "AMB_Amalfi.fev",      "AMB_Amalifi_Coast.fev", "AMB_Castiglione.fev", "AMB_Docks.fev",
      "AMB_Festival.fev",     "AMB_Golf_Course.fev", "AMB_Manarola.fev",      "AMB_Nice.fev",        "AMB_Park.fev",
      "AMB_Ruined_Abbey.fev", "AMB_SanGimino.fev",   "AMB_Warehouses.fev",    "Horns.fev",           "VO_EN.fev",
      "TU1_VO_EN.fev",        "SatNav_EN.fev",
  };
  return kBanks;
}

const Fh2TransmissionUpgradeRow* Fh2ParityTables::find_transmission_upgrade(int64_t upgrade_id) const {
  const auto it = trans_upgrades_.find(upgrade_id);
  return it != trans_upgrades_.end() ? &it->second : nullptr;
}

void Fh2ParityTables::query_key_tables(sqlite3* db) {
  if (!db) return;
  {
    StmtGuard g;
    const char* sql =
        "SELECT Id, Year, MakeID, DisplayName, ModelShort, MediaName, ClassID, CarTypeID, CarClassModifier, "
        "FamilyModelID, FamilyBodyID, EnginePlacementID, MaterialTypeID, PowertrainID, CurbWeight, WeightDistribution, "
        "NumGears, TireBrandID, BaseRarity, FrontTireWidthMM, FrontTireAspect, FrontWheelDiameterIN, RearTireWidthMM, "
        "RearTireAspect, RearWheelDiameterIN, \"Time:0-60-sec\", \"Time:0-100-sec\", \"QuarterMileTime-sec\", "
        "\"QuarterMileSpeed-mph\", \"TopSpeed-mph\", BaseCost, PerformanceIndex, SteerMaxAngle, SteerMaxAngVelTurning, "
        "SteerMaxAngVelStraighten, SteerAngVelCountersteer, SteerAngVelDynFindPeak, SteerAccelTimeToMaxRate, "
        "SteerSpeedSensitiveMaxGees, SteerSpeedSensitiveMinMaxAngle, SteerSpeedSensitiveSlowSpeed, "
        "SteerSpeedSensitiveFastSpeed, SteerSpeedSensitiveFastRateScale, AssistsTCSSlipDefTakeoff, "
        "AssistsTCSSlipDefMoving, AutoSteerOverrideID, FixListingRearFricScale, FixListingNormSlip0, "
        "FixListingNormSlip1, FixListingSteerAngle0, FixListingSteerAngle1, BodyAeroLongitudinalDrag, "
        "BodyAeroVerticalDrag, BodyAeroLateralDragFront, BodyAeroLateralDragRear, BodyAeroForwardDownforceFront, "
        "BodyAeroForwardDownforceRear, BodyAeroAngleZeroDownforce, BodyAeroWIForceScale, TireAeroHackShouldApply, "
        "TireAeroHackMinSpringLoad, TireAeroHackMaxSpringLoad, AIPlayerID, SimPeakPower, SimPeakAngVel, SimPeakTorque, "
        "SimPeakTorqueAngVel, SimRedlineAngVel, SimTimeTo60MPH, SimTimeTo100MPH, SimTimeQuarterMile, SimTopSpeed, "
        "SimBrakeDistance100MPH, SimLatGees60MPH, SimLatGees120MPH, SimSpeedQuarterMile, SimBrakeDistance60MPH, "
        "HandlingRating, SpeedRating, AccelerationRating, BrakingRating, GameTorqueScale, GameDragScale, "
        "CaliperAngleFront, CaliperAngleRear, Thumbnail, ContentId, IsPurchased, IsUnicorn, SteerMaxAngleFiltered, "
        "HasLivery, WingMask, CaliperRGBFront, CaliperRGBRear, StockWheelID, IsArcade, IsInstalled, LaunchRating, "
        "GaugeID, FamilySpecialID, EngineConfigID, DriveTypeID, RegionID, CountryID, MakeName, MakeIcon, CylinderID, "
        "AspirationTypeId, Displacement, ModelId, IsCarExperienceUnlocked, HasCarExperience, FrontStockRideHeight, "
        "RearStockRideHeight, IsDrivable, IsSelectable, HasRaceLivery, Specials, IsRentable, OffRoadEnginePowerScale, "
        "OffRoadFrontWheelGripScale, OffRoadRearWheelGripScale, OffRoadTCSFullEffectMultiplier, IsCameraCollidable, "
        "UseBoxCameraCollision, SpeedLimiterID FROM Data_Car";
    if (sqlite3_prepare_v2(db, sql, -1, &g.st, nullptr) == SQLITE_OK) {
      while (sqlite3_step(g.st) == SQLITE_ROW) {
        Fh2KeyCarRecord rec{};
        rec.id = sqlite3_column_int64(g.st, 0);
        rec.year = sqlite3_column_int(g.st, 1);
        rec.make_id = sqlite3_column_int64(g.st, 2);
        rec.display_name = col_str(g.st, 3);
        rec.media_name = col_str(g.st, 5);
        rec.class_id = sqlite3_column_int(g.st, 6);
        rec.curb_weight = sqlite3_column_double(g.st, 14);
        rec.performance_index = sqlite3_column_double(g.st, 31);
        rec.sim_peak_power = sqlite3_column_double(g.st, 63);
        rec.sim_peak_torque = sqlite3_column_double(g.st, 65);
        rec.sim_redline_ang_vel = sqlite3_column_double(g.st, 67);
        rec.game_torque_scale = sqlite3_column_double(g.st, 81);
        rec.game_drag_scale = sqlite3_column_double(g.st, 82);
        rec.offroad_power_scale = sqlite3_column_double(g.st, 119);
        rec.offroad_front_grip_scale = sqlite3_column_double(g.st, 120);
        rec.offroad_rear_grip_scale = sqlite3_column_double(g.st, 121);
        cars_.push_back(std::move(rec));
      }
      table_row_counts_["Data_Car"] = static_cast<int64_t>(cars_.size());
    }
  }
  {
    StmtGuard g;
    const char* sql =
        "SELECT Id, DrivetrainID, Level, IsStock, ManufacturerID, MassDiff, Price, MomentInertia, GearShiftTime, "
        "FinalDriveRatio, NumGears, GearRatio0, GearRatio1, GearRatio2, GearRatio3, GearRatio4, GearRatio5, "
        "GearRatio6, GearRatio7, GearRatio8, CVTShiftTime FROM List_UpgradeDrivetrainTransmission";
    if (sqlite3_prepare_v2(db, sql, -1, &g.st, nullptr) == SQLITE_OK) {
      while (sqlite3_step(g.st) == SQLITE_ROW) {
        Fh2TransmissionUpgradeRow r{};
        r.id = sqlite3_column_int64(g.st, 0);
        r.drivetrain_id = sqlite3_column_int64(g.st, 1);
        r.level = sqlite3_column_int(g.st, 2);
        r.gear_shift_time = sqlite3_column_double(g.st, 8);
        r.final_drive_ratio = sqlite3_column_double(g.st, 9);
        r.num_gears = sqlite3_column_int(g.st, 10);
        for (int k = 0; k < 9; ++k) r.ratios[k] = sqlite3_column_double(g.st, 11 + k);
        trans_upgrades_[r.id] = r;
      }
      table_row_counts_["List_UpgradeDrivetrainTransmission"] = static_cast<int64_t>(trans_upgrades_.size());
    }
  }
  query_key_core_tables(db);
}

void Fh2ParityTables::query_key_core_tables(sqlite3* db) {
  static constexpr std::pair<const char*, const char*> kKeyQueries[] = {
      {"Data_CarBody",
       "SELECT Id, ModelWheelbase, ModelFrontTrackOuter, ModelRearTrackOuter, ModelFrontStockRideHeight, "
       "ModelRearStockRideHeight, BottomCenterWheelbasePosx, BottomCenterWheelbasePosy, BottomCenterWheelbasePosZ, "
       "PristineBoundingBoxMinX, PristineBoundingBoxMinY, PristineBoundingBoxMinZ, PristineBoundingBoxMaxX, "
       "PristineBoundingBoxMaxY, PristineBoundingBoxMaxZ FROM Data_CarBody"},
      {"Data_Engine",
       "SELECT EngineID, \"EngineMass-kg\", MediaName, ConfigID, CylinderID, Compression, VariableTimingID, "
       "AspirationID_Stock, \"StockBoost-bar\", MomentInertia, GasTankSize, TorqueSteerLeftSpeedScale, "
       "TorqueSteerRightSpeedScale, EngineGraphingMaxTorque, EngineGraphingMaxPower, EngineName, EngineRotation, "
       "Carbureted, Diesel, Rotary FROM Data_Engine"},
      {"Data_Car_Buckets", "SELECT CarId, CarBucket, BucketHero FROM Data_Car_Buckets"},
      {"CarBuckets", "SELECT Id, Name, ParentBucketId, SortPriority, ImagePath FROM CarBuckets"},
      {"List_CarMake",
       "SELECT ID, DisplayName, ManufacturerCode, CountryID, IconPath, IconPathLight, IconPathBase, Profile "
       "FROM List_CarMake"},
      {"CarClasses",
       "SELECT Id, DisplayName, Description, CarImagePath, ClassColor, SecondaryColor, MaxPerformanceIndex, "
       "MaxDisplayPerformanceIndex, BadgeTexturePathPrefix, CareerMinEligiblePI FROM CarClasses"},
      {"List_Country", "SELECT CountryID, Country, RegionID, IconPath FROM List_Country"},
      {"List_Wheels",
       "SELECT ID, MediaName, DisplayName, PartManufacturerID, Mass, Price, IsStock, Type, Lip, CenterCap, Logo, "
       "ActualColor, WheelColor, RGB, BrakeDrawOffset, IconPath FROM List_Wheels"},
      {"List_ColorClass", "SELECT ColorClassId, ColorClass, UIColor FROM List_ColorClass"},
      {"List_ColorFinish", "SELECT ColorFinishID, ColorFinish FROM List_ColorFinish"},
      {"Combo_Colors",
       "SELECT ID, Ordinal, Sequence, Metallic, RGB, BaseTexture, DamageTexture, ColorClassId FROM Combo_Colors"},
      {"Events",
       "SELECT Id, Name, Level, CareerTypeId, Description, NumberOfRaces, PittingProfileID, CrowdSize, "
       "CrowdExcitement, NumberOfDrivers, CashPrize, IsDLC, EventOrder, GroupMask, TargetClass, AISkillEasy, "
       "AISkillMed, AISkillHard, AISkillPro, AITemperamentEasy, AITemperamentMed, AITemperamentHard, "
       "AITemperamentPro, AIRubberbandEasy, AIRubberbandMed, AIRubberbandHard, AIRubberbandPro, BonusId, "
       "CanDupPlayerCar, CareerEventStyle, HorizonEventID, PlayerCarId, PlayerCarTargetClass, UnlockPointsReq, "
       "CreditsMultiplier, TimeOfDayStart, TimeOfDayEnd, TimeOfDayDescriptionID, EventLogo, EventTicket, HubId, "
       "PopularityPointsReq, PlayerGridPosition, NemesisGridPosition, Duration, Sponsor, ShortName, "
       "RestrictionDescription, AdditionalAudioCueProject, UpgradeAI, CampaignId, CareerStage, EventType FROM Events"},
      {"CampaignEvents", "SELECT EventId, CareerStage, RoadTripLocation, CampaignId, UnlockGroup FROM CampaignEvents"},
      {"EventParticipants",
       "SELECT ID, EventID, Priority, Ordinal, ColorSequence, BucketId, HorizonEventID, AIPlayerID, LiveryLevel, "
       "TuningLevel FROM EventParticipants"},
      {"EventRestrictions", "SELECT ID, EventID, BucketId, Value FROM EventRestrictions"},
      {"EventUIColors", "SELECT EventId, Color1, Color2, Color3, Color4, Color5, Color6, Color7 FROM EventUIColors"},
      {"EventHubs", "SELECT Id, Name, UnlockPointsReq, Texture FROM EventHubs"},
      {"EventBonuses", "SELECT Id, BonusTypeId, Amount FROM EventBonuses"},
      {"EventShowroomChallenges", "SELECT CarID, EventID FROM EventShowroomChallenges"},
      {"Tracks",
       "SELECT id, DisplayName, ShortDisplayName, MediaName, RibbonIndex, ReverseIndex, Length, "
       "DefaultStartGridPositionsId, FlyingStartPosId, Logo, LogoSmall, IsRealWorld, IsReverse, IsHomespace, Active, "
       "MiniRibbonPath, ContentId, IsPurchased, MPSortOrder, MPPitProfile, RibbonConfiguration, "
       "SurfaceTypeRibbonConfiguration, CarsPerUniverse, Renderable, DriftScoreScalar, StartLine, FinishLine, "
       "XMirror321, IsInstalled, EnvironmentId, WinningsScalar, QuickRaceLapCountKinect, QuickRaceLapCount, "
       "RichPresence, SatImageName, RouteId, MinRecommendedCarClass, MaxRecommendedCarClass, NumSplitPoints, "
       "DevName, DevOnly, VisibleInMP FROM Tracks"},
      {"Environments",
       "SELECT Id, Location, ImagePath, MediaName, DisplayName, ShortDisplayName, ThumbImageName, Description, "
       "CountryId, ShowOnMap, MapX, MapY FROM Environments"},
      {"AIPlayers",
       "SELECT Id, Name, FirstName, LastName, CountryId, UISkill, Fee, HiredSkill, HiredAggro, SkillModifier, "
       "AggroModifier, DriverTypeID, Bio, Rank, Nemesis, WristbandLevel, IsFreeRoam, RubberBandModifier, "
       "DriverModelStreet, DriverModelRace, ShortCutChance, FinaleEnum FROM AIPlayers"},
      {"BarnfindCars", "SELECT Ordinal FROM BarnfindCars"},
      {"Perks",
       "SELECT Id, SlotId, PerkType, Name, DisplayName, Cost, Modifier, UnitType, FractionDigits, Description, "
       "SmallIcon, LargeIcon FROM Perks"},
      {"RoadTrips", "SELECT Id, Name, \"Order\", Credits, XP FROM RoadTrips"},
      {"RoadTripLocations",
       "SELECT Id, Name, Description, LocationType, DepartCutscene, ArriveCutscene, ImagePath FROM RoadTripLocations"},
      {"RoadTripEventTypes", "SELECT Id, Name FROM RoadTripEventTypes"},
      {"DestinationEventSets",
       "SELECT Id, Name, DestinationId, RoadTripId, \"Order\", InvisibleInMP, TrophiesRequired "
       "FROM DestinationEventSets"},
      {"DestinationEvents",
       "SELECT Id, DestinationEventSetId, EventId, EventName, EventShortName, RoadTripEventType, SponsorshipDealID, "
       "PlayerCarId, IsBlockingEvent, ImagePath, Achievement FROM DestinationEvents"},
      {"MultiStageSeriesEvents", "SELECT Id, EventId FROM MultiStageSeriesEvents"},
      {"CareerWristbandLevels",
       "SELECT Id, XP, Name, Thumbnail, RivalScoreMultiplier, RivalScoreCap, NemesisBonus, Color "
       "FROM CareerWristbandLevels"},
      {"List_UpgradeSpringDamper",
       "SELECT Id, Ordinal, Level, ManufacturerID, MassDiff, DragScale, WindInstabilityScale, Price, IsStock, "
       "SuspensionDamageModDefID, TiresDamageModDefID, FrontSpringDamperPhysicsID, RearSpringDamperPhysicsID "
       "FROM List_UpgradeSpringDamper"},
      {"List_UpgradeTireCompound",
       "SELECT Id, Ordinal, Level, IsStock, TireCompoundID, ManufacturerID, Price, MassDiff, DragScale, "
       "WindInstabilityScale FROM List_UpgradeTireCompound"},
  };
  for (const auto& [name, sql] : kKeyQueries) {
    const int64_t n = probe_query_rows(db, sql);
    if (n >= 0) table_row_counts_[name] = n;
  }
}

void Fh2ParityTables::query_car_and_upgrade_tables(sqlite3* db) {
  if (!db) return;
  static constexpr std::pair<const char*, const char*> kCarUpgradeSql[] = {
      {"ArcadeCarList", "SELECT COUNT(*) FROM ArcadeCarList"},
      {"AutoSteerOverrides", "SELECT COUNT(*) FROM AutoSteerOverrides"},
      {"BackfireLevels", "SELECT COUNT(*) FROM BackfireLevels"},
      {"CarChallengeTitles", "SELECT COUNT(*) FROM CarChallengeTitles"},
      {"CarChallenges", "SELECT COUNT(*) FROM CarChallenges"},
      {"CarDetails", "SELECT COUNT(*) FROM CarDetails"},
      {"CarExceptions", "SELECT COUNT(*) FROM CarExceptions"},
      {"CarInvalidDefaultParts", "SELECT COUNT(*) FROM CarInvalidDefaultParts"},
      {"CarListFilters", "SELECT COUNT(*) FROM CarListFilters"},
      {"CarPIOverrides", "SELECT COUNT(*) FROM CarPIOverrides"},
      {"CarPartPositions", "SELECT COUNT(*) FROM CarPartPositions"},
      {"CarTrackOffsets", "SELECT COUNT(*) FROM CarTrackOffsets"},
      {"CarUpgradeExceptions", "SELECT COUNT(*) FROM CarUpgradeExceptions"},
      {"Combo_Colors_Exceptions", "SELECT COUNT(*) FROM Combo_Colors_Exceptions"},
      {"Combo_Engines", "SELECT COUNT(*) FROM Combo_Engines"},
      {"Combo_TireBrandCompound", "SELECT COUNT(*) FROM Combo_TireBrandCompound"},
      {"Data_Drivetrain", "SELECT COUNT(*) FROM Data_Drivetrain"},
      {"Data_Motor", "SELECT COUNT(*) FROM Data_Motor"},
      {"HasCarExperience", "SELECT COUNT(*) FROM HasCarExperience"},
      {"IECars", "SELECT COUNT(*) FROM IECars"},
      {"List_AeroPhysics", "SELECT COUNT(*) FROM List_AeroPhysics"},
      {"List_AntiSwayPhysics", "SELECT COUNT(*) FROM List_AntiSwayPhysics"},
      {"List_Aspiration", "SELECT COUNT(*) FROM List_Aspiration"},
      {"List_BrakeType", "SELECT COUNT(*) FROM List_BrakeType"},
      {"List_CarType", "SELECT COUNT(*) FROM List_CarType"},
      {"List_Cylinders", "SELECT COUNT(*) FROM List_Cylinders"},
      {"List_DamageModDef", "SELECT COUNT(*) FROM List_DamageModDef"},
      {"List_DriveType", "SELECT COUNT(*) FROM List_DriveType"},
      {"List_EngineConfig", "SELECT COUNT(*) FROM List_EngineConfig"},
      {"List_EnginePlacement", "SELECT COUNT(*) FROM List_EnginePlacement"},
      {"List_FamilyBody", "SELECT COUNT(*) FROM List_FamilyBody"},
      {"List_FamilyModel", "SELECT COUNT(*) FROM List_FamilyModel"},
      {"List_FamilySpecial", "SELECT COUNT(*) FROM List_FamilySpecial"},
      {"List_MaterialType", "SELECT COUNT(*) FROM List_MaterialType"},
      {"List_NAEngineUpgradeTorque", "SELECT COUNT(*) FROM List_NAEngineUpgradeTorque"},
      {"List_PartAttribute", "SELECT COUNT(*) FROM List_PartAttribute"},
      {"List_PartManufacturer", "SELECT COUNT(*) FROM List_PartManufacturer"},
      {"List_PartsStrings", "SELECT COUNT(*) FROM List_PartsStrings"},
      {"List_Region", "SELECT COUNT(*) FROM List_Region"},
      {"List_ShiftSystem", "SELECT COUNT(*) FROM List_ShiftSystem"},
      {"List_SpecialColors", "SELECT COUNT(*) FROM List_SpecialColors"},
      {"List_SpringDamperPhysics", "SELECT COUNT(*) FROM List_SpringDamperPhysics"},
      {"List_SuspensionPhysicsType", "SELECT COUNT(*) FROM List_SuspensionPhysicsType"},
      {"List_SuspensionType", "SELECT COUNT(*) FROM List_SuspensionType"},
      {"List_TireAffectCurve", "SELECT COUNT(*) FROM List_TireAffectCurve"},
      {"List_TireBrand", "SELECT COUNT(*) FROM List_TireBrand"},
      {"List_TireCompound", "SELECT COUNT(*) FROM List_TireCompound"},
      {"List_TireFrictionCurve", "SELECT COUNT(*) FROM List_TireFrictionCurve"},
      {"List_TireFrictionMultiCurve", "SELECT COUNT(*) FROM List_TireFrictionMultiCurve"},
      {"List_TorqueCurve", "SELECT COUNT(*) FROM List_TorqueCurve"},
      {"List_Unlocks", "SELECT COUNT(*) FROM List_Unlocks"},
      {"List_UpgradeAntiSwayFront", "SELECT COUNT(*) FROM List_UpgradeAntiSwayFront"},
      {"List_UpgradeAntiSwayRear", "SELECT COUNT(*) FROM List_UpgradeAntiSwayRear"},
      {"List_UpgradeBrakes", "SELECT COUNT(*) FROM List_UpgradeBrakes"},
      {"List_UpgradeCarBody", "SELECT COUNT(*) FROM List_UpgradeCarBody"},
      {"List_UpgradeCarBodyChassisStiffness", "SELECT COUNT(*) FROM List_UpgradeCarBodyChassisStiffness"},
      {"List_UpgradeCarBodyFrontBumper", "SELECT COUNT(*) FROM List_UpgradeCarBodyFrontBumper"},
      {"List_UpgradeCarBodyHood", "SELECT COUNT(*) FROM List_UpgradeCarBodyHood"},
      {"List_UpgradeCarBodyRearBumper", "SELECT COUNT(*) FROM List_UpgradeCarBodyRearBumper"},
      {"List_UpgradeCarBodySideSkirt", "SELECT COUNT(*) FROM List_UpgradeCarBodySideSkirt"},
      {"List_UpgradeCarBodyTireWidthFront", "SELECT COUNT(*) FROM List_UpgradeCarBodyTireWidthFront"},
      {"List_UpgradeCarBodyTireWidthRear", "SELECT COUNT(*) FROM List_UpgradeCarBodyTireWidthRear"},
      {"List_UpgradeCarBodyWeight", "SELECT COUNT(*) FROM List_UpgradeCarBodyWeight"},
      {"List_UpgradeDrivetrain", "SELECT COUNT(*) FROM List_UpgradeDrivetrain"},
      {"List_UpgradeDrivetrainClutch", "SELECT COUNT(*) FROM List_UpgradeDrivetrainClutch"},
      {"List_UpgradeDrivetrainDifferential", "SELECT COUNT(*) FROM List_UpgradeDrivetrainDifferential"},
      {"List_UpgradeDrivetrainDriveline", "SELECT COUNT(*) FROM List_UpgradeDrivetrainDriveline"},
      {"List_UpgradeEngine", "SELECT COUNT(*) FROM List_UpgradeEngine"},
      {"List_UpgradeEngineCSC", "SELECT COUNT(*) FROM List_UpgradeEngineCSC"},
      {"List_UpgradeEngineCamshaft", "SELECT COUNT(*) FROM List_UpgradeEngineCamshaft"},
      {"List_UpgradeEngineDSC", "SELECT COUNT(*) FROM List_UpgradeEngineDSC"},
      {"List_UpgradeEngineDisplacement", "SELECT COUNT(*) FROM List_UpgradeEngineDisplacement"},
      {"List_UpgradeEngineExhaust", "SELECT COUNT(*) FROM List_UpgradeEngineExhaust"},
      {"List_UpgradeEngineFlywheel", "SELECT COUNT(*) FROM List_UpgradeEngineFlywheel"},
      {"List_UpgradeEngineFuelSystem", "SELECT COUNT(*) FROM List_UpgradeEngineFuelSystem"},
      {"List_UpgradeEngineIgnition", "SELECT COUNT(*) FROM List_UpgradeEngineIgnition"},
      {"List_UpgradeEngineIntake", "SELECT COUNT(*) FROM List_UpgradeEngineIntake"},
      {"List_UpgradeEngineIntercooler", "SELECT COUNT(*) FROM List_UpgradeEngineIntercooler"},
      {"List_UpgradeEngineManifold", "SELECT COUNT(*) FROM List_UpgradeEngineManifold"},
      {"List_UpgradeEngineOilCooling", "SELECT COUNT(*) FROM List_UpgradeEngineOilCooling"},
      {"List_UpgradeEnginePistonsCompression", "SELECT COUNT(*) FROM List_UpgradeEnginePistonsCompression"},
      {"List_UpgradeEngineRestrictorPlate", "SELECT COUNT(*) FROM List_UpgradeEngineRestrictorPlate"},
      {"List_UpgradeEngineTurboQuad", "SELECT COUNT(*) FROM List_UpgradeEngineTurboQuad"},
      {"List_UpgradeEngineTurboSingle", "SELECT COUNT(*) FROM List_UpgradeEngineTurboSingle"},
      {"List_UpgradeEngineTurboTwin", "SELECT COUNT(*) FROM List_UpgradeEngineTurboTwin"},
      {"List_UpgradeEngineValves", "SELECT COUNT(*) FROM List_UpgradeEngineValves"},
      {"List_UpgradeMotor", "SELECT COUNT(*) FROM List_UpgradeMotor"},
      {"List_UpgradeMotorParts", "SELECT COUNT(*) FROM List_UpgradeMotorParts"},
  };
  for (const auto& [name, sql] : kCarUpgradeSql) {
    const int64_t n = count_rows(db, sql);
    if (n >= 0) table_row_counts_[name] = n;
  }
}

void Fh2ParityTables::query_world_event_tables(sqlite3* db) {
  if (!db) return;
  static constexpr std::pair<const char*, const char*> kWorldSql[] = {
      {"AIDiff", "SELECT COUNT(*) FROM AIDiff"},
      {"AILineChoices", "SELECT COUNT(*) FROM AILineChoices"},
      {"AIPlayerColors", "SELECT COUNT(*) FROM AIPlayerColors"},
      {"AIRubberbandModeChoices", "SELECT COUNT(*) FROM AIRubberbandModeChoices"},
      {"AIRubberbands", "SELECT COUNT(*) FROM AIRubberbands"},
      {"AISkillAdjustments", "SELECT COUNT(*) FROM AISkillAdjustments"},
      {"AISkills", "SELECT COUNT(*) FROM AISkills"},
      {"AITemperaments", "SELECT COUNT(*) FROM AITemperaments"},
      {"Achievements", "SELECT COUNT(*) FROM Achievements"},
      {"AffinityLevelDef", "SELECT COUNT(*) FROM AffinityLevelDef"},
      {"Anthem360RaceModeMapper", "SELECT COUNT(*) FROM Anthem360RaceModeMapper"},
      {"BristolLayouts", "SELECT COUNT(*) FROM BristolLayouts"},
      {"CameraOverrides", "SELECT COUNT(*) FROM CameraOverrides"},
      {"Campaigns", "SELECT COUNT(*) FROM Campaigns"},
      {"CareerEventTypes", "SELECT COUNT(*) FROM CareerEventTypes"},
      {"CareerStage", "SELECT COUNT(*) FROM CareerStage"},
      {"CareerTargetScores", "SELECT COUNT(*) FROM CareerTargetScores"},
      {"ContentOffers", "SELECT COUNT(*) FROM ContentOffers"},
      {"ContentOffersMapping", "SELECT COUNT(*) FROM ContentOffersMapping"},
      {"ContentRestrictions", "SELECT COUNT(*) FROM ContentRestrictions"},
      {"ControllerLayouts", "SELECT COUNT(*) FROM ControllerLayouts"},
      {"DamageDiffSettings", "SELECT COUNT(*) FROM DamageDiffSettings"},
      {"DestinationFMVCutscenes", "SELECT COUNT(*) FROM DestinationFMVCutscenes"},
      {"EnvironmentTimeOfDay", "SELECT COUNT(*) FROM EnvironmentTimeOfDay"},
      {"EventGroups", "SELECT COUNT(*) FROM EventGroups"},
      {"EventHubInitialEvents", "SELECT COUNT(*) FROM EventHubInitialEvents"},
      {"EventRandomBonuses", "SELECT COUNT(*) FROM EventRandomBonuses"},
      {"EventRecommendedCars", "SELECT COUNT(*) FROM EventRecommendedCars"},
      {"EventScoring", "SELECT COUNT(*) FROM EventScoring"},
      {"Event_Music", "SELECT COUNT(*) FROM Event_Music"},
      {"FirstTimeCareerDrivers", "SELECT COUNT(*) FROM FirstTimeCareerDrivers"},
      {"FlyingStartPositions", "SELECT COUNT(*) FROM FlyingStartPositions"},
      {"FreeRoamDrivers", "SELECT COUNT(*) FROM FreeRoamDrivers"},
      {"GameOptionCategories", "SELECT COUNT(*) FROM GameOptionCategories"},
      {"GameOptionCategoryMap", "SELECT COUNT(*) FROM GameOptionCategoryMap"},
      {"GameOptionGroups", "SELECT COUNT(*) FROM GameOptionGroups"},
      {"GameOptionMap", "SELECT COUNT(*) FROM GameOptionMap"},
      {"GameOptionValues", "SELECT COUNT(*) FROM GameOptionValues"},
      {"GameOptions", "SELECT COUNT(*) FROM GameOptions"},
      {"GraffitiPoints", "SELECT COUNT(*) FROM GraffitiPoints"},
      {"List_BadgeAndTitleUnlocks", "SELECT COUNT(*) FROM List_BadgeAndTitleUnlocks"},
      {"List_UpgradeRearWing", "SELECT COUNT(*) FROM List_UpgradeRearWing"},
      {"List_UpgradeRimSizeFront", "SELECT COUNT(*) FROM List_UpgradeRimSizeFront"},
      {"List_UpgradeRimSizeRear", "SELECT COUNT(*) FROM List_UpgradeRimSizeRear"},
      {"List_VariableTiming", "SELECT COUNT(*) FROM List_VariableTiming"},
      {"List_WheelStyle", "SELECT COUNT(*) FROM List_WheelStyle"},
      {"Livery_Categories", "SELECT COUNT(*) FROM Livery_Categories"},
      {"Livery_Decals", "SELECT COUNT(*) FROM Livery_Decals"},
      {"Livery_DecalsSortOrder", "SELECT COUNT(*) FROM Livery_DecalsSortOrder"},
      {"Livery_VinylNames", "SELECT COUNT(*) FROM Livery_VinylNames"},
      {"Livery_VinylsDecals", "SELECT COUNT(*) FROM Livery_VinylsDecals"},
      {"MultiStageSeriesRaces", "SELECT COUNT(*) FROM MultiStageSeriesRaces"},
  };
  for (const auto& [name, sql] : kWorldSql) {
    const int64_t n = count_rows(db, sql);
    if (n >= 0) table_row_counts_[name] = n;
  }
}

void Fh2ParityTables::query_profile_and_reward_tables(sqlite3* db) {
  if (!db) return;
  static constexpr std::pair<const char*, const char*> kProfileSql[] = {
      {"NewProfile_BadgeTitleProgress", "SELECT COUNT(*) FROM NewProfile_BadgeTitleProgress"},
      {"NewProfile_BadgeTitleUnlocks", "SELECT COUNT(*) FROM NewProfile_BadgeTitleUnlocks"},
      {"NewProfile_CarExperienceRevealsSeen", "SELECT COUNT(*) FROM NewProfile_CarExperienceRevealsSeen"},
      {"NewProfile_CarExperienceUnlocks", "SELECT COUNT(*) FROM NewProfile_CarExperienceUnlocks"},
      {"NewProfile_CarPointsOfInterestProgress", "SELECT COUNT(*) FROM NewProfile_CarPointsOfInterestProgress"},
      {"NewProfile_CareerEventUnlocks", "SELECT COUNT(*) FROM NewProfile_CareerEventUnlocks"},
      {"NewProfile_CareerHubUnlocks", "SELECT COUNT(*) FROM NewProfile_CareerHubUnlocks"},
      {"NewProfile_Career_AIHistory", "SELECT COUNT(*) FROM NewProfile_Career_AIHistory"},
      {"NewProfile_Career_Affinity", "SELECT COUNT(*) FROM NewProfile_Career_Affinity"},
      {"NewProfile_Career_CarGroups", "SELECT COUNT(*) FROM NewProfile_Career_CarGroups"},
      {"NewProfile_Career_EventCarsClaimed", "SELECT COUNT(*) FROM NewProfile_Career_EventCarsClaimed"},
      {"NewProfile_Career_EventResults", "SELECT COUNT(*) FROM NewProfile_Career_EventResults"},
      {"NewProfile_Career_Garage", "SELECT COUNT(*) FROM NewProfile_Career_Garage"},
      {"NewProfile_Career_PurchasedParts", "SELECT COUNT(*) FROM NewProfile_Career_PurchasedParts"},
      {"NewProfile_Career_RaceResults", "SELECT COUNT(*) FROM NewProfile_Career_RaceResults"},
      {"NewProfile_Career_TrackUsage", "SELECT COUNT(*) FROM NewProfile_Career_TrackUsage"},
      {"NewProfile_ChangeTracking", "SELECT COUNT(*) FROM NewProfile_ChangeTracking"},
      {"NewProfile_ContentSeen", "SELECT COUNT(*) FROM NewProfile_ContentSeen"},
      {"NewProfile_GameplayAggregate", "SELECT COUNT(*) FROM NewProfile_GameplayAggregate"},
      {"NewProfile_LastUsedGarageId", "SELECT COUNT(*) FROM NewProfile_LastUsedGarageId"},
      {"NewProfile_PerkUnlock", "SELECT COUNT(*) FROM NewProfile_PerkUnlock"},
      {"NewProfile_RoadTripDestinationEventSetUnlocks",
       "SELECT COUNT(*) FROM NewProfile_RoadTripDestinationEventSetUnlocks"},
      {"NewProfile_RoadTripDestinationVisits", "SELECT COUNT(*) FROM NewProfile_RoadTripDestinationVisits"},
      {"NewProfile_RoadTripEventProgress", "SELECT COUNT(*) FROM NewProfile_RoadTripEventProgress"},
      {"PerformanceBudget", "SELECT COUNT(*) FROM PerformanceBudget"},
      {"PerformanceBudgetCameras", "SELECT COUNT(*) FROM PerformanceBudgetCameras"},
      {"PittingProfiles", "SELECT COUNT(*) FROM PittingProfiles"},
      {"PlayerLevelDef", "SELECT COUNT(*) FROM PlayerLevelDef"},
      {"Powertrains", "SELECT COUNT(*) FROM Powertrains"},
      {"PrizeCarTombola", "SELECT COUNT(*) FROM PrizeCarTombola"},
      {"RaceModes", "SELECT COUNT(*) FROM RaceModes"},
      {"Races", "SELECT COUNT(*) FROM Races"},
      {"RacesSpecial", "SELECT COUNT(*) FROM RacesSpecial"},
      {"Rewards_DriverLevelv3", "SELECT COUNT(*) FROM Rewards_DriverLevelv3"},
      {"Rewards_EventCars", "SELECT COUNT(*) FROM Rewards_EventCars"},
      {"Rewards_EventPrizes", "SELECT COUNT(*) FROM Rewards_EventPrizes"},
      {"Rewards_EventUnlock", "SELECT COUNT(*) FROM Rewards_EventUnlock"},
      {"Rewards_LoyaltyCars", "SELECT COUNT(*) FROM Rewards_LoyaltyCars"},
      {"Rewards_ShowroomUnlocks", "SELECT COUNT(*) FROM Rewards_ShowroomUnlocks"},
      {"Rewards_Wristband", "SELECT COUNT(*) FROM Rewards_Wristband"},
      {"RoadTripLocationTypes", "SELECT COUNT(*) FROM RoadTripLocationTypes"},
      {"SplitPoints", "SELECT COUNT(*) FROM SplitPoints"},
      {"SponsorshipDeals", "SELECT COUNT(*) FROM SponsorshipDeals"},
      {"StartGridPositions", "SELECT COUNT(*) FROM StartGridPositions"},
      {"StripeColors", "SELECT COUNT(*) FROM StripeColors"},
      {"TeamColors", "SELECT COUNT(*) FROM TeamColors"},
      {"ThumbnailTypes", "SELECT COUNT(*) FROM ThumbnailTypes"},
      {"TimeOfDayDescriptions", "SELECT COUNT(*) FROM TimeOfDayDescriptions"},
      {"TireMod_FrictionScale", "SELECT COUNT(*) FROM TireMod_FrictionScale"},
      {"ToggleActive", "SELECT COUNT(*) FROM ToggleActive"},
      {"TrackPittingZones", "SELECT COUNT(*) FROM TrackPittingZones"},
      {"TrackSpecificAI", "SELECT COUNT(*) FROM TrackSpecificAI"},
      {"TrackStartingMerges", "SELECT COUNT(*) FROM TrackStartingMerges"},
      {"TurnSections", "SELECT COUNT(*) FROM TurnSections"},
      {"UpgradeAreas", "SELECT COUNT(*) FROM UpgradeAreas"},
      {"UpgradeTypes", "SELECT COUNT(*) FROM UpgradeTypes"},
      {"UpgradeWizardParts", "SELECT COUNT(*) FROM UpgradeWizardParts"},
      {"UpgradeWizardPartsRemoval", "SELECT COUNT(*) FROM UpgradeWizardPartsRemoval"},
      {"UpgradeWizardPowerRemoval", "SELECT COUNT(*) FROM UpgradeWizardPowerRemoval"},
      {"Upgrades", "SELECT COUNT(*) FROM Upgrades"},
      {"VersionInfo", "SELECT COUNT(*) FROM VersionInfo"},
      {"WheelExceptions", "SELECT COUNT(*) FROM WheelExceptions"},
      {"WheelLayouts", "SELECT COUNT(*) FROM WheelLayouts"},
      {"WheelNormOffsets", "SELECT COUNT(*) FROM WheelNormOffsets"},
      {"WristbandScoring", "SELECT COUNT(*) FROM WristbandScoring"},
      {"Wristbands", "SELECT COUNT(*) FROM Wristbands"},
  };
  for (const auto& [name, sql] : kProfileSql) {
    const int64_t n = count_rows(db, sql);
    if (n >= 0) table_row_counts_[name] = n;
  }
}

void Fh2ParityTables::index_string_tables(const shift::vfs::VirtualFileSystem& vfs, std::string_view locale_code) {
  indexed_str_tables_.clear();
  const std::string loc = locale_code.empty() ? std::string("en") : shift::core::lower_ascii(locale_code);
  for (const std::string& tbl : single_player_string_tables()) {
    const std::string p1 = "media/strings/" + loc + "/" + tbl + ".str";
    const std::string p2 = "media/strings/en/" + tbl + ".str";
    if (vfs.exists(p1) || vfs.exists(p2)) {
      indexed_str_tables_.push_back(tbl);
    }
  }
}

void Fh2ParityTables::index_audio_banks(const shift::vfs::VirtualFileSystem& vfs, std::string_view locale_code) {
  indexed_fev_banks_.clear();
  for (const std::string& fev : single_player_ambient_fev_banks()) {
    if (vfs.exists("media/audio/" + fev) || vfs.exists("media/audio/ambience/" + fev)) {
      indexed_fev_banks_.push_back(fev);
    }
  }
  const std::array<std::string_view, 3> kLocFamilies{"VO_", "TU1_VO_", "SatNav_"};
  for (const auto fam : kLocFamilies) {
    const std::string vpath = resolve_localized_vo_fev(fam, locale_code);
    if (vfs.exists(vpath)) {
      indexed_fev_banks_.push_back(vpath);
    }
  }
}

struct DbGuard {
  sqlite3* db = nullptr;
  ~DbGuard() {
    if (db) sqlite3_close(db);
  }
};

bool open_gamedb_from_vfs(const shift::vfs::VirtualFileSystem& vfs, DbGuard& out) {
  static constexpr std::array<std::string_view, 4> kPaths = {"media/db/gamedb.slt", "db/gamedb.slt", "media/gamedb.slt",
                                                             "gamedb.slt"};
  for (std::string_view p : kPaths) {
    std::vector<uint8_t> bytes;
    if (!vfs.read_file(p, bytes) || bytes.empty()) continue;
    if (sqlite3_open_v2(":memory:", &out.db, SQLITE_OPEN_READWRITE, nullptr) != SQLITE_OK) return false;
    void* buf = sqlite3_malloc64(bytes.size());
    if (!buf) return false;
    std::memcpy(buf, bytes.data(), bytes.size());
    const unsigned flags = SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_READONLY;
    return sqlite3_deserialize(out.db, "main", static_cast<unsigned char*>(buf),
                               static_cast<sqlite3_int64>(bytes.size()), static_cast<sqlite3_int64>(bytes.size()),
                               flags) == SQLITE_OK;
  }
  return false;
}

bool Fh2ParityTables::load(const shift::vfs::VirtualFileSystem& vfs, sqlite3* db, std::string_view locale_code) {
  table_row_counts_.clear();
  cars_.clear();
  trans_upgrades_.clear();
  summary_ = {};
  summary_.active_locale = locale_code.empty() ? std::string("EN") : shift::core::upper_ascii(locale_code);

  DbGuard owned_db;
  sqlite3* eff_db = db;
  if (!eff_db && open_gamedb_from_vfs(vfs, owned_db)) eff_db = owned_db.db;

  query_key_tables(eff_db);
  query_car_and_upgrade_tables(eff_db);
  query_world_event_tables(eff_db);
  query_profile_and_reward_tables(eff_db);
  index_string_tables(vfs, locale_code);
  index_audio_banks(vfs, locale_code);

  summary_.db_tables_queried = table_row_counts_.size();
  for (const auto& [k, v] : table_row_counts_) {
    if (v > 0) summary_.db_rows_total += static_cast<size_t>(v);
  }
  summary_.key_cars_loaded = cars_.size();
  summary_.transmission_upgrades_loaded = trans_upgrades_.size();
  summary_.string_tables_indexed = indexed_str_tables_.size();
  summary_.audio_fev_banks_indexed = indexed_fev_banks_.size();
  return summary_.db_tables_queried > 0 || summary_.string_tables_indexed > 0 || summary_.audio_fev_banks_indexed > 0;
}

}  // namespace shift::games::fh2
