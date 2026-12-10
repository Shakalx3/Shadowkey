cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep188Scene LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(ShadowkeyStep188Scene main.cpp)
target_compile_options(ShadowkeyStep188Scene PRIVATE -fno-exceptions -fno-rtti -fno-builtin)
target_link_libraries(ShadowkeyStep188Scene PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::BitmapGdi
    Symbian::FontStore)
symbian_publish_executable(ShadowkeyStep188Scene UID3 0xE000BF07)
