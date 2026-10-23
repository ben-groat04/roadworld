#pragma once
// ONE graded ground surface for the whole road network (docs/planning-log.md, "Elevation and
// terrain"). Roads never modify the natural terrain: a pure, tile-based function turns natural
// heights plus the roads' sampled centrelines into graded heights on a fine grid (0.5 m), which the
// renderer draws as a height-texture clipmap. Retaining walls, bridges and tunnel portals are the
// only meshes; every ground step is hidden inside one of them.
//
// Round 10 rewrite (docs/research/earthworks-method-review.md): PLAN FIRST.
//   1. roads = sample_graph_for_grading(graph, params)
//   2. classify_road(road, ground, params, mode)       structure stations (bridge / tunnel), from authored spans or
//                                                       from "no slope, wall or rock face can daylight here"
//   3. prepare_grading_roads(roads, ground, params)    the plan: one SidePlan per station per side (Slope, WallSlope,
//                                                       RockFace, Structure, Supported, Median, Refuse), regularised along
//                                                       the road on plan values, resolved between roads in plan space;
//                                                       then ONE section polyline per station per side (the ribbon). A free end
//                                                       carries its last section past the end plane under a decay window
//   4. grade_tile_into(prepared, params, tile, natural, out)   the ground raster, read from the ribbons
//   5. wall_runs(road) / surface_runs / tunnel_volumes         the wall meshes, rock flags and bores, read from the same plan
// The ground outside a ribbon's last point is bit-identical to the natural ground, and every texel is a pure function of
// its own position, so the result does not depend on how the world is cut into tiles.
// `ground(x, y)` is the natural ground height (e.g. ground_fn(heightfield)); world coordinates are doubles, texel heights floats.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "cp/heightfield.h"
#include "cp/region_pack.h"
#include "cp/tile_key.h"
#include "cp/road_graph.h"
#include "cp/vec.h"

