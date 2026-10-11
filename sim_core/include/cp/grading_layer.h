#pragma once
// The graded ground as a WorldCache layer ("graded_ground"): a road the player draws, edits, deletes or undoes gets
// its cuttings, embankments, wall bands and tunnel bores through the same dirty path as the road mesh. This file only
// WRAPS grading.h through its public functions (sample_edge_for_grading, classify_road, prepare_grading_roads,
// grade_tile_smooth_into, tunnel_volumes); the earthworks algorithm itself lives in grading.cpp.
//
// What a tile is
//   GradedGround: the height texture of one WorldCacheParams::tile_size square (default 256 m), res metres per texel
//   (default 0.5), (N+1) x (N+1) texels with N = tile_size / res. The LAST row and column are the first row / column of
//   the east / north neighbour (a shared edge), so neighbouring tiles can be meshed without seams; the shared texels are
//   bit-identical in both tiles (grading is a pure function of the texel position). Heights are absolute z, float.
//   `footprint` per texel: 0 free ground, 1 under a road / wall solid, 2 engineered rock-cut face (grading.h).
//   `bores`: tunnel volumes that touch the tile (the terrain material discards ground inside them; pack_tunnels()).
//   A tile exists where a road can influence the ground (its influence boxes grown by the smoothing halo overlap the
//   tile); everywhere else the host keeps drawing the natural terrain. Tiles still hold the natural ground around the
//   roads, so the host replaces the natural terrain mesh by the graded tile wholesale.
//
// Dirty path (exact, tested)
//   1. Roads: every edge is sampled and classified on its own (sample_edge_for_grading + classify_road, Authored
//      structures). prepare_grading_roads() lets neighbouring roads influence each other (walls, medians, shared
//      structures). Those interactions are local: road a reads road b only if their boxes overlap in one of the phases of
//      prepare_grading_roads. The layer keeps for every road the union D of the three boxes of those phases (before
//      prepare, after the walls, final). An edit re-prepares the CLUSTER: the edited roads plus every road whose D
//      overlaps the old or new D of a cluster member, transitively. Roads outside the cluster provably see the same
//      neighbours, so the result equals a prepare of the whole graph. A dense town is one cluster (cost grows with the
//      cluster, not with the world).
//   2. Tiles: the places where graded texels can change are the roads' INFLUENCE BOXES (the coarse reach boxes grade
//      tiles are culled with, plus the run-out box at both ends), old and new, of the cluster. A texel of the smoothed
//      ground reads the raw grading within a halo of (relax_iters + ceil(relax_margin / res) + 2) texels. So a block
//      (block_cells x block_cells texels, the unit of recomputation) is recomputed iff the block grown by that halo
//      overlaps an influence box. Everything else is provably unchanged (the bound is tested: no texel outside the
//      dirty set changes, against a from-scratch build). A tile is replaced by a copy of the old one with the dirty
//      blocks overwritten; a tile with identical content keeps its snapshot and version.
//   3. Invariant (as for every layer): update() leaves the layer bit-identical to rebuild_all().
//
// Host contract: see docs/unreal-architecture.md section 8. Single-threaded like the rest of WorldCache.
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "cp/grading.h"
#include "cp/heightfield.h"
#include "cp/road_graph.h"
#include "cp/structure_mesh.h"
#include "cp/tile_key.h"
#include "cp/vec.h"
#include "cp/world_cache.h"

