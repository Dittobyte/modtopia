# The core's tests: parsing, versions, packages, resolution, settings, the plan and the overlay (modtopia_tests), and a code mod run against a
# stand-in host with guest memory and registers in plain arrays (the test mod below).
add_library(modtopia_test_mod MODULE test_mod.c)
target_include_directories(modtopia_test_mod PRIVATE ${PROJECT_SOURCE_DIR}/sdk/include)
set_target_properties(modtopia_test_mod PROPERTIES OUTPUT_NAME test_mod PREFIX "" C_VISIBILITY_PRESET hidden)
if(APPLE)
  set_target_properties(modtopia_test_mod PROPERTIES SUFFIX ".dylib")
endif()

add_executable(modtopia_tests test_core.c)
target_link_libraries(modtopia_tests PRIVATE modtopia_core)
target_compile_definitions(modtopia_tests PRIVATE "MT_TEST_MOD=\"$<TARGET_FILE:modtopia_test_mod>\"" "MT_SOURCE_DIR=\"${PROJECT_SOURCE_DIR}\"")
add_dependencies(modtopia_tests modtopia_test_mod)
add_test(NAME modtopia.core COMMAND modtopia_tests WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

# The command-line tool on the example mods (built in examples/): list, plan and check
if(MODTOPIA_EXAMPLES)
  add_test(NAME modtopia.cli COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:modtopia> -DMODS=${CMAKE_BINARY_DIR}/mods -DMAPPINGS=${PROJECT_SOURCE_DIR}/mappings
           -DOUT=${CMAKE_BINARY_DIR}/cli-test -P ${CMAKE_CURRENT_SOURCE_DIR}/cli_test.cmake)
endif()

# The mod template (mdk/) carries its own copy of the SDK header, so it builds offline: the copy must match, and the template must build from it
add_test(NAME mdk.sdk_copy COMMAND ${CMAKE_COMMAND} -E compare_files ${PROJECT_SOURCE_DIR}/sdk/include/modtopia/modtopia.h
         ${PROJECT_SOURCE_DIR}/mdk/sdk/include/modtopia/modtopia.h)
add_test(NAME mdk.build COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test ${PROJECT_SOURCE_DIR}/mdk ${CMAKE_BINARY_DIR}/mdk-test
         --build-generator ${CMAKE_GENERATOR} --build-options -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
         --build-target package_mod)

# the Community Achievements counting service (catalog/community-achievements/service), where node is installed
find_program(MODTOPIA_NODE node)
if(MODTOPIA_NODE)
  add_test(NAME catalog.achievements_service COMMAND ${MODTOPIA_NODE} test_worker.mjs WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/catalog/community-achievements/service)
endif()

# Recompia Events: strict parser, network/cache/local-dir feed, and Python cross-checker
add_executable(test_recompia_events test_recompia_events.c
  ${PROJECT_SOURCE_DIR}/catalog/recompia-events/src/parse.c
  ${PROJECT_SOURCE_DIR}/catalog/recompia-events/src/feed.c)
target_include_directories(test_recompia_events PRIVATE ${PROJECT_SOURCE_DIR}/sdk/include ${PROJECT_SOURCE_DIR}/catalog/recompia-events/src)
add_test(NAME recompia_events.core COMMAND test_recompia_events WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

# the Fan Translation Kit (translation-kit/translate.py) on a made-up data bank, its patches applied by the modtopia tool
find_package(Python3 3.9 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME kit.translation COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/translation_kit_test.py $<TARGET_FILE:modtopia> ${CMAKE_BINARY_DIR}/test-translation)
  add_test(NAME tags.sync COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_tags_sync.py)
  add_test(NAME recompia_events.checker COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_check_events.py $<TARGET_FILE:test_recompia_events>)
endif()
