add_library(shift_catalog STATIC
  src/pi_bands.cpp
  src/racing_catalog.cpp
  src/racing_catalog_visual.cpp
  src/string_table_resolver.cpp)
set_target_properties(shift_catalog PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(shift_catalog PUBLIC include)
target_link_libraries(shift_catalog PUBLIC shift_core shift_vfs shift_data fh1data PRIVATE shift_sqlite3)
if(MSVC)
  target_compile_options(shift_catalog PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:/W4>)
else()
  target_compile_options(shift_catalog PRIVATE -Wall -Wextra)
endif()