namespace cp {

// Tunnel bore (all metres). Inner clear profile: vertical side walls from the road level up to
// clear_height (the springline), then a circular arch rising rise_k * half-width to the crown.
// The excavation (terrain discard) profile is the inner one offset by lining + margin.
struct TunnelParams {
    double lining = 0.6;
    double margin = 0.15;
    double floor_depth = 1.2;   // flat floor of the bore below the road level
    double rise_k = 0.2;        // arch rise as a fraction of the half-width
    double clear_height = 5.5;  // springline height above the road (GradingRules::tunnel_clear_height)
    double head_t = 2.0;        // headwall thickness: the one-texel ramp at a portal lies inside it
    int chunk = 16;             // segments per row of the packed tunnel table
};

// Every tunable of grading (region pack "grading" block; GradingParams::from_rules). "Samples" are the road's stations.
struct GradingParams {
    // ---- section geometry ----
    double formation_drop = 0.15;  // m, formation level below the road surface
    double batter = 2.0;           // horizontal : vertical of soil slopes
    double verge = 1.5;            // m, flat verge at formation level before the batter starts
    double wall_thickness = 1.5;   // m, solid retaining wall (lateral [0, thickness] beyond the footprint edge)
    double round_daylight = 2.0;   // m (horizontal), roll-over of slope tops / toes into natural ground
    double round_hinge = 1.0;      // m (horizontal), parabolic verge -> slope hinge
    double toe_ditch_depth = 0.4;  // m, ditch between verge and slope at the toe of a cutting (0 disables)
    double toe_ditch_width = 1.5;  // m
    // ---- which section ----
    double wall_start = 12.0;      // m, tallest soil slope (a taller one is a rock face / structure)
    double wall_max_height = 5.5;  // m, tallest single retaining wall (one per side, never stacked)
    double wall_min_height = 1.0;  // m, a wall run lower than this is a slope
    double wall_parapet = 1.0;     // m, the top of a fill wall (and of the shared wall above the lower road) stands this far above the road edge once the drop is drop_barrier_h or more: a solid parapet, the vehicle restraint on a drop
    double drop_barrier_h = 1.0;   // m of retained height from which a wall top is a full parapet (lower: a kerb-high edge growing to the parapet)
    double wall_end_rate = 0.3;    // m of wall height per m of road: a wall dies into the bank at this rate (photos 03, 46)
    double wall_cap = 12.0;        // m, tallest wall of all: a wing beside a structure, or the one shared wall between two roads
    double slope_max_ratio = 3.0;  // a slope is only used if its run <= ratio * (flat-ground run for the height it starts above / below the ground) + slack (no chasing a hillside)
    double slope_run_slack = 2.0;  // m
    double rock_cut_batter = 0.5;  // h per 1 v of an engineered rock-cut face
    double rock_face_max = 36.0;   // m, tallest rock face (one continuous face, no ledges: photos 04, 98, 100, 94; TDOT drawing 05: no intermediate benches); a taller cut is a tunnel
    double rock_catch_ratio = 0.5; // m of catchment (flat-ish strip at the rock toe) per m of face height (TDOT drawing 05: 6.4 m for a cut up to 12 m, 8.5 m at 18 to 21 m, 11 m at 24 to 36 m)
    double rock_catch_max = 11.0;  // m, widest catchment
    // ---- ends, structures ----
    double end_taper_batter = 4.0; // horizontal : vertical run-out beyond a free road end
    double end_len_max = 36.0;     // m, longest decay window past a free end (a tall rock face or cut dies out over at most this)
    double wing_max = 10.0;        // m, longest wing wall beside a portal / abutment
    double wing_ratio = 1.0;       // m of wing wall per m of retained height at the structure
    double wing_min_h = 0.3;       // m, no wing wall where the ground beside the structure is this close to formation
    double under_deck = 1.0;       // m, ground is cleared this far below the formation under a bridge deck
    double corridor_max = 60.0;    // m beyond the footprint edge: the plan never looks (or builds) farther
    // ---- sampling, structures (sample counts) ----
    double sample_step = 2.0;      // m, adapter centreline sampling step
    int structure_gap = 8;         // auto bridge / tunnel: gaps shorter than this are filled
    int structure_min_run = 8;     // auto tunnel: runs shorter than this are dropped
    double viaduct_end_land = 20.0; // m, a viaduct never reaches a free end: the last stretch of the road lands on the ground (walls up to wall_cap, then the end window)
    double viaduct_min_len = 60.0; // m, an auto bridge (viaduct) is only proposed for a stretch at least this long: a shorter one that a wall up to wall_cap can hold is a tall wall (two spans of max_pier_spacing are the least a viaduct is worth)
    // ---- portals ----
    double plane_over = 0.75;      // m, grading stops this far past a portal plane
    double plane_margin = 4.0;     // m, a portal's plane test covers segments within (road reach + this) of path length
    TunnelParams tunnel;

