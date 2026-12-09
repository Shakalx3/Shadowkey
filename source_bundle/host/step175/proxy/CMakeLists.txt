cmake_minimum_required(VERSION 3.28)
project(libgles_cm_proxy LANGUAGES ASM)
add_library(generate_libgles_cm_proxy OBJECT exports.S)
set_target_properties(generate_libgles_cm_proxy PROPERTIES POSITION_INDEPENDENT_CODE ON)
add_custom_command(
  OUTPUT "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso"
  COMMAND "${CMAKE_LINKER}" -shared -T "${CMAKE_CURRENT_SOURCE_DIR}/proxy.ld"
          --version-script=${CMAKE_CURRENT_SOURCE_DIR}/exports.map
          -o "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso"
          "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/generate_libgles_cm_proxy.dir/exports.S.o"
  DEPENDS generate_libgles_cm_proxy exports.map proxy.ld
  VERBATIM)
add_custom_target(generate_libgles_cm_proxy DEPENDS "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso")
