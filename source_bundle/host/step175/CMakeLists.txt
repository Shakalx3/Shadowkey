cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep175EGLGetDisplay LANGUAGES CXX ASM)
include(SymbianApp)

add_subdirectory(proxy)

symbian_add_executable(ShadowkeyStep175EGLGetDisplay app.cc window_server.cc)
target_compile_features(ShadowkeyStep175EGLGetDisplay PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep175EGLGetDisplay PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep175EGLGetDisplay SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep175EGLGetDisplay PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso")
add_dependencies(ShadowkeyStep175EGLGetDisplay generate_libgles_cm_proxy)
symbian_publish_executable(ShadowkeyStep175EGLGetDisplay UID3 0xE000BEFB)
