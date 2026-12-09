cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep175EGLGetDisplay LANGUAGES CXX ASM)
include(SymbianApp)

if(NOT DEFINED STEP175_PROXY OR NOT EXISTS "${STEP175_PROXY}")
  message(FATAL_ERROR "STEP175_PROXY must point to a generated libgles_cm.dso import proxy")
endif()

symbian_add_executable(ShadowkeyStep175EGLGetDisplay app.cc window_server.cc)
target_compile_features(ShadowkeyStep175EGLGetDisplay PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep175EGLGetDisplay PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep175EGLGetDisplay SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep175EGLGetDisplay PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${STEP175_PROXY}")
symbian_publish_executable(ShadowkeyStep175EGLGetDisplay UID3 0xE000BEFB)
