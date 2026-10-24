add_executable(sim_core_tests
  main.cpp
  test_ids.cpp
  test_command.cpp
  test_clothoid.cpp
  test_clothoid_chain.cpp
  test_vertical_profile.cpp
  test_road_graph.cpp
  test_region_pack.cpp
  test_lanes.cpp
  test_edge_sampling.cpp
  test_heightfield.cpp
  test_earthworks.cpp
  test_grading.cpp
  test_junction_interface.cpp
  test_junction_geometry.cpp
  test_junction_connectors.cpp
  test_junction_connectors_fuzz.cpp
  test_junction_merge.cpp
  test_junction_roundabout.cpp
  test_junction_round3.cpp
  test_layout_io.cpp
  test_markings.cpp
  test_export_scene.cpp
  test_render_mesh.cpp
  test_edit_loop.cpp
  test_street_lights.cpp
  test_structure_mesh.cpp
  test_test_layouts.cpp
  test_geom.cpp
  test_region_neutrality.cpp
  test_world_cache.cpp
  test_vegetation.cpp
  test_world.cpp
  test_road_tool.cpp
  test_edit_tool.cpp
  test_tool_ui.cpp
)
target_link_libraries(sim_core_tests PRIVATE sim_core scene_tools)
target_include_directories(sim_core_tests SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/third_party)
target_compile_definitions(sim_core_tests PRIVATE CP_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
target_compile_definitions(sim_core_tests PRIVATE CP_TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data")
if(MSVC)
  # doctest C5285 (specializes std::tuple) is third-party: it is a SYSTEM include, so external warnings off.
  target_compile_options(sim_core_tests PRIVATE /external:W0)
endif()

# ---- ctest registration -------------------------------------------------------------------------------------------
# CP_TEST_SHARDS=ON (default): the suite is split into shards that ctest runs in parallel (`ctest --test-dir build -j 8`).
# A shard is the same sim_core_tests exe run with doctest filters. Shards 1..N-1 name their cases; the LAST shard ("rest")
# is "everything the others exclude", so a new test case always lands in some shard. tests/check_shards.cmake (the ctest
# test sim_core_tests.coverage) lists the cases of every shard and fails on a gap, an overlap or an empty shard.
# CP_TEST_SHARDS=OFF: one ctest test running the whole exe (as before). Running `sim_core_tests` by hand always runs everything.
# Filters are comma-separated in doctest, so a test case name must not contain a comma if a shard names it.
option(CP_TEST_SHARDS "Register the suite as parallel ctest shards" ON)
set(CP_TEST_TIMEOUT 900 CACHE STRING "ctest timeout per test (seconds)")
if(CP_TEST_SHARDS)
  # name | doctest args (as a ;-list). Cases are picked from the measured durations of docs/progress/suitespeed/SLOW_CASES.md.
  set(CP_SHARD_NAMES interchange fuzz_planar_seed2 fuzz_planar_others timing_and_unrestricted vegetation roadtool_and_grading)
  set(CP_SHARD_interchange "--test-case=world_cache: interchange*")
  set(CP_SHARD_fuzz_planar_seed2 "--test-case=world_cache: planar fuzz*seed 2")
  set(CP_SHARD_fuzz_planar_others "--test-case=world_cache: fuzz*several seeds,world_cache: planar fuzz*seed 3,world_cache: planar fuzz*seed 4,world_cache: planar fuzz*seed 5,world_cache: planar fuzz*seed 6")
  set(CP_SHARD_timing_and_unrestricted "--test-case=world_cache: timing*,world_cache: fuzz without*,world_cache: unrestricted fuzz*")
  set(CP_SHARD_vegetation "--source-file=*test_vegetation.cpp")
  set(CP_SHARD_roadtool_and_grading "--source-file=*test_road_tool.cpp,*test_grading.cpp")
  # rest = not named by any shard above
  set(CP_SHARD_rest
    "--test-case-exclude=world_cache: interchange*,world_cache: planar fuzz*,world_cache: fuzz*several seeds,world_cache: timing*,world_cache: fuzz without*,world_cache: unrestricted fuzz*"
    "--source-file-exclude=*test_vegetation.cpp,*test_road_tool.cpp,*test_grading.cpp")
  set(CP_SHARD_NAMES ${CP_SHARD_NAMES} rest)
  set(_lines "")
  foreach(_s ${CP_SHARD_NAMES})
    add_test(NAME sim_core_tests.${_s} COMMAND sim_core_tests ${CP_SHARD_${_s}})
    set_tests_properties(sim_core_tests.${_s} PROPERTIES TIMEOUT ${CP_TEST_TIMEOUT} PROCESSORS 1)
    string(REPLACE ";" "|" _joined "${CP_SHARD_${_s}}")
    string(APPEND _lines "${_s}|${_joined}\n")
  endforeach()
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/shards.txt "${_lines}")
  add_test(NAME sim_core_tests.coverage
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:sim_core_tests> -DSHARDS=${CMAKE_CURRENT_BINARY_DIR}/shards.txt -P ${CMAKE_CURRENT_SOURCE_DIR}/check_shards.cmake)
  set_tests_properties(sim_core_tests.coverage PROPERTIES TIMEOUT 120)
else()
  add_test(NAME sim_core_tests COMMAND sim_core_tests)
  set_tests_properties(sim_core_tests PROPERTIES TIMEOUT ${CP_TEST_TIMEOUT})
endif()
