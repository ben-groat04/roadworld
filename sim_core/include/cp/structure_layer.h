#pragma once
// The "structures" WorldCache layer: bridges, tunnels and retaining walls (structure_mesh.h) as per-tile MeshChunks on
// the same dirty path as the road mesh and the graded ground. It reads the "graded_ground" layer (the walls and
// foundations stand on the GRADED ground, exactly as export_graded.cpp builds them).
//
// Owners, each a pure function of the graph, the final sampled road and the graded ground:
//   kind 0  retaining walls of one road: wall_runs(sampled road) -> build_retaining_walls(runs, ground, context)
//   kind 1  bridges and tunnels of one edge: build_edge_structures(graph, region, edge, ground, params, 0, 0, wall_ends)
// A tile's chunk is the owners that touch it, appended in (kind, id) order and cut by build_structure_chunks, so
// the incremental result is bit-identical to a rebuild. An owner is rebuilt when
//   - its edge was edited or re-prepared by the grading cluster (graded_ground report),
//   - an edge within structure_neighbour_margin of its footprint changed (old or new centreline): other roads under a
//     bridge, junction nodes, neighbouring piers, wall exclusion discs and portals,
//   - a graded block under its footprint (grown by 6 m) changed (GradingState::changed_rects).
// Walls are built per road (not for the whole network at once): a wall run never joins a run of another road.
#include <memory>
#include <string>

#include "cp/grading_layer.h"

namespace cp {

std::unique_ptr<WorldLayer> make_structures_layer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size,
                                                  std::string* error = nullptr);

// Registers "graded_ground" (and "structures" when cfg->structures) on the cache. Used by the WorldCache constructor
// when WorldCacheParams::ground is set; callable directly to add them later. Returns false and fills *error on failure.
bool add_ground_layers(WorldCache& cache, std::shared_ptr<const GroundLayerConfig> cfg, std::string* error = nullptr);

}  // namespace cp
