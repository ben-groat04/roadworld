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
//   * regrades only the tiles that can have changed: the footprints of the changed roads (old and new), the tiles near the stations
//     whose PREPARED form really changed in a neighbouring road (compared field by field, so a road's far end is regraded only if the
//     edit changed it), and the tiles the world cache's rebuilt road-surface chunks reach (the imprint),
//   * grades blocks of a tile only where a road's coarse segment boxes reach (not the whole tile),
//   * keeps every road's PREPARED form between edits and re-prepares only the roads an edit can change, and
//   * reports a tile only when its heights really changed.
// The cost of an edit follows the edit's neighbourhood, never the size of the network:
//   * a spatial index (a grid of cells to the roads whose grading box reaches them) answers "which boxes overlap this box";
//   * what prepare_grading_roads (cp/grading.h) computes for a road depends on the GEOMETRY of its direct neighbours (walls, medians:
//     the roads whose boxes overlap its own) and, only for samples that leave their earthworks to a neighbour's shared structure
//     (RoadSample::sL / sR: rare), on the final walls of those neighbours, which depend on their direct neighbours' geometry. So a
//     changed road dirties its direct neighbours, plus the roads two hops away that have such shared-structure samples; each batch is
//     prepared with its direct neighbours as geometry-only context (prepare's `active` mask). Everything else keeps its prepared form.
// The result equals a from-scratch build (tests/test_graded_ground.cpp).
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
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
    // Which roads can read one another is decided on boxes of runs of 16 samples (true) or on the whole bounding box of a road (false, the
    // old rule, kept for the equality test): a long diagonal road no longer drags every road inside its bounding box into an edit.
    bool chunked_neighbours = true;
    bool imprint_from_region = true;   // take the imprint's ramp limits from the region pack (ImprintParams::from_rules) instead of imprint_params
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

// What the executing half remembers of a tile it graded (bounded: the most recent tiles): the grid before the imprint and the final one.
// A later regrade of the tile grades only the blocks an edit can have changed, takes the others from here and imprints only around them.
struct TileCache {
    HeightGrid graded, final_;
};

struct GradedGroundUpdate {
    std::vector<TileKey> rebuilt;   // tiles whose graded heights changed (graded again or newly graded)
    std::vector<TileKey> restored;  // tiles that went back to the natural terrain
    int roads_resampled = 0;
    int roads_unchanged = 0;   // edges the cache reported whose stations were the same as before: skipped
    int roads_reprepared = 0;       // roads whose prepared form was recomputed (the changed roads' two-hop neighbourhood)
    int roads_in_prepare = 0;       // roads handed to prepare_grading_roads, context included (what the prepare cost follows)
    int tiles_graded = 0;           // tiles graded in this update (some may come out unchanged)
    // Re-prepare cost (m2fix5c): per-sample wall classifications computed vs taken from the road's memory, over the roads that were prepared.
    // The count a doctest pins as bounded: it follows the edit's reach, not the length of the roads it touches.
    long samples_planned = 0, samples_reused = 0;
    // Regrade cost (m2fix5c): blocks of the graded tiles that were graded again vs copied from the tile's previous result.
    int blocks_graded = 0, blocks_copied = 0;
    double ms_total = 0, ms_sample = 0, ms_prepare = 0, ms_plan = 0, ms_grade = 0, ms_imprint = 0;   // ms_plan: sample + prepare + choosing and copying the tiles (executor)
};

