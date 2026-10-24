#pragma once
// The terrain a game draws where roads are, step 2: imprinting the RENDERED road surface into the graded ground.
//
// cp/grading.h turns natural ground plus road centrelines into one graded ground (formation, cuts, fills, verges, batters).
// That ground follows an idealised road profile. The renderer draws the road from the mesh builders (render_mesh.h): crossfall,
// kerb upstands and junction blends differ from the profile by centimetres (junctions: decimetres), and a terrain mesh with a
// 1 m grid cannot follow a 15 cm kerb step. So the engine imprints the drawn surface into the graded grid:
//
//   * a vertex under ASPHALT takes the height of the (lowest covering) asphalt triangle minus formation_drop: the terrain is exactly
//     that far below the carriageway;
//   * a vertex under another road surface (footway, kerb top, island) takes that surface's height minus the drop, but never above
//     the asphalt beside it by more than rise_slope per metre beyond ceiling_slack (a 1 m mesh cannot follow a 15 cm kerb step:
//     without this the terrain would rise through the asphalt next to the kerb, or leave a step at the footway's outer edge);
//   * outside every road surface the same target (the height at the nearest surface point) fades out over `blend` metres
//     (smoothstep on the plan distance), so the imprinted ground meets the graded ground without a step: beyond blend the grid is
//     exactly the graded ground, and the verge, cut slopes and batters sim_core's grading made are never overwritten;
//   * where the surface and the graded ground are further apart than max_step (a bridge deck far above the ground, a tunnel far
//     below it) the vertex keeps the graded ground (the structure, not the earthworks, carries the road); between max_step / 2 and
//     max_step the correction falls back at the slope the gap rises (a tent), so there is no step at the threshold (the terrain never changes faster than the
//     gap between the surface and the graded ground does).
//
// Every vertex depends only on its own position and the surfaces near it, so a grid cut into tiles imprints identically to one
// big grid (same rule as grade_tile_smooth_into).
//
// The terrain mesh the renderer draws splits each cell A(i,j) B(i+1,j) C(i+1,j+1) / A C D(i,j+1) (triangulated_height below is
// that surface): the one definition shared by the engine side's terrain mesher, picking and the playtest's ground queries.
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include "cp/heightfield.h"
#include "cp/region_pack.h"
#include "cp/render_mesh.h"
#include "cp/vec.h"
#include "cp/world_cache.h"

namespace cp {

// Heights on a regular grid; vertex (a, b) is at (x0 + a * res, y0 + b * res), row-major (b * nx + a).
struct HeightGrid {
    double x0 = 0, y0 = 0, res = 1.0;
    int nx = 0, ny = 0;
    std::vector<float> h;