namespace cp {

inline constexpr std::string_view kLayerGradedGround = "graded_ground";  // tile_data(): GradedGround; state(): GradingState
inline constexpr std::string_view kLayerStructures = "structures";        // tile_data(): MeshChunk (bridges, tunnels, retaining walls)

struct GradedBore {
    EdgeId edge;
    TunnelVolume volume;  // volume.road is 0 (index into a one-road list); everything else as tunnel_volumes()
};

struct GradedGround {
    TileKey tile;
    Vec3 origin;                           // south-west corner of the tile, z = 0
    int nx = 0, ny = 0;                    // texels per row / column (N + 1)
    double res = 0.5;                      // m per texel
    std::vector<float> height;             // nx * ny, row-major, texel (i, j) at origin + (i * res, j * res)
    std::vector<std::uint8_t> footprint;   // nx * ny
    std::vector<GradedBore> bores;
    // Bilinear height at a world point inside the tile (clamped to the tile). 0 for an empty tile.
    double sample(double x, double y) const;
};

bool same_content(const GradedGround& a, const GradedGround& b);

// Everything the layer needs from the host. `natural` is required and must outlive the cache (the shared_ptr keeps it).
struct GroundLayerConfig {
    std::shared_ptr<const Heightfield> natural;  // the natural terrain (never modified by roads)
    std::optional<GradingParams> grading;        // default: GradingParams::from_rules(region.grading)
    double res = 0.5;                            // m per texel
    int block_cells = 128;                       // recompute unit in texels; must divide tile_size / res
    bool structures = true;                      // also register the "structures" layer
    std::optional<StructureParams> structure;    // default: structure_params_for(region)
    double water_below = -1e30;                  // natural ground below this is water (bridge piers in water are flagged)
    // Structure dependency margin (m): a bridge / wall owner is rebuilt when an edge within this distance of its
    // footprint changes (roads under a bridge, junction nodes, neighbouring bridges' piers, wall exclusion discs).
    double structure_neighbour_margin = 60.0;
};

// Smoothing halo in metres for a grading parameter set at texel size res.
double grading_halo_m(const GradingParams& p, double res);

// What downstream layers (and tests) can read from the graded layer. Valid until the next update, cache thread only.
struct GradingState {
    std::shared_ptr<const GradedGround> tile(TileKey t) const;
    // Final sampled road of an edge after prepare_grading_roads (walls, medians), or null (no such road).
    const SampledRoad* sampled(EdgeId e) const;
    const GradingParams* params = nullptr;
    GroundFn natural;
    double tile_size = 256;
    double res = 0.5;
    double halo_m = 0;
    // What the last run did.
    bool everything = false;                // rebuilt from scratch
    std::set<EdgeId> cluster;               // roads re-prepared in the last update() (edited roads + their cluster)
    std::set<EdgeId> removed;               // roads gone in the last update()
    std::vector<Box2> influence_dirty;      // old + new influence boxes of cluster and removed roads (before the halo)
    std::vector<Box2> changed_rects;        // blocks whose content really changed in the last update (world rectangles)
    // Cost of the last run (wall clock, ms; for budgets and tests).
    struct Stats {
        double prepare_ms = 0;        // sampling, classification, cluster closure, prepare_grading_roads, neighbour lists
        double tiles_ms = 0;          // grading of the dirty blocks and assembly of the tiles
        std::size_t cluster_roads = 0;
        std::size_t blocks_graded = 0;   // blocks run through grade_tile_smooth_into
        std::size_t blocks_natural = 0;  // dirty blocks with no road in reach (natural ground copied)
    } stats;
    // Wiring (set by the layer).
    const TileStore<GradedGround>* store = nullptr;
    std::map<EdgeId, SampledRoad> roads;    // final sampled roads (after prepare_grading_roads), by edge
};

// Factory (the structures layer: structure_layer.h). Returns null (and fills *error) when the configuration is invalid
// for this tile size (res must divide the tile, block_cells must divide tile_size / res, natural must be set).
std::unique_ptr<WorldLayer> make_graded_ground_layer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size,
                                                     std::string* error = nullptr);

// A GroundSampler over the layer's tiles (graded where a tile exists, natural elsewhere), for structure builders and
// tests. The state pointer must stay valid.
class LayerGround final : public GroundSampler {
public:
    LayerGround(const GradingState& state, std::shared_ptr<const Heightfield> natural, double water_below = -1e30)
        : st_(&state), hf_(std::move(natural)), water_below_(water_below) {}
    double height(double x, double y) const override;
    double natural_height(double x, double y) const override { return hf_->height(x, y); }
    bool is_water(double x, double y) const override { return hf_->height(x, y) < water_below_; }

private:
    const GradingState* st_;
    std::shared_ptr<const Heightfield> hf_;
    double water_below_;
    mutable TileKey last_{INT64_MIN, INT64_MIN};
    mutable std::shared_ptr<const GradedGround> last_tile_;
};

}  // namespace cp
