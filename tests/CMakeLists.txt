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
if(CP_TEST_SHARDS)
  # ONE place to edit: for each named shard, its doctest test-case patterns (CP_SHARD_<n>_TC) and/or source-file patterns
  # (CP_SHARD_<n>_SF), and its ctest timeout in seconds (CP_SHARD_<n>_TIMEOUT). The last shard, "rest", is built from the same
  # lists as "everything the named shards do not match", so a new test case always lands in some shard.
  # Timeouts: 2 x the shard time with the machine to itself, rounded and widened where a loaded run came close (gcc, 24 Oct 2026, docs/progress/suitespeed2/SLOW_CASES.md: roadtool_and_grading 45 s,
  # rest 30, vegetation 44, interchange 53, timing_and_unrestricted 50, fuzz_planar_others 64, fuzz_planar_seed2 70-110), so that the SERIAL worst case
  # (every shard running to its limit one after another) is 80+80+100+130+130+130+220+20 coverage = 890 s, within the 15 minutes of contract item 26.
  # Under heavy load from other agents a shard can take 2x its alone time (interchange took 106 s, seed 2 174 s on 24 Oct 14:20): raise a limit only with a new measurement.
  set(CP_SHARD_NAMES interchange fuzz_planar_seed2 fuzz_planar_others timing_and_unrestricted vegetation roadtool_and_grading)
  set(CP_SHARD_interchange_TC "world_cache: interchange*")
  set(CP_SHARD_interchange_TIMEOUT 130)
  set(CP_SHARD_fuzz_planar_seed2_TC "world_cache: planar fuzz*seed 2")
  set(CP_SHARD_fuzz_planar_seed2_TIMEOUT 220)
  set(CP_SHARD_fuzz_planar_others_TC "world_cache: planar fuzz*seed 1" "world_cache: planar fuzz*seed 3" "world_cache: planar fuzz*seed 4"
      "world_cache: planar fuzz*seed 5" "world_cache: planar fuzz*seed 6")
  set(CP_SHARD_fuzz_planar_others_TIMEOUT 130)
  set(CP_SHARD_timing_and_unrestricted_TC "world_cache: timing*" "world_cache: fuzz without*" "world_cache: unrestricted fuzz*")
  set(CP_SHARD_timing_and_unrestricted_TIMEOUT 130)
  set(CP_SHARD_vegetation_SF "*test_vegetation.cpp")
  set(CP_SHARD_vegetation_TIMEOUT 100)
  set(CP_SHARD_roadtool_and_grading_SF "*test_road_tool.cpp" "*test_grading.cpp")
  set(CP_SHARD_roadtool_and_grading_TIMEOUT 80)
  set(CP_SHARD_rest_TIMEOUT 80)
  # Filters are comma-separated in doctest, so a test case name must not contain a comma if a shard names it.
  set(_all_tc "")
  set(_all_sf "")
  foreach(_s ${CP_SHARD_NAMES})
    list(APPEND _all_tc ${CP_SHARD_${_s}_TC})
    list(APPEND _all_sf ${CP_SHARD_${_s}_SF})
  endforeach()
  foreach(_s ${CP_SHARD_NAMES})
    set(CP_SHARD_${_s} "")
    if(CP_SHARD_${_s}_TC)
      string(REPLACE ";" "," _j "${CP_SHARD_${_s}_TC}")
      list(APPEND CP_SHARD_${_s} "--test-case=${_j}")
    endif()
    if(CP_SHARD_${_s}_SF)
      string(REPLACE ";" "," _j "${CP_SHARD_${_s}_SF}")
      list(APPEND CP_SHARD_${_s} "--source-file=${_j}")
    endif()
  endforeach()
  string(REPLACE ";" "," _j "${_all_tc}")
  set(CP_SHARD_rest "--test-case-exclude=${_j}")
  string(REPLACE ";" "," _j "${_all_sf}")
  list(APPEND CP_SHARD_rest "--source-file-exclude=${_j}")
  set(CP_SHARD_NAMES ${CP_SHARD_NAMES} rest)
  set(_lines "")
  foreach(_s ${CP_SHARD_NAMES})
    add_test(NAME sim_core_tests.${_s} COMMAND sim_core_tests ${CP_SHARD_${_s}})
    set_tests_properties(sim_core_tests.${_s} PROPERTIES TIMEOUT ${CP_SHARD_${_s}_TIMEOUT} PROCESSORS 1)
    string(REPLACE ";" "|" _joined "${CP_SHARD_${_s}}")
    string(APPEND _lines "${_s}|${_joined}\n")
  endforeach()
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/shards.txt "${_lines}")
  add_test(NAME sim_core_tests.coverage
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:sim_core_tests> -DSHARDS=${CMAKE_CURRENT_BINARY_DIR}/shards.txt -P ${CMAKE_CURRENT_SOURCE_DIR}/check_shards.cmake)
  set_tests_properties(sim_core_tests.coverage PROPERTIES TIMEOUT 20)
else()
  # CP_TEST_SHARDS=OFF: one ctest test running the whole exe (about 430 s serial on gcc).
  add_test(NAME sim_core_tests COMMAND sim_core_tests)
  set_tests_properties(sim_core_tests PROPERTIES TIMEOUT 900)
endif()
