# The example mods, each staged as an unpacked mod folder in <build>/mods/<folder> (mod.toml, bin/<platform>/mod.*, assets/), so a host can
# load them straight from there; `cmake --build . --target packages` packs each into <build>/packages/<id>-<version>.pkmod.
if(WIN32)
  set(MODTOPIA_PLATFORM windows-x64)
elseif(APPLE)
  set(MODTOPIA_PLATFORM macos-arm64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
  set(MODTOPIA_PLATFORM linux-arm64)
else()
  set(MODTOPIA_PLATFORM linux-x64)
endif()
set(MODTOPIA_PLATFORM ${MODTOPIA_PLATFORM} PARENT_SCOPE)

set(MODTOPIA_PACKAGES)
function(modtopia_example folder)
  set(stage ${CMAKE_BINARY_DIR}/mods/${folder})
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/${folder}/mod.toml ${stage}/mod.toml COPYONLY)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${folder}/assets)
    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/${folder}/assets DESTINATION ${stage})
  endif()
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${folder}/src/mod.c)
    set(t example_${folder})
    add_library(${t} MODULE ${folder}/src/mod.c)
    target_include_directories(${t} PRIVATE ${PROJECT_SOURCE_DIR}/sdk/include)
    set_target_properties(${t} PROPERTIES OUTPUT_NAME mod PREFIX "" C_VISIBILITY_PRESET hidden
                          LIBRARY_OUTPUT_DIRECTORY ${stage}/bin/${MODTOPIA_PLATFORM}
                          RUNTIME_OUTPUT_DIRECTORY ${stage}/bin/${MODTOPIA_PLATFORM})
    foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
      string(TOUPPER ${cfg} CFG)
      set_target_properties(${t} PROPERTIES LIBRARY_OUTPUT_DIRECTORY_${CFG} ${stage}/bin/${MODTOPIA_PLATFORM})
    endforeach()
    if(MSVC OR CMAKE_C_SIMULATE_ID STREQUAL "MSVC")
      set_target_properties(${t} PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)   # no runtime DLLs to ship beside it
    endif()
  endif()
  set(MODTOPIA_PACKAGES ${MODTOPIA_PACKAGES} ${folder} PARENT_SCOPE)
endfunction()

modtopia_example(hello-events)
modtopia_example(field-of-view)
modtopia_example(hook-kinds)
modtopia_example(original-movie)

set(pack_cmds)
foreach(folder ${MODTOPIA_PACKAGES})
  list(APPEND pack_cmds COMMAND $<TARGET_FILE:modtopia> pack ${CMAKE_BINARY_DIR}/mods/${folder} ${CMAKE_BINARY_DIR}/packages/${folder}.pkmod)
endforeach()
add_custom_target(packages COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/packages ${pack_cmds} COMMENT "packing the example mods into packages/"
                  DEPENDS modtopia example_hello-events example_field-of-view example_hook-kinds)
