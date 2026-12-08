cmake_minimum_required(VERSION 3.28)
project(ShadowkeyCrypt3Explorer LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(ShadowkeyCrypt3Explorer main.cpp)
target_compile_options(ShadowkeyCrypt3Explorer PRIVATE -fno-exceptions -fno-rtti -fno-builtin)
target_link_libraries(ShadowkeyCrypt3Explorer PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::BitmapGdi
    Symbian::FontStore
    Symbian::EGL
    Symbian::GLES1)
symbian_publish_executable(ShadowkeyCrypt3Explorer UID3 0xE000BEF2)
