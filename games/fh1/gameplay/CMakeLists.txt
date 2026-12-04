# FH1-only gameplay modules extracted from apps/carview (ARCH-03).
# Added by apps/carview/CMakeLists.txt after carview_render and carview_hud are defined.
add_library(shift_game_fh1_gameplay STATIC
  campaign_director.cpp
  campaign_ui.cpp
  first_time_career_ui.cpp
  story_intro.cpp
  club_menu.cpp
  club_screens.cpp
  club_view.cpp
  career_page.cpp
  events_page.cpp)
set_target_properties(shift_game_fh1_gameplay PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(shift_game_fh1_gameplay
  PUBLIC
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/games/fh1/gameplay"
  PRIVATE
    "${CMAKE_SOURCE_DIR}/apps/carview")
target_link_libraries(shift_game_fh1_gameplay PUBLIC
  shift_game_fh1
  carview_render
  carview_hud
  shift_race
  shift_freeroam
  shift_garage
  shift_cutscene
  shift_drive
  shift_audio
  shift_cars
  shift_profile)
