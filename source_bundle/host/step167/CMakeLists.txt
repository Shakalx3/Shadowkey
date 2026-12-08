cmake_minimum_required(VERSION 3.28)
project(ShadowkeyGoblinGLES LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(ShadowkeyGoblinGLES main.cpp)
target_compile_features(ShadowkeyGoblinGLES PRIVATE cxx_std_20)
target_compile_options(ShadowkeyGoblinGLES PRIVATE -fno-exceptions -fno-rtti -fno-builtin)
target_link_libraries(ShadowkeyGoblinGLES PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::BitmapGdi
    Symbian::FontStore
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyGoblinGLES UID3 0xE000BEF3)
