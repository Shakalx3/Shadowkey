cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep173EGLImportOnly LANGUAGES CXX ASM)
include(SymbianApp)
symbian_add_executable(ShadowkeyStep173EGLImportOnly app.cc window_server.cc)
target_compile_features(ShadowkeyStep173EGLImportOnly PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep173EGLImportOnly PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(ShadowkeyStep173EGLImportOnly PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::EGL)
symbian_publish_executable(ShadowkeyStep173EGLImportOnly UID3 0xE000BEF9)
