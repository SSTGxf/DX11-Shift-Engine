add_library(shift_game_fh2 STATIC
  src/fh2_module.cpp
)
add_library(shift::game_fh2 ALIAS shift_game_fh2)
target_include_directories(shift_game_fh2 PUBLIC include)
target_link_libraries(shift_game_fh2 PUBLIC
  shift_core
  shift_vfs
  shift_forzatech360
  shift_data
  shift_world
)
set_target_properties(shift_game_fh2 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
if(MSVC)
  target_compile_options(shift_game_fh2 PRIVATE /W4)
else()
  target_compile_options(shift_game_fh2 PRIVATE -Wall -Wextra)
endif()
