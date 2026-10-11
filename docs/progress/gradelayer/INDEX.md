# INDEX (gradelayer)

No renders (engine work). Files of this round:

| File | What |
|---|---|
| `sim_core/include/cp/grading_layer.h`, `sim_core/src/grading_layer.cpp` | "graded_ground" layer: GradedGround tiles, GradingState, LayerGround, dirty path |
| `sim_core/include/cp/structure_layer.h`, `sim_core/src/structure_layer.cpp` | "structures" layer (bridges, tunnels, retaining walls), `add_ground_layers` |
| `sim_core/include/cp/world_cache.h`, `sim_core/src/world_cache.cpp` | `WorldCacheParams::ground`, `layer_errors()`, `layer_state<T>()`; registration in the constructor |
| `tests/test_ground_layers.cpp` | 16 test cases (see COMPARE.md and STATUS.md) |
| `unreal/.../CityPainterSim/Private/SimCore/Wrap_grading_layer.cpp`, `Wrap_structure_layer.cpp` | wrappers the Build.cs guard needs (not compiled in Unreal) |
| `docs/unreal-architecture.md` section 8 | host contract and the calls the Unreal side must make |
| `budget.txt` | update budget output (both compilers) and dirty-bound / street-grid numbers |
