#include "race/rally_dialogue.h"

namespace race {

RallyLine rally_pep_talk(int stage, bool final_series, bool player_leads) {
  // The leader's line is the first row, the chaser's the second.
  const int lead = player_leads ? 0 : 1;
  switch (stage) {
    case 1: return {};
    case 2: return {"PreRace", -1};
    case 3: return final_series ? RallyLine{"FinalPreRaceSecondStage", lead} : RallyLine{"PreRace", -1};
    case 4: return final_series ? RallyLine{"FinalPreRaceFinalStage", lead} : RallyLine{"PreRaceLastStage", -1};
    default: return {};
  }
}

RallyLine rally_stage_finish_line(int stage, int total_stages, int place, bool heats) {
  if (heats) return {"FinishedStage", 3};
  if (stage < 1 || stage >= total_stages) return {};
  if (place == 1) return {"FinishedStageFirst", -1};
  if (place > 10) return {"FinishedStageLast", -1};
  return {"FinishedStage", -1};
}

RallyLine rally_post_race_line(bool won, bool final_series, bool first_win_heard) {
  if (!won) return {"PostRaceNoWinFeedback", -1};
  if (final_series) return {"PlayerWonRally", 2};
  if (!first_win_heard) return {"PlayerWonFirstRally", -1};
  return {"PlayerWonRally", -1};
}

RallyLine rally_split_line(double split_delta_s) {
  return split_delta_s <= 0.0 ? RallyLine{"PositiveSplit", -1} : RallyLine{"NegativeSplit", -1};
}

RallyLine rally_split_line(double split_delta_s, double now_s, double& last_vo_time_s, double min_interval_s) {
  if (last_vo_time_s > -1e8 && (now_s - last_vo_time_s) < min_interval_s) {
    return {};
  }
  last_vo_time_s = now_s;
  return rally_split_line(split_delta_s);
}

RallyFinishCue rally_finish_reaction(int place, uint32_t take_index) {
  if (place <= 0) return {};
  if (place == 1) {
    return {"FinishedRallyFirst", -1, false};
  }
  static constexpr const char* kWellDone[5] = {
      "CoDriver/FinishGood/WellDone01", "CoDriver/FinishGood/WellDone02", "CoDriver/FinishGood/WellDone03",
      "CoDriver/FinishGood/WellDone04", "CoDriver/FinishGood/WellDone05",
  };
  static constexpr const char* kUnlucky[5] = {
      "CoDriver/FinishBad/Unlucky01", "CoDriver/FinishBad/Unlucky02", "CoDriver/FinishBad/Unlucky03",
      "CoDriver/FinishBad/Unlucky04", "CoDriver/FinishBad/Unlucky05",
  };
  const uint32_t idx = take_index % 5u;
  if (place <= 3) {
    return {kWellDone[idx], -1, true};
  }
  return {kUnlucky[idx], -1, true};
}

}  // namespace race
