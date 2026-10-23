#pragma once
// The ground the game draws: natural terrain replaced, tile by tile, by sim_core's graded ground with the rendered road surface
// imprinted into it (cp/grading.h, cp/ground_imprint.h). The engine side only turns the tiles into meshes.
//
// Tiles are `tile_cells` x `tile_cells` cells of the natural heightfield (the terrain mesh tiling) and graded at `mesh_res` metres
// (1 m: whole-metre cells only; texels are mesh_res / 2). A graded tile has the extent of its natural tile and a one-vertex halo
// (so normals join across tiles). Tiles no road reaches stay natural (not stored).
//
// Incremental: update() takes the ChangeList of WorldCache::update() and
//   * resamples and classifies ONLY the edges the change list names (no re-sampling of the whole graph),
//   * remembers each road's FOOTPRINT as the tiles its sampled centreline reaches (not its bounding box),
//   * regrades only the tiles the footprints of the changed roads (old and new), of the roads they interact with (transitive
//     overlap of grading boxes: walls, medians and shared structures depend on neighbours) and of changed junction nodes reach,
//   * grades blocks of a tile only where a road's coarse segment boxes reach (not the whole tile),
//   * keeps the prepared roads of an interacting cluster between edits, and
//   * reports a tile only when its heights really changed.
// The result equals a from-scratch build (tests/test_graded_ground.cpp).
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "cp/grading.h"
#include "cp/ground_imprint.h"
#include "cp/heightfield.h"
#include "cp/road_graph.h"
#include "cp/tile_key.h"
#include "cp/world_cache.h"

namespace cp {

struct GradedGroundParams {
    int tile_cells = 64;       // heightfield cells per tile side
    double mesh_res = 1.0;     // m between graded vertices (texels are half of it); the heightfield cell must be a whole number of these
    int block_verts = 64;      // vertices graded per call (at half-metre texels: 129 x 129 plus the smoothing halo)
    int threads = 0;           // worker threads for grading and imprinting (0: up to 6, hardware permitting; 1: all on the calling thread)
    bool imprint = true;       // imprint the rendered road surface (false: the pure graded ground, for tests)
    ImprintParams imprint_params;
};

struct GroundTile {
    TileKey key;               // tile (i, j) of the heightfield's tile grid
    double x0 = 0, y0 = 0;     // south-west corner of the tile proper (sim metres)
    int nx = 0, ny = 0;        // mesh cells per side
    HeightGrid grid;           // (nx + 3) x (ny + 3) vertices with a one-vertex halo: vertex (a, b) is at (x0 + (a - 1) * res, y0 + (b - 1) * res)
    // Height of mesh vertex (a, b), a in [-1, nx + 1], b in [-1, ny + 1].
    double vertex(int a, int b) const { return static_cast<double>(grid.at(a + 1, b + 1)); }
};

struct GradedGroundUpdate {
    std::vector<TileKey> rebuilt;   // tiles whose graded heights changed (graded again or newly graded)
    std::vector<TileKey> restored;  // tiles that went back to the natural terrain
    int roads_resampled = 0;
    int tiles_graded = 0;           // tiles graded in this update (some may come out unchanged)
    double ms_total = 0, ms_sample = 0, ms_prepare = 0, ms_grade = 0, ms_imprint = 0;
};

class GradedGround {
public:
    GradedGround(const Heightfield& terrain, const RoadGraph& graph, GradedGroundParams params = {});

    // False when the tile grid cannot be graded at mesh_res (cell size not a whole number of them) or the graph has no region pack.
    bool enabled() const { return enabled_; }

    // Brings the ground up to date after WorldCache::update() returned `changes` (the cache is already updated). The first call
    // grades everything the graph reaches.
    GradedGroundUpdate update(const WorldCache& cache, const ChangeList& changes);

    const std::map<TileKey, GroundTile>& tiles() const { return tiles_; }
    const GroundTile* tile(TileKey key) const;
    std::size_t num_tiles() const { return tiles_.size(); }

    // The ground height the renderer shows at (x, y): the graded mesh where a tile is graded, else the natural mesh
    // (triangulated_height, the same triangle split).
    double height(double x, double y) const;
    bool graded(double x, double y) const;
    // The natural terrain mesh height (what is drawn where no road reaches).
    double natural_height(double x, double y) const { return triangulated_height(hf_, x, y); }

    // Tile geometry on the heightfield's tile grid; false when (i, j) is outside the heightfield.
    bool tile_extent(int i, int j, double& x0, double& y0, int& nx, int& ny) const;
    int tile_cells() const { return params_.tile_cells; }
    const GradedGroundParams& params() const { return params_; }

private:
    struct Rec {
        SampledRoad road;               // sampled and classified (Authored structures)
        Box2 box;                       // road_box: where its earthworks can reach
        std::vector<TileKey> footprint; // tiles its samples reach (box margin + smoothing halo)
        std::uint64_t stamp = 0;        // changes whenever the road is resampled
    };
    struct Prepared {
        std::vector<SampledRoad> roads;     // the cluster's roads after prepare (walls with neighbours, medians)
        std::vector<GradingRoad> graded;    // prepared roads (those with at least two samples)
        std::uint64_t last_used = 0;
    };
    using ClusterKey = std::vector<std::pair<std::uint64_t, std::uint64_t>>;  // (edge id, stamp), sorted

    bool resample(const Edge& e, Rec& out);
    void footprint_of(const Rec& r, std::vector<TileKey>& out) const;
    struct Block { int a0, a1, b0, b1; };
    struct Job {
        GroundTile tile;
        std::vector<GradingRoad> roads;
        std::vector<Block> blocks;
    };
    void make_job(const TileKey& key, GradedGroundUpdate& stat, Job& job);
    void grade_block(Job& job, const Block& blk, GradeWorkspace& ws, std::vector<float>& scratch) const;
    std::size_t thread_count() const;
    void run_parallel(std::size_t n, const std::function<void(std::size_t, std::size_t)>& fn) const;
    const Prepared& prepared_cluster(const std::vector<EdgeId>& members, GradedGroundUpdate& stat);
    void build_clusters();

    const Heightfield& hf_;
    const RoadGraph& graph_;
    GradedGroundParams params_;
    GradingParams gp_;
    GroundFn natural_;
    bool enabled_ = false;
    bool initialised_ = false;
    std::uint64_t stamp_ = 0, update_no_ = 0;
    std::map<EdgeId, Rec> recs_;
    std::map<NodeId, Vec2> node_pos_;
    std::map<TileKey, int> refs_;               // tile -> number of road footprints reaching it
    std::map<TileKey, GroundTile> tiles_;
    std::map<ClusterKey, Prepared> prep_;
    // cluster membership for the current update
    std::map<EdgeId, int> cluster_of_;
    std::vector<std::vector<EdgeId>> clusters_;
    std::vector<GradeWorkspace> ws_pool_;
};

}  // namespace cp