    static GradingParams from_rules(const GradingRules& rules);
};

// ---- the plan ----

enum class SectionType : std::uint8_t {
    None,       // not planned (structure station, no side)
    Slope,      // verge, batter, rolled over into the ground (cut: with a toe ditch)
    WallSlope,  // ONE retaining wall at the footprint edge; above it (cut) / below it (fill) a slope, or the natural ground when the wall reaches it
    RockFace,   // cut only: ledged engineered rock face (rock material)
    Structure,  // fill side of a bridge / viaduct station, or the open side of a half-tunnel: the ground carries on at its natural height
    Supported,  // the neighbouring road's shared wall holds this side: this road builds nothing here
    Median,     // faces a parallel opposite-direction road of the same dual type: flat ground between
    Refuse      // no slope, wall, rock face or structure fits: the road tool shows the warning
};

constexpr int kMaxSectionPoints = 40;

// One side of one station: the plan record (type and values) and its section polyline (the ribbon cross-section).
// Lateral e is measured from the footprint edge outwards; z is absolute. Points are (e, z), e increasing; the segment
// arriving at point i (from point i - 1) has class seg[i]: 0 ground, 1 wall solid, 2 rock face, 3 designed level ground (a median ramp: the ground IS the design), 4 plateau of a retained bench (raises the ground up to it, never cuts).
struct SidePlan {
    SectionType type = SectionType::None;
    bool cut = false;          // the natural ground beside the formation is higher (cut) / lower (fill)
    float h_raw = 0;           // retained height the ground here needs (before regularisation along the road)
    float wall_h = 0;          // retained wall height built (0: none); at most wall_max_height (wall_cap beside structures and shared walls)
    float wall_top = 0;        // absolute z of the retained ground at the wall (cut: top of the retained face, fill: road level)
    float wall_foot = 0;       // absolute z at the other face (cut: formation, fill: foot of the wall)
    bool wall_nat = false;     // the wall reaches the natural ground (nothing is regraded beyond it)
    bool shared = false;       // the one wall between two roads (this road owns it)
    float daylight_e = 0;      // lateral extent where the design surface meets the ground (the plan's reach)
    float e_end = 0;           // last point of the polyline: ground beyond it is untouched
    float height = 0;          // height of the section above (cut) / below (fill) the formation at the daylight
    std::uint8_t n = 0;
    float e[kMaxSectionPoints] = {};
    float z[kMaxSectionPoints] = {};
    std::uint8_t seg[kMaxSectionPoints] = {};
};

// ---- sampled roads ----

struct RoadSample {
    double s = 0;                 // arc length along the road
    double x = 0, y = 0, z = 0;   // centreline, road surface height
    double h = 0;                 // heading, rad CCW from +x
    bool br = false, tu = false;  // bridge / tunnel station
    bool portal = false;          // first or last station of a tunnel
    SidePlan pl[2];               // plan per side: [0] left (+normal), [1] right
};

// One road as plain data: the golden tests fill it directly, sample_graph_for_grading builds it
// from a RoadGraph. Input fields: s, x, y, z, h (and br / tu when classifying with Authored).
struct SampledRoad {
    std::string type_id;      // road type; medians pair roads of one dual type
    double half_width = 0;    // m, half the full cross-section (carriageway + kerbs + footways)
    bool dual = false;
    double median_gap = 0;    // m, dual types only
    std::vector<RoadSample> samples;
    std::vector<int> portals;  // filled by classify_road: indices of portal stations
    int refused = 0;           // stations whose plan is Refuse (no section fits): the road tool shows warning_text()
    double end_len[2] = {0, 0};  // free end before the first [0] / after the last [1] station: length of the decay window past the end plane (filled by prepare_grading_roads; 0: no free end)
};

using GroundFn = std::function<double(double, double)>;  // natural ground height at (x, y)

// Structure from the authored spans (Authored: br / tu already set on the samples, e.g. from
// the graph's StructureSpans) or decided from the plan (Auto: no slope, wall or rock face can daylight here).
enum class StructureMode { Auto, Authored };

struct StructureRange {
    int first = 0, last = 0;  // inclusive sample indices
    StructureKind kind = StructureKind::Bridge;
};

// Where the Auto rule says a bridge or tunnel is required. Pure query; classify_road(Auto) uses the same rule.
std::vector<StructureRange> required_structures(const SampledRoad& road, const GroundFn& ground, const GradingParams& p);

// Stretches (inclusive sample ranges) where no structure fits either (the road tool refuses the placement with a warning).
std::vector<StructureRange> refused_stretches(const SampledRoad& road, const GroundFn& ground, const GradingParams& p);

// Fills br / tu / portal and road.portals (structure flags only).
void classify_structures(SampledRoad& road, const GroundFn& ground, const GradingParams& p, StructureMode mode);

// Structure flags only (no plan is stored: prepare_grading_roads makes the plan with the neighbouring roads in place).
void classify_road(SampledRoad& road, const GroundFn& ground, const GradingParams& p, StructureMode mode);

// ---- prepared roads for grade_tile ----

struct Box2 {
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

// One station of the ribbon: its position and the two sections.
struct RibbonStation {
    double x = 0, y = 0, zf = 0;   // centreline, formation level
    double hw = 0;                 // half width of the footprint / platform
    bool br = false, tu = false;
    SidePlan side[2];
};

struct PortalPlane {
    int k0 = 0, k1 = 0;       // segments [k0, k1) the plane cuts
    double x = 0, y = 0;      // plane point
    double nx = 0, ny = 0;    // unit normal pointing into the tunnel
};

// A road's ribbon: stations in order along the road, run-out stations first / last, stitched into strips per side.
struct GradingRoad {
    double half_width = 0;
    double reach = 0;                      // m from the centreline at which the ribbon may still change ground (the plan's reach)
    double end_len[2] = {0, 0};            // free end of the first [0] / last [1] station: the earthworks of the end station carry on straight past the end plane and decay to the natural ground over this length (0: no free end: a structure or a junction side)
    Box2 bbox;                             // ribbon extent
    Box2 core;                             // the real samples grown by the half width: the footprint
    std::vector<RibbonStation> stations;
    std::vector<PortalPlane> planes;
    std::vector<int> nbr;                  // indices of the other prepared roads whose boxes overlap
};

// Makes the plan of every road with its neighbours in place (written back into each road's samples), then packs the ribbons.
// Roads with fewer than two samples are skipped.
std::vector<GradingRoad> prepare_grading_roads(std::vector<SampledRoad>& roads, const GroundFn& ground,
                                               const GradingParams& p);

// Bounding box of a road's ribbon (samples grown by corridor_max).
Box2 road_box(const SampledRoad& road, const GradingParams& p);

// ---- tiles ----

// A tile of nx * ny texels; texel (i, j) is at (x0 + i * res, y0 + j * res), row-major.
struct TileSpec {
    double x0 = 0, y0 = 0;
    int nx = 0, ny = 0;
    double res = 0.5;
};

// Tile `key` of cells x cells texels on the global grid of resolution res (texel (i, j) of the
// world is at (i * res, j * res)), so 20 km+ maps are addressed by integer keys.
inline TileSpec tile_spec(TileKey key, int cells = 128, double res = 0.5) {
    return {static_cast<double>(key.i) * cells * res, static_cast<double>(key.j) * cells * res, cells, cells, res};
}

struct GradedTile {
    std::vector<float> height;            // graded ground height per texel
    std::vector<std::uint8_t> footprint;  // 1 under a road, a run-out platform's road-side verge or a wall solid; 2 rock face
};

// Natural heights of a tile (bilinear from the heightfield / from any ground function).
std::vector<float> sample_natural_tile(const Heightfield& hf, const TileSpec& t);
std::vector<float> sample_natural_tile(const GroundFn& ground, const TileSpec& t);

// The grading function: graded heights for one tile from its natural heights (nx * ny floats) and the prepared roads. Pure and
// deterministic: each texel depends only on its position and its natural height, so results do not depend on how the world is
// cut into tiles. Writes `out` (nx * ny) and, when not null, `footprint`.
struct GradeWorkspace {
    std::vector<float> fp_z, cut_d, fill_d, cut_e, fill_e;  // formation / wall solid level; displacement of the best cut / fill design and its lateral e
    std::vector<float> rq_d;          // per road: distance to the nearest segment
    std::vector<std::int32_t> rq_k;   // and that segment
    std::vector<std::uint8_t> rq_c;   // 1: a strip spans the texel (no nearest-strip fallback)
    std::vector<std::uint8_t> kind;   // bit 0 footprint, bit 1 rock in the winning cut candidate
};
void grade_tile_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t,
                     const float* natural, float* out, std::uint8_t* footprint, GradeWorkspace& ws);
// Same with a temporary workspace.
void grade_tile_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t,
                     const float* natural, float* out, std::uint8_t* footprint = nullptr);
