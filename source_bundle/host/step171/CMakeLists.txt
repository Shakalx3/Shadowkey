cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep171GetDisplay LANGUAGES CXX ASM)
include(SymbianApp)
symbian_add_executable(ShadowkeyStep171GetDisplay app.cc window_server.cc)
target_compile_features(ShadowkeyStep171GetDisplay PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep171GetDisplay PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyStep171GetDisplay PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyStep171GetDisplay UID3 0xE000BEF7)
