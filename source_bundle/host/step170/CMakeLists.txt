cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep170ImportControl LANGUAGES CXX ASM)
include(SymbianApp)
symbian_add_executable(ShadowkeyStep170ImportControl app.cc window_server.cc)
target_compile_features(ShadowkeyStep170ImportControl PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep170ImportControl PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyStep170ImportControl PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyStep170ImportControl UID3 0xE000BEF6)