// One regrade, in two halves. plan_update (the thread that owns the graph and the cache) captures what changed: copies of the dirty
// edges, the road-surface chunks the cache rebuilt (shared, immutable) and the plan's place in the order. execute (one worker thread,
// plans one at a time in seq order) does everything else: resamples the roads, re-prepares their neighbourhood, picks the tiles to
// regrade, grades and imprints them. The owner then publishes the finished plan and applies its tiles (apply_job / apply_restore).
struct GradingPlan {
    struct Block { int a0, a1, b0, b1; bool copy = false; };   // copy: no edit reaches it, take it from the tile's previous result
    struct Job {
        GroundTile tile;                      // the grid is filled by execute()
        std::vector<GradingRoad> roads;
        std::vector<Block> blocks;
        ImprintSources sources;               // the road surfaces the imprint reads
        std::shared_ptr<const TileCache> prev;   // the tile as the executor last graded it (null: grade every block)
        HeightGrid graded;                    // filled by execute(): the grid before the imprint (what the tile cache keeps)
        int ra0 = 0, ra1 = -1, rb0 = 0, rb1 = -1;   // with prev: the vertices the imprint recomputes (the dirty blocks and a ring around them)
    };
    struct EdgeIn {
        EdgeId id;
        bool present = false;                 // false: the edge no longer exists
        Edge edge;                            // a copy of the edge as it was when the plan was made
    };
    std::uint64_t seq = 0;                    // plans execute and are applied in seq order; a tile a later plan also touches is taken from that plan
    // ---- captured by plan_update ----
    bool all = false;                         // grade everything the edges below reach (the first plan; a change list that says "everything")
    std::vector<EdgeIn> edges;                // the dirty edges (all = true: every edge of the graph)
    std::vector<TileKey> mesh_tiles;          // tiles of the road-mesh layer that changed: the ground under and around them is regraded (the imprint)
    bool mesh_reset = false;                  // the mesh list below replaces the executor's whole copy of the road surfaces
    std::vector<std::pair<TileKey, std::shared_ptr<const MeshChunk>>> mesh;   // road-surface chunks that changed (null: removed)
    double mesh_tile_size = 256.0;
    // ---- filled by execute ----
    std::vector<Job> jobs;
    std::vector<TileKey> restores;            // tiles no road reaches any more: back to the natural terrain when applied
    GradedGroundUpdate stat;                  // resampled, prepared, ms_sample, ms_prepare, ms_grade, ms_imprint
    int threads = 1;
    bool empty() const { return jobs.empty() && restores.empty(); }
};

class GradedGround {
public:
    GradedGround(const Heightfield& terrain, const RoadGraph& graph, GradedGroundParams params = {});

    // False when the tile grid cannot be graded at mesh_res (cell size not a whole number of them) or the graph has no region pack.
    bool enabled() const { return enabled_; }

    // Brings the ground up to date after WorldCache::update() returned `changes` (the cache is already updated). The first call
    // grades everything the graph reaches. Synchronous: plan_update + execute + apply of everything.
    GradedGroundUpdate update(const WorldCache& cache, const ChangeList& changes);

    // The same in steps, so the heavy part runs off the game thread:
    //  1. plan_update (the thread that owns the graph and the cache): copies what changed. Cost follows the number of dirty edges and
    //     rebuilt road-surface tiles, nothing else.
    //  2. execute (one thread at a time, plans in seq order; may run while the owner calls plan_update, height() and the other queries):
    //     resamples and prepares the roads (the state of every road is owned by this half), grades and imprints the tiles.
    //  3. publish, then apply_job / apply_restore (the owner): publish records which tiles the executed plan took (a later plan that
    //     also grades a tile supersedes an earlier plan's result for it); apply puts a finished tile in place, in plan order (height(),
    //     pick and the renderer see it from then on). Returns false for a tile a published later plan has taken over (nothing is
    //     changed) or whose heights did not change. A plan that was not published applies everything it holds.
    // execute reads the region pack through the graph (set before the first plan), never the graph's edges or the cache.
    std::shared_ptr<GradingPlan> plan_update(const WorldCache& cache, const ChangeList& changes);
    void execute(GradingPlan& plan);
    void publish(const GradingPlan& plan);
    bool apply_job(GradingPlan& plan, std::size_t job, GradedGroundUpdate& out);
    bool apply_restore(GradingPlan& plan, std::size_t restore, GradedGroundUpdate& out);

    const std::map<TileKey, GroundTile>& tiles() const { return tiles_; }
    const GroundTile* tile(TileKey key) const;
    std::size_t num_tiles() const { return tiles_.size(); }

    // The ground height the renderer shows at (x, y): the graded mesh where a tile is graded, else the natural mesh
    // (triangulated_height, the same triangle split).
    double height(double x, double y) const;
    bool graded(double x, double y) const;
    // Rise over run of the ground the renderer shows at (x, y): the gradient magnitude by central differences of height() over 3 m (the
    // definition TestWorld::slope uses on the natural ground), so the HUD's slope describes the surface under the cursor, not the natural hill.
    double slope(double x, double y) const;
    // The natural terrain mesh height (what is drawn where no road reaches).
    double natural_height(double x, double y) const { return triangulated_height(hf_, x, y); }

