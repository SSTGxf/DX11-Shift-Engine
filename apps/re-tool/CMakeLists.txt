add_executable(shift-re-tool main.cpp)
target_link_libraries(shift-re-tool PRIVATE
  shift_core
  shift_vfs
  shift_forzatech360
  shift_setup
  shift_catalog
  shift_audio
)
set_target_properties(shift-re-tool PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
