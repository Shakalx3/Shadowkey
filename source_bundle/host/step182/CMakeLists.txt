cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep182ConeEGL LANGUAGES CXX ASM)
include(SymbianApp)
if(NOT DEFINED S60_SDK_INCLUDE_ROOT OR NOT EXISTS "${S60_SDK_INCLUDE_ROOT}/apparc.h")
 message(FATAL_ERROR "S60_SDK_INCLUDE_ROOT must point to the S60 FP1 Epoc32/include directory")
endif()
if(NOT DEFINED STEP182_PROXY OR NOT EXISTS "${STEP182_PROXY}")
 message(FATAL_ERROR "STEP182_PROXY must point to a generated libgles_cm.dso import proxy")
endif()
symbian_add_executable(ShadowkeyStep182ConeEGL app.cc window_server.cc)
target_compile_features(ShadowkeyStep182ConeEGL PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep182ConeEGL PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep182ConeEGL SYSTEM PRIVATE "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_include_directories(ShadowkeyStep182ConeEGL SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include"
    "${SYMBIAN_SDK_PREFIX}/include/platform"
    "${S60_SDK_INCLUDE_ROOT}"
    "${S60_SDK_INCLUDE_ROOT}/variant")
target_link_libraries(ShadowkeyStep182ConeEGL PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${S60_SDK_INCLUDE_ROOT}/../release/armv5/lib/eikcore.dso"
    "${S60_SDK_INCLUDE_ROOT}/../release/armv5/lib/apparc.dso"
    "${STEP182_PROXY}")
symbian_publish_executable(ShadowkeyStep182ConeEGL UID3 0xE000BF01)