    HeightGrid() = default;
    HeightGrid(double x0_, double y0_, double res_, int nx_, int ny_, float fill = 0.0f)
        : x0(x0_), y0(y0_), res(res_), nx(nx_), ny(ny_), h(static_cast<std::size_t>(nx_) * static_cast<std::size_t>(ny_), fill) {}
    std::size_t index(int a, int b) const { return static_cast<std::size_t>(b) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(a); }
    float at(int a, int b) const { return h[index(a, b)]; }
    float& at(int a, int b) { return h[index(a, b)]; }
    double x(int a) const { return x0 + a * res; }
    double y(int b) const { return y0 + b * res; }
};

// Height of the cell triangle containing the fractional position (fx, fy) in [0, 1]^2 of a cell with corner heights
// h00 (i,j), h10 (i+1,j), h11 (i+1,j+1), h01 (i,j+1), split A B C / A C D (A = h00, C = h11).
double triangulated_height(double h00, double h10, double h11, double h01, double fx, double fy);
// The mesh surface of a grid / of a heightfield at (x, y) (clamped to the extent). Same split as the terrain mesher.
double triangulated_height(const HeightGrid& g, double x, double y);
double triangulated_height(const Heightfield& hf, double x, double y);

struct ImprintParams {
    double formation_drop = 0.03;  // m, terrain below the asphalt surface (the game draws the asphalt itself: no 15 cm gap at its edge)
    double blend = 4.0;            // m, beyond the road surfaces the imprint fades out over this plan distance (smoothstep)
    double ceiling_slack = 1.0;    // m, terrain within this plan distance of asphalt is never above the asphalt (a 1 m mesh cell touching its edge)...
    // THE RULE for the ramp the imprint adds beside a road: no steeper than the region's own verge (data/regions/<region>/region.json
    // "render"): the ceiling rises at the verge crossfall (UK 0.05: 5 cm per metre) and the correction it asks for is never more than one
    // kerb upstands (UK 0.125 m: the largest step between the carriageway and the ground beside it). Measured on flat, cross-slope, slope
    // and junction scenes (tests/test_ground_imprint.cpp): the added gradient is 1.128 x the verge crossfall in every scene. ImprintParams::from_rules
    // takes both from a RegionPack; the defaults below are the UK values and a doctest keeps them equal to the pack.
    double rise_slope = 0.05;      // ...and beyond it may rise at most this much per metre (under kerb and footway)
    double max_ceiling_correction = 0.125; // m, outside the surfaces the ceiling never pulls the ground down by more than this (camber + kerb upstand)
    double max_step = 1.0;         // m, surface further than this from the graded ground: a structure, keep the graded ground

    // rise_slope = the verge crossfall, max_ceiling_correction = one kerb upstand (see above).
    static ImprintParams from_rules(const RenderRules& render) {
        ImprintParams p;
        p.rise_slope = render.verge_crossfall;
        p.max_ceiling_correction = render.kerb_upstand;
        return p;
    }
};

// One road surface mesh (a surface class of a chunk) to imprint. `origin` is added to the buffer's positions.
struct ImprintSurface {
    Vec3 origin;
    const MeshBuffers* mesh = nullptr;
    bool asphalt = false;
};

// Imprints the surfaces into `grid` (see the file header). Vertical faces (kerb sides) have no plan area and are skipped.
void imprint_road_surfaces(HeightGrid& grid, const std::vector<ImprintSurface>& surfaces, const ImprintParams& p = {});

// The road surfaces of the cache that can reach the grid (asphalt = surface class "asphalt"), imprinted. The chunks are held
// by the caller's shared_ptrs for the duration of the call only.
void imprint_road_surfaces(HeightGrid& grid, const WorldCache& cache, const ImprintParams& p = {});

// The same in two steps, so the second can run on another thread: ImprintSources holds the cache's immutable chunks the grid can reach
// (shared_ptrs keep them alive however the cache moves on), imprint_road_surfaces(grid, sources) reads nothing else.
struct ImprintSources {
    std::vector<std::shared_ptr<const MeshChunk>> held;
    std::vector<ImprintSurface> surfaces;   // point into `held`
};
ImprintSources collect_imprint_surfaces(const HeightGrid& grid, const WorldCache& cache, const ImprintParams& p = {});
// The same from any lookup of the world cache's road-surface chunks (what a worker thread that keeps its own snapshot of them uses); `tile` is the cache's tile size.
ImprintSources collect_imprint_surfaces(const HeightGrid& grid, double tile, const std::function<std::shared_ptr<const MeshChunk>(TileKey)>& road_mesh, const ImprintParams& p = {});
void imprint_road_surfaces(HeightGrid& grid, const ImprintSources& sources, const ImprintParams& p = {});
// The same for the vertices a0..a1 x b0..b1 only (inclusive), reading the graded ground from `graded` (same extent as grid) instead of from grid
// itself: every other vertex of `grid` is left as it is. Because the imprint is a function of the vertex position, the graded ground near it and the
// surfaces near it, the vertices inside the region come out exactly as in a whole-grid imprint of `graded`.
void imprint_road_surfaces_region(HeightGrid& grid, const HeightGrid& graded, const ImprintSources& sources, const ImprintParams& p, int a0, int a1, int b0, int b1);

}  // namespace cp
