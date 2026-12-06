add_library(shift_game_fh1 STATIC
  src/fh1_module.cpp
  src/fh1_ui_catalog.cpp)
set_target_properties(shift_game_fh1 PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(shift_game_fh1 PUBLIC include)
target_link_libraries(shift_game_fh1 PUBLIC shift_core shift_vfs shift_catalog shift_data fh1data shift_world)
if(MSVC)
  target_compile_options(shift_game_fh1 PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:/W4>)
else()
  target_compile_options(shift_game_fh1 PRIVATE -Wall -Wextra)
endif()
