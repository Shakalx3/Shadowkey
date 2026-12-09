cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep172DeferredGetDisplay LANGUAGES CXX ASM)
include(SymbianApp)
symbian_add_executable(ShadowkeyStep172DeferredGetDisplay app.cc window_server.cc)
target_compile_features(ShadowkeyStep172DeferredGetDisplay PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep172DeferredGetDisplay PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyStep172DeferredGetDisplay PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyStep172DeferredGetDisplay UID3 0xE000BEF8)
