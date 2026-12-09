add_library(gles_cm_proxy_words OBJECT exports.S)
set(proxy_file "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso")
add_custom_command(
  OUTPUT "${proxy_file}"
  COMMAND "${CMAKE_LINKER}" -m armelf -shared --hash-style=sysv --build-id=none
    --soname=libgles_cm.dso
    --version-script="${CMAKE_CURRENT_SOURCE_DIR}/exports.map"
    -T "${CMAKE_CURRENT_SOURCE_DIR}/proxy.ld"
    $<TARGET_OBJECTS:gles_cm_proxy_words>
    -o "${proxy_file}"
  DEPENDS gles_cm_proxy_words exports.map proxy.ld
  COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(generate_libgles_cm_proxy DEPENDS "${proxy_file}")
