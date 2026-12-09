cmake_minimum_required(VERSION 3.28)
project(ShadowkeyStep174GLESImportOnly LANGUAGES CXX ASM)
include(SymbianApp)

add_subdirectory(proxy)

symbian_add_executable(ShadowkeyStep174GLESImportOnly app.cc window_server.cc)
target_compile_features(ShadowkeyStep174GLESImportOnly PRIVATE cxx_std_20)
target_compile_options(ShadowkeyStep174GLESImportOnly PRIVATE -fno-exceptions -fno-rtti)
target_include_directories(ShadowkeyStep174GLESImportOnly SYSTEM PRIVATE
    "${SYMBIAN_SDK_PREFIX}/include/graphics")
target_link_libraries(ShadowkeyStep174GLESImportOnly PRIVATE
    Symbian::WindowServer
    Symbian::Gdi
    "${CMAKE_BINARY_DIR}/proxy/libgles_cm.dso")
add_dependencies(ShadowkeyStep174GLESImportOnly generate_libgles_cm_proxy)
symbian_publish_executable(ShadowkeyStep174GLESImportOnly UID3 0xE000BEFA)
