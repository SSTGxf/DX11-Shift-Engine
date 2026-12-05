#pragma once

#include <cstdint>

namespace carview {

struct DriveApp;
struct DriveSession;

// Tracks returning to the 1000 Club menu after launching Autoshow from
// H_CAR_CHALLENGE_BUY_CARSELECT (BUY CAR on an unowned eligible car).
struct ClubAutoshowReturnState {
  bool autoshow_return_to_club = false;
  int64_t pending_car_id = 0;
};

ClubAutoshowReturnState& club_autoshow_return_state();
bool& club_autoshow_return_to_club();
void set_club_autoshow_return(bool pending, int64_t car_id = 0);

// Called when Autoshow closes: clears `autoshow_return_to_club` and reopens
// the 1000 Club menu (returns true when handled).
bool club_handle_autoshow_exit(DriveSession& s);
bool club_handle_autoshow_exit(DriveApp& app);

}  // namespace carview
