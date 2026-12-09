cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep177EGLSurfaceContext LANGUAGES CXX ASM)
include(SymbianApp)

if(NOT DEFINED STEP177_PROXY OR NOT EXISTS "${STEP177_PROXY}")
  message(FATAL_ERROR "STEP177_PROXY must point to a generated libgles_cm.dso import proxy")
endif()

symbian_add_executable(ShadowkeyStep177EGLSurfaceContext app.cc window_server.cc)
target_compile_features(ShadowkeyStep177EGLSurfaceContext PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep177EGLSurfaceContext PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep177EGLSurfaceContext SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep177EGLSurfaceContext PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${STEP177_PROXY}")
symbian_publish_executable(ShadowkeyStep177EGLSurfaceContext UID3 0xE000BEFD)
