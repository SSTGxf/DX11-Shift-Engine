add_library(shift_game_fm3 STATIC
  src/fm3_module.cpp
)
add_library(shift::game_fm3 ALIAS shift_game_fm3)
target_include_directories(shift_game_fm3 PUBLIC include)
target_link_libraries(shift_game_fm3 PUBLIC
  shift_core
  shift_vfs
  shift_forzatech360
  shift_data
  shift_world
)
set_target_properties(shift_game_fm3 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
if(MSVC)
  target_compile_options(shift_game_fm3 PRIVATE /W4)
else()
  target_compile_options(shift_game_fm3 PRIVATE -Wall -Wextra)
endif()
