cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep168MinimalGLES LANGUAGES CXX ASM)
include(SymbianApp)
symbian_add_executable(ShadowkeyStep168MinimalGLES app.cc window_server.cc)
target_compile_features(ShadowkeyStep168MinimalGLES PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep168MinimalGLES PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyStep168MinimalGLES PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyStep168MinimalGLES UID3 0xE000BEF4)
