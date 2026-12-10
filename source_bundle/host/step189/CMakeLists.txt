cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep189Scene LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(ShadowkeyStep189Scene main.cpp)
target_compile_options(ShadowkeyStep189Scene PRIVATE -fno-exceptions -fno-rtti -fno-builtin)
target_link_libraries(ShadowkeyStep189Scene PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::BitmapGdi
    Symbian::FontStore)
symbian_publish_executable(ShadowkeyStep189Scene UID3 0xE000BF09)