GradedTile grade_tile(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t,
                      const std::vector<float>& natural);
// Same as grade_tile; the old smoothing pass is gone (the section carries its own crest / toe rounding), these keep the call sites.
void grade_tile_smooth_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const GroundFn& natural,
                            float* out, std::uint8_t* footprint, GradeWorkspace& ws);
GradedTile grade_tile_smooth(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const GroundFn& natural);

// ---- wall runs (structure meshes), read from the plan ----

struct WallPoint {
    double x = 0, y = 0;      // on the wall line (road outer edge)
    double zTop = 0, zBot = 0;  // retained height range at the wall line
    double top = 0;           // wall top (cut: retained ground + coping allowance; fill: road + 1.0)
    double h = 0;             // heading
    bool nat = false;         // natural ground carries on beyond this wall's outer face
};

// Contiguous runs at the wall line per side; a run splits at bridge / tunnel stations and where a cut wall turns into a fill wall.
// A portal station joins the wall run beside it. Always one wall per side and station (no tiers).
struct WallRun {
    char side = 'L';
    bool cut = false;
    double lo = 0, hi = 0;    // lateral solid range from the point: [0, wall_thickness]
    bool shared = false;      // the one wall between two roads
    bool over = false;        // a wall taller than wall_max_height (beside a structure, or shared)
    std::vector<WallPoint> pts;
};

