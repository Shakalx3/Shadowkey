cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep179EGLSurfaceContext LANGUAGES CXX ASM)
include(SymbianApp)

if(NOT DEFINED STEP179_PROXY OR NOT EXISTS "${STEP179_PROXY}")
  message(FATAL_ERROR "STEP179_PROXY must point to a generated libgles_cm.dso import proxy")
endif()

symbian_add_executable(ShadowkeyStep179EGLSurfaceContext app.cc window_server.cc)
target_compile_features(ShadowkeyStep179EGLSurfaceContext PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep179EGLSurfaceContext PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep179EGLSurfaceContext SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep179EGLSurfaceContext PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${STEP179_PROXY}")
symbian_publish_executable(ShadowkeyStep179EGLSurfaceContext UID3 0xE000BEFF)
