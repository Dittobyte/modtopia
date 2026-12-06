cmake_minimum_required(VERSION 3.20)
project(modtopia VERSION 0.12.1 LANGUAGES C)

# Modtopia: the loader core (a static library a host links), the SDK headers, the command-line tool, the tests and the example mods.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
if(MSVC AND NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
  add_compile_options(/W4 /utf-8 /std:c11 /experimental:c11atomics)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

set(MODTOPIA_CORE_SOURCES
  core/src/mt_util.c core/src/mt_toml.c core/src/mt_version.c core/src/mt_zip.c core/src/mt_manifest.c core/src/mt_loader.c
  core/src/mt_config.c core/src/mt_runtime.c core/src/mt_patch.c core/src/mt_net.c core/src/mt_png.c core/src/mt_ask.c)

add_library(modtopia_core STATIC ${MODTOPIA_CORE_SOURCES})
target_include_directories(modtopia_core PUBLIC sdk/include)
if(NOT WIN32)
  target_link_libraries(modtopia_core PUBLIC ${CMAKE_DL_LIBS} pthread m)
endif()

add_library(modtopia_shared SHARED ${MODTOPIA_CORE_SOURCES})
set_target_properties(modtopia_shared PROPERTIES OUTPUT_NAME "modtopia" C_VISIBILITY_PRESET hidden)
target_include_directories(modtopia_shared PUBLIC sdk/include)
target_compile_definitions(modtopia_shared PRIVATE MODTOPIA_SHARED_BUILD)
if(NOT WIN32)
  target_link_libraries(modtopia_shared PUBLIC ${CMAKE_DL_LIBS} pthread m)
endif()

add_executable(modtopia tools/modtopia_cli.c)
target_link_libraries(modtopia PRIVATE modtopia_core)

option(MODTOPIA_EXAMPLES "build the example mods" ON)
if(MODTOPIA_EXAMPLES)
  add_subdirectory(examples)
  add_subdirectory(catalog)   # the mods published as downloads (it uses the examples' platform tag)
endif()

enable_testing()
add_subdirectory(tests)