std::vector<WallRun> wall_runs(const SampledRoad& road, const GroundFn& ground, const GradingParams& p);

// Contiguous stations of one side graded as an engineered rock face (give it a rock material).
struct SurfaceRun {
    char side = 'L';
    bool cut = true;
    bool rock_cut = true;
    int first = 0, last = 0;       // inclusive sample indices
};
std::vector<SurfaceRun> surface_runs(const SampledRoad& road);

// ---- tunnels ----

struct TunnelProfile {
    double W = 0;     // inner half-width
    double Hs = 0;    // springline height above the road
    double Hc = 0;    // crown height above the road
    double R = 0;     // arch radius
    double zc = 0;    // arch centre height above the road
    double rise = 0;
};

TunnelProfile tunnel_profile(double half_width, const GradingParams& p);
// Roof height above the road at lateral q for the inner profile (off = 0) or offset by `off`.
double tunnel_roof(const TunnelProfile& prof, double q, double off = 0);

struct TunnelStation {
    double x = 0, y = 0, z = 0, h = 0, s = 0;
};

struct TunnelVolume {
    int road = 0;       // index into the roads vector
    int a = 0, b = 0;   // sample range (first / last = portal planes)
    TunnelProfile prof;
    std::vector<TunnelStation> st;
};

// Contiguous tunnel station ranges of one road (at least two stations).
std::vector<StructureRange> tunnel_runs(const SampledRoad& road);
std::vector<TunnelVolume> tunnel_volumes(const std::vector<SampledRoad>& roads, const GradingParams& p);

// Float table the terrain material reads (RGBA32F, texture width tunnel_table_width texels,
// one row per chunk of <= tunnel.chunk segments; max_rows rows, zero-filled by the caller):
//   texel 0: (min x, min y, min up, nSeg)   texel 1: (max x, max y, max up, 0)    (chunk AABB)
//   texel 2+2j: (x, y, road z, outer half-width)
//   texel 3+2j: (arch centre height zc, outer arch radius, end flag 1 = portal plane, 0)   j = 0..nSeg
// `origin` is subtracted from x / y so large worlds keep float precision (pass the same origin
// to in_bore). Returns the number of rows used.
int tunnel_table_width(const GradingParams& p);
int pack_tunnels(std::vector<float>& data, int max_rows, const std::vector<TunnelVolume>& vols,
                 const GradingParams& p, Vec2 origin = {});

// Is the point (x, y plan, up = height) inside any packed bore volume? Exactly the terrain
// material's inBore(): use it to discard terrain inside the bore.
bool in_bore(const float* data, int width_texels, int rows, double x, double y, double up,
             const GradingParams& p);

// ---- RoadGraph adapter ----

// The natural ground function of a heightfield (bilinear). The heightfield must outlive the function.
GroundFn ground_fn(const Heightfield& hf);

// Samples one edge like the prototype (stations at most sample_step apart, tighter on bends)
// with extra stations exactly at structure span boundaries, so portal planes and abutments sit
// where the structure meshes put them. br / tu come from the edge's StructureSpans; classify
// with StructureMode::Authored.
SampledRoad sample_edge_for_grading(const Edge& e, const std::string& type_id, double half_width, bool dual,
                                    double median_gap, const GradingParams& p);

// Every edge of the graph (its road type must be in the graph's region pack; others are
// skipped). Half-width comes from the road type's lane cross-section.
std::vector<SampledRoad> sample_graph_for_grading(const RoadGraph& g, const GradingParams& p);

}  // namespace cp
