cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep176EGLGetDisplay LANGUAGES CXX ASM)
include(SymbianApp)

if(NOT DEFINED STEP176_PROXY OR NOT EXISTS "${STEP176_PROXY}")
  message(FATAL_ERROR "STEP176_PROXY must point to a generated libgles_cm.dso import proxy")
endif()

symbian_add_executable(ShadowkeyStep176EGLGetDisplay app.cc window_server.cc)
target_compile_features(ShadowkeyStep176EGLGetDisplay PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep176EGLGetDisplay PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep176EGLGetDisplay SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep176EGLGetDisplay PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${STEP176_PROXY}")
symbian_publish_executable(ShadowkeyStep176EGLGetDisplay UID3 0xE000BEFC)
