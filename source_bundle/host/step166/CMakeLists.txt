cmake_minimum_required(VERSION 3.28)
project(ShadowkeyCrypt3Explorer LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(ShadowkeyCrypt3Explorer
    app.cc
    window_server.cc
    async_bridge.cc)
target_compile_features(ShadowkeyCrypt3Explorer PRIVATE cxx_std_20)
target_compile_options(ShadowkeyCrypt3Explorer PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyCrypt3Explorer PRIVATE
    Symbian::Stackless
    Symbian::WindowServer
    Symbian::Gdi)
symbian_publish_executable(ShadowkeyCrypt3Explorer UID3 0xE000BEF2)