    // Tile geometry on the heightfield's tile grid; false when (i, j) is outside the heightfield.
    bool tile_extent(int i, int j, double& x0, double& y0, int& nx, int& ny) const;
    int tile_cells() const { return params_.tile_cells; }
    const GradedGroundParams& params() const { return params_; }
    void set_threads(int n) { params_.threads = n; }   // worker threads from the next update on (see GradedGroundParams::threads)

private:
    struct Rec {
        SampledRoad road;               // sampled and classified (Authored structures)
        Box2 box;                       // road_box: where its earthworks can reach
        std::vector<Box2> chunks;       // road_chunk_boxes (or {box}): the same reach per run of samples; what the spatial index holds
        std::vector<TileKey> footprint; // tiles its samples reach (box margin + smoothing halo)
        GradingRoad graded;             // prepared with its neighbours (walls, medians, shared structures); nbr is filled per tile job
        double margin = 0;              // how far beyond its samples its earthworks and the smoothing reach (footprint margin)
        bool prepared = false;
        bool has_sup = false;           // some sample leaves its earthworks to a neighbour's shared structure (depends on two hops)
        std::unique_ptr<WallMemo> memo; // the per-sample wall answers of the last prepare; samples near a changed box are forgotten (plan_tiles)
    };

    bool resample(const Edge& e, Rec& out);
    void footprint_of(Rec& r, std::vector<TileKey>& out) const;
    using Block = GradingPlan::Block;
    using Job = GradingPlan::Job;
    // What an edit can have changed in a tile: boxes (sim metres, already grown by the smoothing halo) or the whole tile.
    struct TileDirty {
        bool whole = false;
        std::vector<Box2> boxes;
    };
    using DirtyMap = std::map<TileKey, TileDirty>;
    void make_job(const TileKey& key, const GradingPlan& plan, Job& job, const TileDirty& dirty);
    // The executing half of a plan: applies its edits to the road state, re-prepares what they reach and picks the tiles to grade.
    void plan_tiles(GradingPlan& plan);
    void grade_block(Job& job, const Block& blk, GradeWorkspace& ws, std::vector<float>& scratch) const;
    std::size_t thread_count() const;
    static void run_parallel(std::size_t threads, std::size_t n, const std::function<void(std::size_t, std::size_t)>& fn);
    // Spatial index: grid cells of kIndexCellM to the roads whose box reaches them.
    void index_add(EdgeId id, const std::vector<Box2>& chunks);
    void index_remove(EdgeId id, const std::vector<Box2>& chunks);
    void query_road(EdgeId id, double margin, std::set<EdgeId>& out) const;   // roads with a chunk near a chunk of `id`
    // Adds the roads whose box overlaps `box` grown by `margin` to `out`.
    void query_boxes(const Box2& box, double margin, std::set<EdgeId>& out) const;
    // Prepares `members` (all in recs_) with everything within two overlap hops of them as context.
    // Marks the tiles whose ground can change because a road's prepared form went from `old` (null: first time) to its current one.
    void mark_prepared_change(const Rec& r, const GradingRoad* old, DirtyMap& dirty_tiles) const;
    void mark_box_tiles(const Box2& box, DirtyMap& dirty_tiles) const;
    void mark_tile_whole(const TileKey& key, DirtyMap& dirty_tiles) const;
    void prepare_batch(const std::vector<EdgeId>& members, GradedGroundUpdate& stat, DirtyMap& dirty_tiles);

    const Heightfield& hf_;
    const RoadGraph& graph_;
    GradedGroundParams params_;
    GradingParams gp_;
    GroundFn natural_;
    bool enabled_ = false;
    bool initialised_ = false;                  // owner thread: the first plan covers everything
    int exec_threads_ = 1;                      // executor: threads the plan being executed may use
    std::uint64_t update_no_ = 0, plan_seq_ = 0;
    std::map<EdgeId, Rec> recs_;
    std::map<TileKey, int> refs_;               // tile -> number of road footprints reaching it
    std::map<TileKey, GroundTile> tiles_;
    std::map<TileKey, std::uint64_t> tile_seq_;   // owner thread: tile -> the latest published plan that regrades or restores it
    std::map<TileKey, std::shared_ptr<const MeshChunk>> mesh_;   // executor: the world cache's road-surface chunks as of the last executed plan
    std::map<TileKey, std::vector<EdgeId>> index_;
    std::vector<GradeWorkspace> ws_pool_;
    std::map<TileKey, std::shared_ptr<const TileCache>> tcache_;   // executor: the last result per tile (see TileCache); bounded by kTileCacheMax
    std::map<TileKey, std::uint64_t> tcache_use_;
    std::uint64_t tcache_clock_ = 0;
};

}  // namespace cp
