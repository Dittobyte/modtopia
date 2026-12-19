cmake_minimum_required(VERSION 3.20)
project(my_modtopia_mod C)

# The Modtopia SDK is one header, and this template carries it (sdk/include/modtopia/modtopia.h), so it builds offline.
# -DMODTOPIA_SDK_DIR=<a Modtopia checkout> uses that one instead; -DMODTOPIA_FETCH=ON fetches it (MODTOPIA_GIT_TAG) from GitHub.
set(MODTOPIA_SDK_DIR "" CACHE PATH "a Modtopia checkout (empty: the template's own sdk/)")
option(MODTOPIA_FETCH "fetch the SDK from GitHub" OFF)
set(MODTOPIA_GIT_TAG "main" CACHE STRING "the Modtopia version to fetch")
if(MODTOPIA_SDK_DIR)
  set(modtopia_SOURCE_DIR ${MODTOPIA_SDK_DIR})
elseif(MODTOPIA_FETCH)
  include(FetchContent)
  FetchContent_Declare(modtopia GIT_REPOSITORY https://github.com/Dittobyte/Modtopia.git GIT_TAG ${MODTOPIA_GIT_TAG} GIT_SHALLOW TRUE
                       SOURCE_SUBDIR sdk)   # nothing to build: only the headers are used
  FetchContent_MakeAvailable(modtopia)
else()
  set(modtopia_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})
endif()

if(WIN32)
  set(MOD_PLATFORM windows-x64)
elseif(APPLE)
  set(MOD_PLATFORM macos-arm64)
elseif(ANDROID)   # before the aarch64 test: a phone does not load a desktop Linux library
  set(MOD_PLATFORM android-arm64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
  set(MOD_PLATFORM linux-arm64)
else()
  set(MOD_PLATFORM linux-x64)
endif()

# The package's layout in build/stage: mod.toml, bin/<platform>/mod.<dll|so|dylib>, assets/, patches/
set(STAGE ${CMAKE_BINARY_DIR}/stage)
add_library(mod MODULE src/mod.c)
target_include_directories(mod PRIVATE ${modtopia_SOURCE_DIR}/sdk/include)
set_target_properties(mod PROPERTIES PREFIX "" C_STANDARD 11 C_VISIBILITY_PRESET hidden
                      LIBRARY_OUTPUT_DIRECTORY ${STAGE}/bin/${MOD_PLATFORM} RUNTIME_OUTPUT_DIRECTORY ${STAGE}/bin/${MOD_PLATFORM})
foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER ${cfg} CFG)
  set_target_properties(mod PROPERTIES LIBRARY_OUTPUT_DIRECTORY_${CFG} ${STAGE}/bin/${MOD_PLATFORM} RUNTIME_OUTPUT_DIRECTORY_${CFG} ${STAGE}/bin/${MOD_PLATFORM})
endforeach()
if(MSVC OR CMAKE_C_SIMULATE_ID STREQUAL "MSVC")
  set_target_properties(mod PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)   # no runtime DLLs to ship beside it
endif()
if(APPLE)
  add_custom_command(TARGET mod POST_BUILD COMMAND codesign -s - -f $<TARGET_FILE:mod>)   # ad hoc, as SPEC section 14 says
endif()
add_custom_command(TARGET mod POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/mod.toml ${STAGE}/mod.toml
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/README.md ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE ${STAGE})
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/assets)   # files laid over the game's: your own work only
  add_custom_command(TARGET mod POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/assets ${STAGE}/assets)
endif()
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/patches)   # changes to the game's own files, made from your dump with modtopia diff
  add_custom_command(TARGET mod POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/patches ${STAGE}/patches)
endif()

# cmake --build build --target package_mod: build/<id>-<version>.pkmod (tools/pack.py: Python 3.11 or newer)
find_package(Python3 3.11 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_custom_target(package_mod COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/pack.py ${STAGE} --out ${CMAKE_BINARY_DIR} DEPENDS mod)
endif()
