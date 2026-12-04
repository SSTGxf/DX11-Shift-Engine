add_library(shift_core STATIC
  src/game_module.cpp
  src/title_registry.cpp)
set_target_properties(shift_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(shift_core PUBLIC include)
if(MSVC)
  target_compile_options(shift_core PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:/W4>)
else()
  target_compile_options(shift_core PRIVATE -Wall -Wextra)
endif()
