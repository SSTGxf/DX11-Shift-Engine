add_library(shift_game_demo_arcade STATIC
  src/demo_arcade_module.cpp
)
add_library(shift::game_demo_arcade ALIAS shift_game_demo_arcade)
target_include_directories(shift_game_demo_arcade PUBLIC include)
target_link_libraries(shift_game_demo_arcade PUBLIC
  shift_core
  shift_catalog
  shift_world
  shift_drive
  shift_audio
  shift_race
)
set_target_properties(shift_game_demo_arcade PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
if(MSVC)
  target_compile_options(shift_game_demo_arcade PRIVATE /W4)
else()
  target_compile_options(shift_game_demo_arcade PRIVATE -Wall -Wextra)
endif()
