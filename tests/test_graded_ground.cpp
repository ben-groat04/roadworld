// GradedGround (cp/graded_ground.h): incremental regrade == from-scratch build, footprint tiles (not bounding boxes), only the tiles a
// changed road reaches are regraded, undo restores the natural terrain, and the cluster logic gives the grading the full network's result.
// Expected values: equality with a from-scratch build and with the public grading pipeline over ALL roads (no golden numbers).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include <vector>

#include "doctest/doctest.h"
#include "cp/graded_ground.h"
#include "cp/road_commands.h"
#include "cp/world_cache.h"

using namespace cp;

namespace {

Heightfield make_hills() {
    Heightfield hf({-512, -512}, 4.0, 257, 257);   // 1024 m square, 4 x 4 tiles of 64 cells (256 m)
    for (int j = 0; j < hf.ny(); ++j)
        for (int i = 0; i < hf.nx(); ++i) {
            const double x = hf.origin().x + i * 4.0, y = hf.origin().y + j * 4.0;
            hf.set(i, j, static_cast<float>(30 + 3.0 * std::sin(x / 70.0) + 2.0 * std::cos(y / 50.0) + 0.04 * x));
        }
    return hf;
}

Heightfield make_side_slope(double grade);   // defined with the wall tests below

Heightfield make_flat(double half_m) {
    const int n = static_cast<int>(std::lround(2 * half_m / 4.0)) + 1;
    Heightfield hf({-half_m, -half_m}, 4.0, n, n);
    for (int j = 0; j < hf.ny(); ++j)
        for (int i = 0; i < hf.nx(); ++i) hf.set(i, j, 30.0f);
    return hf;
}

struct World {
    std::shared_ptr<const RegionPack> region;
    Heightfield hf;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    std::unique_ptr<WorldCache> cache;
    std::unique_ptr<GradedGround> gg;

    explicit World(GradedGroundParams gp = {}, double flat_half_m = 0, const Heightfield* custom = nullptr)
        : hf(custom ? *custom : flat_half_m > 0 ? make_flat(flat_half_m) : make_hills()) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        region = std::make_shared<const RegionPack>(*p);
        g.set_region(region);
        WorldCacheParams wp;
        wp.generate_markings = false;
        cache = std::make_unique<WorldCache>(g, region, nullptr, wp);
        gg = std::make_unique<GradedGround>(hf, g, gp);
        REQUIRE(gg->enabled());
        sync();
    }
    GradedGroundUpdate sync() {
        const ChangeList ch = cache->update();
        return gg->update(*cache, ch);
    }
    NodeId node_at(double x, double y) const {
        for (const auto& [id, n] : g.nodes())
            if (std::abs(n.pos.x - x) < 0.01 && std::abs(n.pos.y - y) < 0.01) return id;
        return {};
    }
    Vec3 on(double x, double y) const { return {x, y, hf.height(x, y)}; }
    GradedGroundUpdate road(double x0, double y0, double x1, double y1, const char* type = "residential") {
        DrawRoadSpec s;
        s.road_type = type;
        s.start.pos = on(x0, y0);
        s.end.pos = on(x1, y1);
        s.start.existing_node = node_at(x0, y0);
        s.end.existing_node = node_at(x1, y1);
        REQUIRE(st.execute(make_draw_road(std::move(s))));
        return sync();
    }
    GradedGround fresh(GradedGroundParams gp = {}) const {
        GradedGround f(hf, g, gp);
        f.update(*cache, ChangeList{});   // the first call grades everything the graph reaches
        return f;
    }
};

bool same_tiles(const GradedGround& a, const GradedGround& b, std::size_t* diff_tiles = nullptr) {
    bool ok = a.tiles().size() == b.tiles().size();
    std::size_t diff = 0;
    for (const auto& [k, t] : a.tiles()) {
        const GroundTile* o = b.tile(k);
        if (!o || o->grid.h != t.grid.h) {
            ok = false;
            ++diff;
            if (o) {
                double worst = 0, wx = 0, wy = 0;
                for (int b = 0; b < t.grid.ny; ++b)
                    for (int a2 = 0; a2 < t.grid.nx; ++a2) {
                        const double d = std::abs(static_cast<double>(t.grid.at(a2, b)) - static_cast<double>(o->grid.at(a2, b)));
                        if (d > worst) { worst = d; wx = t.grid.x(a2); wy = t.grid.y(b); }
                    }
                MESSAGE("tile (" << k.i << ", " << k.j << ") differs from the from-scratch build by up to " << worst << " m at (" << wx << ", " << wy << ")");
            } else {
                MESSAGE("tile (" << k.i << ", " << k.j << ") is missing from the other ground");
            }
        }
    }
    if (diff_tiles) *diff_tiles = diff;
    return ok;
}

int bbox_tiles(const World& w, double x0, double y0, double x1, double y1, double margin) {
    const double tm = w.gg->tile_cells() * w.hf.cell();
    const int i0 = std::max(0, static_cast<int>(std::floor((std::min(x0, x1) - margin - w.hf.origin().x) / tm)));
    const int i1 = std::min(3, static_cast<int>(std::floor((std::max(x0, x1) + margin - w.hf.origin().x) / tm)));
    const int j0 = std::max(0, static_cast<int>(std::floor((std::min(y0, y1) - margin - w.hf.origin().y) / tm)));
    const int j1 = std::min(3, static_cast<int>(std::floor((std::max(y0, y1) + margin - w.hf.origin().y) / tm)));
    return (i1 - i0 + 1) * (j1 - j0 + 1);
}

}  // namespace

TEST_CASE("graded ground: a first update grades the tiles roads reach, none for an empty graph") {
    World w;
    CHECK(w.gg->num_tiles() == 0);
    CHECK(w.gg->height(10, 10) == doctest::Approx(w.gg->natural_height(10, 10)));
    CHECK_FALSE(w.gg->graded(10, 10));
    const GradedGroundUpdate u = w.road(-100, 0, 100, 0);
    CHECK(u.roads_resampled == 1);
    CHECK(w.gg->num_tiles() >= 1);
    CHECK(w.gg->graded(0, 0));
    CHECK(w.gg->height(0, 0) != doctest::Approx(w.gg->natural_height(0, 0)).epsilon(1e-9));   // the road is built into the ground
}

TEST_CASE("graded ground: incremental update equals a from-scratch build after every edit") {
    World w;
    w.road(-300, -200, 100, -150);
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(-50, -400, -60, 300);          // crosses the first road: a junction
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(250, 250, 450, 300, "b_road");   // far from the others
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(-60, 300, 200, 320);           // meets the second road's end
    CHECK(same_tiles(*w.gg, w.fresh()));
    // undo twice, redo once: every state matches a fresh build
    REQUIRE(w.st.undo());
    w.sync();
    CHECK(same_tiles(*w.gg, w.fresh()));
    REQUIRE(w.st.undo());
    w.sync();
    CHECK(same_tiles(*w.gg, w.fresh()));
    REQUIRE(w.st.redo());
    w.sync();
    CHECK(same_tiles(*w.gg, w.fresh()));
    // moving a node (an edit that changes geometry without adding objects)
    const NodeId n = w.node_at(-300, -200);
    REQUIRE(n.value != 0);
    REQUIRE(w.st.execute(make_move_node(n, w.on(-320, -230))));
    w.sync();
    CHECK(same_tiles(*w.gg, w.fresh()));
}

TEST_CASE("graded ground: only the tiles a changed road reaches are regraded") {
    World w;
    w.road(-450, -450, -300, -400);   // south-west corner
    const std::set<TileKey> first = [&] {
        std::set<TileKey> s;
        for (const auto& [k, t] : w.gg->tiles()) s.insert(k);
        return s;
    }();
    REQUIRE_FALSE(first.empty());
    const GradedGroundUpdate u = w.road(300, 300, 450, 400);   // far north-east corner: unrelated
    CHECK(u.roads_resampled == 1);
    for (const TileKey& k : u.rebuilt) CHECK(first.count(k) == 0);   // none of the first road's tiles was touched
    CHECK(u.tiles_graded == static_cast<int>(u.rebuilt.size()));
    // a third road beside the first one regrades the first road's tiles it shares, not the far road's
    const std::size_t far_tiles = w.gg->num_tiles() - first.size();
    const GradedGroundUpdate v = w.road(-440, -380, -320, -300);
    CHECK(v.roads_resampled == 1);
    CHECK(static_cast<std::size_t>(v.tiles_graded) <= first.size() + 2);
    CHECK(w.gg->num_tiles() >= first.size() + far_tiles);
}

TEST_CASE("graded ground: a road's footprint is the tiles its centreline reaches, not its bounding box") {
    World w;
    const GradedGroundUpdate u = w.road(-480, -480, 480, 480);   // diagonal across all four tile rows
    CHECK(u.roads_resampled == 1);
    const int in_box = bbox_tiles(w, -480, -480, 480, 480, 16.0);   // the whole 4 x 4 grid
    std::printf("[graded ground] diagonal road: %zu tiles graded, bounding box would be %d\n", w.gg->num_tiles(), in_box);
    CHECK(in_box == 16);
    CHECK(w.gg->num_tiles() < 12);
    CHECK(w.gg->num_tiles() >= 4);
    CHECK(w.gg->graded(-470, -470));
    CHECK_FALSE(w.gg->graded(-450, 450));   // the empty corner (north-west) of the box is not graded
    CHECK_FALSE(w.gg->graded(450, -450));
}

TEST_CASE("graded ground: undoing the road restores the natural terrain on its tiles") {
    World w;
    w.road(-200, -100, 200, 100);
    REQUIRE(w.gg->num_tiles() > 0);
    const std::vector<std::pair<double, double>> probes = {{-200, -100}, {0, 0}, {200, 100}, {-100, -50}, {15, 40}, {-195, -90}};
    bool any_changed = false;
    for (auto [x, y] : probes) any_changed = any_changed || std::abs(w.gg->height(x, y) - w.gg->natural_height(x, y)) > 0.01;
    CHECK(any_changed);
    REQUIRE(w.st.undo());
    const GradedGroundUpdate u = w.sync();
    CHECK(w.gg->num_tiles() == 0);
    CHECK_FALSE(u.restored.empty());
    for (auto [x, y] : probes) {
        CHECK(w.gg->height(x, y) == w.gg->natural_height(x, y));
        CHECK_FALSE(w.gg->graded(x, y));
    }
    REQUIRE(w.st.redo());
    w.sync();
    CHECK(w.gg->num_tiles() > 0);
}

TEST_CASE("graded ground: tile heights equal the public grading pipeline run over every road (clusters lose nothing)") {
    GradedGroundParams gp;
    gp.imprint = false;
    World w(gp);
    w.road(-300, 0, 100, 10);
    w.road(-100, -300, -90, 300);       // a junction with the first
    w.road(-95, 120, 60, 200);          // another branch on it
    w.road(350, -350, 450, -300);       // a separate cluster
    GradingParams p = GradingParams::from_rules(w.region->grading);
    p.formation_drop = gp.imprint_params.formation_drop;
    std::vector<SampledRoad> all = sample_graph_for_grading(w.g, p);
    const GroundFn natural = ground_fn(w.hf);
    for (SampledRoad& r : all) classify_road(r, natural, p, StructureMode::Authored);
    const std::vector<GradingRoad> prepared = prepare_grading_roads(all, natural, p);
    int checked = 0;
    for (const auto& [k, t] : w.gg->tiles()) {
        // the whole tile proper at 1 m: texel res 1.0 would differ from the half-metre texels, so grade at 0.5 and keep every second
        const int nt = 2 * (t.nx + 1) - 1;
        std::vector<float> ref(static_cast<std::size_t>(nt) * static_cast<std::size_t>(nt));
        GradeWorkspace ws;
        grade_tile_smooth_into(prepared, p, TileSpec{t.x0, t.y0, nt, nt, 0.5}, natural, ref.data(), nullptr, ws);
        for (int b = 0; b <= t.ny; ++b)
            for (int a = 0; a <= t.nx; ++a) {
                const double want = static_cast<double>(ref[static_cast<std::size_t>(2 * b) * static_cast<std::size_t>(nt) + static_cast<std::size_t>(2 * a)]);
                REQUIRE(t.vertex(a, b) == doctest::Approx(want).epsilon(1e-6));
                ++checked;
            }
    }
    CHECK(checked > 100000);
}

TEST_CASE("graded ground: the slope is that of the drawn surface, not of the natural hill") {
    const Heightfield slope_hf = make_side_slope(0.5);
    World w({}, 0, &slope_hf);
    const double natural = [&] {
        constexpr double h = 3.0;
        const double gx = (w.gg->natural_height(30 + h, 0) - w.gg->natural_height(30 - h, 0)) / (2 * h), gy = (w.gg->natural_height(30, h) - w.gg->natural_height(30, -h)) / (2 * h);
        return std::sqrt(gx * gx + gy * gy);
    }();
    CHECK(w.gg->slope(30, 0) == doctest::Approx(natural));          // no road: the natural mesh
    CHECK(natural == doctest::Approx(0.5).epsilon(0.05));
    w.road(-200, 0, 200, 0);
    // on the carriageway the drawn surface is (nearly) level across the road: the HUD must not report the 50 % hillside
    CHECK(w.gg->slope(30, 0) < 0.15);
    CHECK(w.gg->slope(30, 0) < 0.5 * natural);
    // and it is the gradient of height(): central differences of the same surface
    const double gx = (w.gg->height(30 + 3, 0) - w.gg->height(30 - 3, 0)) / 6.0, gy = (w.gg->height(30, 3) - w.gg->height(30, -3)) / 6.0;
    CHECK(w.gg->slope(30, 0) == doctest::Approx(std::sqrt(gx * gx + gy * gy)));
}

TEST_CASE("world cache: the road_mesh layer reports the edges and nodes it rebuilt (what the graded ground follows)") {
    World w;
    w.road(-300, -200, 100, -150);
    const EdgeId first = w.g.edges().begin()->first;
    DrawRoadSpec s;
    s.road_type = "residential";
    s.start.pos = w.on(-50, 100);
    s.end.pos = w.on(-60, 300);
    REQUIRE(w.st.execute(make_draw_road(std::move(s))));
    const EdgeId second = w.g.edges().rbegin()->first;
    REQUIRE(second.value != first.value);
    const ChangeList cl = w.cache->update();
    const LayerChanges* lc = cl.find(kLayerRoadMesh);
    REQUIRE(lc != nullptr);
    CHECK_FALSE(lc->objects.everything);
    CHECK(lc->objects.edges.count(second) == 1);
    CHECK(lc->objects.edges.count(first) == 0);   // an unrelated road was not rebuilt
    CHECK(lc->objects.nodes.size() == 2);
    // removing the road reports its (now missing) edge id
    REQUIRE(w.st.undo());
    const ChangeList cl2 = w.cache->update();
    const LayerChanges* lc2 = cl2.find(kLayerRoadMesh);
    REQUIRE(lc2 != nullptr);
    CHECK(lc2->objects.edges.count(second) == 1);
    CHECK(w.g.edge(second) == nullptr);
}

// ---- the regrade cost of one edit must not grow with the size of the connected network ----
namespace {

// A lattice of short roads (20 m long, 180 m apart: each road's grading box overlaps its neighbours', so the whole lattice is ONE connected
// network) anchored at the south-west corner (-2700, -2700) of a flat 6 km world; then one small far road just outside that corner. Times the far
// road's update on one thread (draw, update, undo, update: best of 3 cycles), so the number does not depend on the machine's cores.
struct FarEdit {
    GradedGroundUpdate stat;          // the stats of the last draw's update
    double best_total_ms = 1e18;      // GradedGround::update, best of the draws
    double best_prepare_ms = 1e18;
    std::size_t roads = 0;
};

FarEdit far_road_edit(int k) {
    World w({}, 3000.0);
    for (int j = 0; j < k; ++j)
        for (int i = 0; i < k; ++i) {
            DrawRoadSpec s;
            s.road_type = "residential";
            const double x = -2700 + 180.0 * i, y = -2700 + 180.0 * j;
            s.start.pos = w.on(x, y);
            s.end.pos = w.on(x + 20, y);
            REQUIRE(w.st.execute(make_draw_road(std::move(s))));
        }
    w.sync();   // the whole lattice, graded once (all cores)
    w.gg->set_threads(1);
    FarEdit out;
    out.roads = w.g.edges().size();
    for (int rep = 0; rep < 3; ++rep) {
        DrawRoadSpec s;
        s.road_type = "residential";
        s.start.pos = w.on(-2800, -2800);
        s.end.pos = w.on(-2780, -2800);
        REQUIRE(w.st.execute(make_draw_road(std::move(s))));
        const GradedGroundUpdate u = w.sync();
        out.stat = u;
        out.best_total_ms = std::min(out.best_total_ms, u.ms_total);
        out.best_prepare_ms = std::min(out.best_prepare_ms, u.ms_prepare);
        REQUIRE(w.st.undo());
        w.sync();
    }
    return out;
}

}  // namespace

TEST_CASE("graded ground: the cost of one edit is flat in the size of the connected network") {
    const FarEdit a = far_road_edit(4);    // 16 roads, then the far one
    const FarEdit b = far_road_edit(15);   // 225, then the far one
    const FarEdit c = far_road_edit(30);   // 900, then the far one
    std::printf("[graded ground] far road edit: re-prepared %d / %d / %d roads (context %d / %d / %d), tiles graded %d / %d / %d\n", a.stat.roads_reprepared, b.stat.roads_reprepared, c.stat.roads_reprepared,
                a.stat.roads_in_prepare, b.stat.roads_in_prepare, c.stat.roads_in_prepare, a.stat.tiles_graded, b.stat.tiles_graded, c.stat.tiles_graded);
    std::printf("[graded ground] far road edit, one connected network, one thread: %zu roads: %.2f ms (prepare %.2f), %zu roads: %.2f ms (prepare %.2f), %zu roads: %.2f ms (prepare %.2f)\n", a.roads,
                a.best_total_ms, a.best_prepare_ms, b.roads, b.best_total_ms, b.best_prepare_ms, c.roads, c.best_total_ms, c.best_prepare_ms);
    CHECK(a.roads == 16);   // the lattice (the far road comes after)
    CHECK(c.roads == 900);
    // What the edit prepares follows the edit's neighbourhood: the same roads at every network size (deterministic, the pinned count).
    CHECK(c.stat.roads_reprepared == b.stat.roads_reprepared);
    CHECK(c.stat.roads_in_prepare == b.stat.roads_in_prepare);
    CHECK(c.stat.roads_reprepared <= 12);
    CHECK(c.stat.tiles_graded == b.stat.tiles_graded);
    // The brief: the 900-road case within 2x of the 17-road case (a 5 ms floor keeps timer noise out of a few-millisecond measurement).
    CHECK(c.best_total_ms <= 2.0 * a.best_total_ms + 5.0);
    CHECK(b.best_total_ms <= 2.0 * a.best_total_ms + 5.0);
    CHECK(c.best_total_ms < 100.0);
}

// ---- walls and shared structures: the neighbour reach constants are pinned by tests, not assumed ----
namespace {

// A steep side slope (rising to the north at 'grade'), 1024 m square, with a few rolls so cuts and fills vary along a road.
Heightfield make_side_slope(double grade) {
    Heightfield hf({-512, -512}, 4.0, 257, 257);
    for (int j = 0; j < hf.ny(); ++j)
        for (int i = 0; i < hf.nx(); ++i) {
            const double x = hf.origin().x + i * 4.0, y = hf.origin().y + j * 4.0;
            hf.set(i, j, static_cast<float>(200 + grade * y + 2.0 * std::sin(x / 60.0)));
        }
    return hf;
}

struct WallCounts {
    int wall_samples = 0, sup_samples = 0, roads = 0;
};

// The public pipeline over every road (what a from-scratch prepare sees): how many samples carry a wall / leave earthworks to a shared structure.
WallCounts pipeline_counts(const World& w, const GradingParams& p) {
    std::vector<SampledRoad> all = sample_graph_for_grading(w.g, p);
    const GroundFn natural = ground_fn(w.hf);
    for (SampledRoad& r : all) classify_road(r, natural, p, StructureMode::Authored);
    prepare_grading_roads(all, natural, p);
    WallCounts c;
    c.roads = static_cast<int>(all.size());
    for (const SampledRoad& r : all)
        for (const RoadSample& s : r.samples) {
            c.wall_samples += (s.wL || s.wR) ? 1 : 0;
            c.sup_samples += (s.sL || s.sR) ? 1 : 0;
        }
    return c;
}

}  // namespace

TEST_CASE("graded ground: a long retaining-wall run on a slope, edits beside it, equal a from-scratch build") {
    const Heightfield slope = make_side_slope(0.9);
    World w({}, 0, &slope);
    w.road(-420, 0, 420, 0);                // an 840 m road along the contour of a 50 % slope: cut wall uphill, fill wall downhill, all the way
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(-400, 14, 400, 14);              // 14 m uphill, 7 m higher: parallel, a wall run longer than kInteractM beside the first, shared structures
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(150, -150, 160, 150);            // crosses both walls mid-run: changes the far ends of the two long roads too (road-wide fields)
    CHECK(same_tiles(*w.gg, w.fresh()));
    w.road(-300, 80, -150, 120, "b_road");  // a branch that starts beside the uphill wall run
    CHECK(same_tiles(*w.gg, w.fresh()));
    const NodeId n = w.node_at(-400, 14);
    REQUIRE(n.value != 0);
    REQUIRE(w.st.execute(make_move_node(n, w.on(-380, 30))));   // an end moves along a wall run
    w.sync();
    CHECK(same_tiles(*w.gg, w.fresh()));
    const GradingParams p = GradingParams::from_rules(w.region->grading);
    const WallCounts c = pipeline_counts(w, p);
    std::printf("[graded ground] wall network: %d roads, %d samples with walls, %d with shared-structure samples\n", c.roads, c.wall_samples, c.sup_samples);
    CHECK(c.wall_samples > 200);   // the scenario really has long wall runs (else the test says nothing about their reach)
    for (int k = 0; k < 3; ++k) {   // undo the last three edits, state by state
        REQUIRE(w.st.undo());
        w.sync();
        CHECK(same_tiles(*w.gg, w.fresh()));
    }
}

TEST_CASE("graded ground: tile heights on a wall network equal the public pipeline over every road") {
    GradedGroundParams gp;
    gp.imprint = false;
    const Heightfield slope = make_side_slope(0.9);
    World w(gp, 0, &slope);
    w.road(-420, 0, 420, 0);
    w.road(-400, 12, 400, 12);
    w.road(100, -140, 110, 140);
    w.road(-350, -60, -200, -20, "b_road");
    GradingParams p = GradingParams::from_rules(w.region->grading);
    p.formation_drop = gp.imprint_params.formation_drop;
    std::vector<SampledRoad> all = sample_graph_for_grading(w.g, p);
    const GroundFn natural = ground_fn(w.hf);
    for (SampledRoad& r : all) classify_road(r, natural, p, StructureMode::Authored);
    const std::vector<GradingRoad> prepared = prepare_grading_roads(all, natural, p);
    int checked = 0, bad = 0;
    for (const auto& [k, t] : w.gg->tiles()) {
        const int nt = 2 * (t.nx + 1) - 1;
        std::vector<float> ref(static_cast<std::size_t>(nt) * static_cast<std::size_t>(nt));
        GradeWorkspace ws;
        grade_tile_smooth_into(prepared, p, TileSpec{t.x0, t.y0, nt, nt, 0.5}, natural, ref.data(), nullptr, ws);
        for (int b = 0; b <= t.ny; ++b)
            for (int a = 0; a <= t.nx; ++a) {
                const double want = static_cast<double>(ref[static_cast<std::size_t>(2 * b) * static_cast<std::size_t>(nt) + static_cast<std::size_t>(2 * a)]);
                if (std::abs(t.vertex(a, b) - want) > 1e-3 && ++bad <= 5) std::printf("MISMATCH tile (%d,%d) vertex (%d,%d) at (%.1f, %.1f): got %.4f want %.4f\n", int(k.i), int(k.j), a, b, t.x0 + a, t.y0 + b, t.vertex(a, b), want);
                ++checked;
            }
    }
    CHECK(bad == 0);
    CHECK(checked > 50000);
}

// ---- planned (off-thread) regrades: the plans of several edits, executed later and applied in order, give the same ground ----
namespace {
void draw(World& w, double x0, double y0, double x1, double y1, const char* type = "residential") {
    DrawRoadSpec s;
    s.road_type = type;
    s.start.pos = w.on(x0, y0);
    s.end.pos = w.on(x1, y1);
    s.start.existing_node = w.node_at(x0, y0);
    s.end.existing_node = w.node_at(x1, y1);
    REQUIRE(w.st.execute(make_draw_road(std::move(s))));
}
}  // namespace

TEST_CASE("graded ground: plans made before any is executed, applied in order, equal the synchronous result") {
    World w;
    GradedGroundUpdate applied;
    std::vector<std::shared_ptr<GradingPlan>> plans;
    auto plan = [&] { plans.push_back(w.gg->plan_update(*w.cache, w.cache->update())); };
    draw(w, -300, -200, 100, -150);
    plan();
    draw(w, -50, -400, -60, 300);   // crosses the first road: shares tiles with plan 1
    plan();
    REQUIRE(w.st.undo());           // removes it again: plan 3 restores or regrades what plan 2 touched
    plan();
    draw(w, 250, 250, 450, 300, "b_road");
    plan();
    // nothing is applied yet: the ground still reports the natural terrain
    CHECK(w.gg->num_tiles() == 0);
    // the worker executes them later, one at a time, in plan order
    for (auto& p : plans) w.gg->execute(*p);
    for (auto& p : plans) w.gg->publish(*p);   // the owner learns which tiles each executed plan took
    // apply in plan order; a tile a later plan also touches is taken from the later plan only
    int skipped = 0, taken = 0;
    for (auto& p : plans) {
        for (std::size_t k = 0; k < p->jobs.size(); ++k) (w.gg->apply_job(*p, k, applied) ? taken : skipped) += 1;
        for (std::size_t k = 0; k < p->restores.size(); ++k) w.gg->apply_restore(*p, k, applied);
    }
    std::printf("[graded ground] 4 plans: %d tiles taken, %d superseded\n", taken, skipped);
    CHECK(skipped > 0);   // plans 1 and 2 touch the same tiles as the plans after them
    CHECK(same_tiles(*w.gg, w.fresh()));
}

TEST_CASE("graded ground: a plan whose road was undone before it is applied leaves no graded tile behind") {
    World w;
    GradedGroundUpdate applied;
    draw(w, -200, -100, 200, 100);
    auto p1 = w.gg->plan_update(*w.cache, w.cache->update());
    REQUIRE(w.st.undo());
    auto p2 = w.gg->plan_update(*w.cache, w.cache->update());
    w.gg->execute(*p1);
    w.gg->execute(*p2);
    w.gg->publish(*p1);
    w.gg->publish(*p2);
    for (std::size_t k = 0; k < p1->jobs.size(); ++k) w.gg->apply_job(*p1, k, applied);   // superseded by the restore of plan 2
    for (std::size_t k = 0; k < p2->restores.size(); ++k) w.gg->apply_restore(*p2, k, applied);
    CHECK(w.gg->num_tiles() == 0);
    CHECK_FALSE(w.gg->graded(0, 0));
}

// ---- the ordering rule (m2fix5b D4): the owner applies a plan's tile only if no LATER published plan owns it. In the engine the worker
// finishes plans in order, but a tile of an older plan can still be waiting to be applied when a newer plan is published. Applying the
// plans in REVERSE order is that situation; the tests below fail if either tile_seq_ check (jobs, restores) or publish() is removed.
namespace {
void apply_plan(World& w, GradingPlan& p, GradedGroundUpdate& out, int& taken, int& skipped) {
    for (std::size_t k = 0; k < p.jobs.size(); ++k) (w.gg->apply_job(p, k, out) ? taken : skipped) += 1;
    for (std::size_t k = 0; k < p.restores.size(); ++k) (w.gg->apply_restore(p, k, out) ? taken : skipped) += 1;
}
}  // namespace

TEST_CASE("graded ground: a stale job applied after a newer plan's job is dropped (tile_seq_ check in apply_job)") {
    World w;
    GradedGroundUpdate out;
    draw(w, -300, -200, 100, -150);
    auto p1 = w.gg->plan_update(*w.cache, w.cache->update());
    draw(w, -50, -400, -60, 300);   // crosses the first road: same tiles, different content
    auto p2 = w.gg->plan_update(*w.cache, w.cache->update());
    w.gg->execute(*p1);
    w.gg->execute(*p2);
    w.gg->publish(*p1);
    w.gg->publish(*p2);
    int taken = 0, skipped = 0;
    apply_plan(w, *p2, out, taken, skipped);
    const int taken_new = taken;
    apply_plan(w, *p1, out, taken, skipped);   // older plan arrives last
    CHECK(taken_new > 0);
    CHECK(skipped > 0);                        // the shared tiles of p1 were refused
    CHECK(same_tiles(*w.gg, w.fresh()));
}

TEST_CASE("graded ground: a stale restore applied after a newer plan's job is dropped (tile_seq_ check in apply_restore)") {
    World w;
    GradedGroundUpdate out;
    draw(w, -200, -100, 200, 100);
    auto p1 = w.gg->plan_update(*w.cache, w.cache->update());
    w.gg->execute(*p1);
    w.gg->publish(*p1);
    int taken = 0, skipped = 0;
    apply_plan(w, *p1, out, taken, skipped);
    REQUIRE(w.gg->num_tiles() > 0);
    REQUIRE(w.st.undo());
    auto p2 = w.gg->plan_update(*w.cache, w.cache->update());   // restores the natural terrain
    REQUIRE(w.st.redo());
    auto p3 = w.gg->plan_update(*w.cache, w.cache->update());   // grades it again
    w.gg->execute(*p2);
    w.gg->execute(*p3);
    REQUIRE_FALSE(p2->restores.empty());
    w.gg->publish(*p2);
    w.gg->publish(*p3);
    taken = skipped = 0;
    apply_plan(w, *p3, out, taken, skipped);
    const int before = static_cast<int>(w.gg->num_tiles());
    apply_plan(w, *p2, out, taken, skipped);   // the restore is older than p3's grading of the same tiles
    CHECK(before > 0);
    CHECK(static_cast<int>(w.gg->num_tiles()) == before);
    CHECK(skipped > 0);
    CHECK(same_tiles(*w.gg, w.fresh()));
}

// ---- which roads read one another (m2fix5b D2): per run of samples, not per bounding box -------------------------------------------------
namespace {
// Largest height difference between two grounds over the cells farther than `dist` from the segment (x0,y0)-(x1,y1).
double far_diff(const GradedGround& a, const GradedGround& b, double x0, double y0, double x1, double y1, double dist) {
    double worst = 0;
    for (const auto& [k, t] : a.tiles()) {
        const GroundTile* o = b.tile(k);
        if (!o) continue;
        for (int j = 0; j < t.grid.ny; ++j)
            for (int i = 0; i < t.grid.nx; ++i) {
                const double px = t.grid.x(i), py = t.grid.y(j), dx = x1 - x0, dy = y1 - y0;
                const double u = std::max(0.0, std::min(1.0, ((px - x0) * dx + (py - y0) * dy) / (dx * dx + dy * dy)));
                if (std::hypot(px - (x0 + u * dx), py - (y0 + u * dy)) <= dist) continue;
                worst = std::max(worst, std::abs(static_cast<double>(t.grid.at(i, j)) - static_cast<double>(o->grid.at(i, j))));
            }
    }
    return worst;
}
}  // namespace

TEST_CASE("graded ground: neighbours by chunks of a road re-prepare fewer roads and a long road is felt only beside it") {
    GradedGroundParams chunked, boxed;
    chunked.chunked_neighbours = true;
    boxed.chunked_neighbours = false;
    const Heightfield slope = make_side_slope(0.9);
    World a(chunked, 0, &slope), b(boxed, 0, &slope), c(chunked, 0, &slope);   // c: the lattice alone (no diagonal)
    bool diagonal = false;
    int fewer = 0, steps = 0;
    const auto road = [&](double x0, double y0, double x1, double y1, const char* type = "residential") {
        const GradedGroundUpdate ua = a.road(x0, y0, x1, y1, type), ub = b.road(x0, y0, x1, y1, type);
        if (!diagonal) c.road(x0, y0, x1, y1, type);
        ++steps;
        INFO("step " << steps << " road " << x0 << "," << y0 << " -> " << x1 << "," << y1);
        CHECK(same_tiles(*a.gg, a.fresh(chunked)));
        CHECK(same_tiles(*b.gg, b.fresh(boxed)));
        if (!diagonal) CHECK(same_tiles(*a.gg, *b.gg));   // no road lies in another's bounding box without its reach: the rules agree
        CHECK(ua.roads_reprepared <= ub.roads_reprepared);
        fewer += ua.roads_reprepared < ub.roads_reprepared ? 1 : 0;
    };
    const double xs[] = {-150, -50, 50, 150};
    for (double y : xs)
        for (int i = 0; i + 1 < 4; ++i) road(xs[i], y, xs[i + 1], y);
    for (double x : xs)
        for (int j = 0; j + 1 < 4; ++j) road(x, xs[j], x, xs[j + 1]);
    diagonal = true;
    road(-450, -450, 450, -250, "b_road");   // a long diagonal south of the lattice: its bounding box covers the two southern rows
    // Beyond 120 m from the diagonal its ground is the lattice's own: the diagonal is not felt by roads it only shares a bounding box with.
    CHECK(far_diff(*a.gg, *c.gg, -450, -450, 450, -250, 120) < 1e-4);
    const double boxed_far = far_diff(*b.gg, *c.gg, -450, -450, 450, -250, 120);
    std::printf("[graded ground] far from the diagonal: chunked differs from the lattice alone by %.4f m, boxed by %.2f m\n",
                far_diff(*a.gg, *c.gg, -450, -450, 450, -250, 120), boxed_far);
    CHECK(boxed_far > 1.0);   // the whole-box rule did feel it (the defect this removes): keeps the test honest about what it pins
    const NodeId n = a.node_at(-150, -50);
    REQUIRE(n.value != 0);
    const Vec3 q = a.g.node(n)->pos;
    const GradedGroundUpdate ua = [&] {
        REQUIRE(a.st.execute(make_move_node(n, a.on(q.x - 6, q.y + 4))));
        return a.sync();
    }();
    const NodeId nb = b.node_at(-150, -50);
    REQUIRE(nb.value != 0);
    REQUIRE(b.st.execute(make_move_node(nb, b.on(q.x - 6, q.y + 4))));
    const GradedGroundUpdate ub = b.sync();
    const NodeId nc = c.node_at(-150, -50);
    REQUIRE(nc.value != 0);
    REQUIRE(c.st.execute(make_move_node(nc, c.on(q.x - 6, q.y + 4))));
    c.sync();
    std::printf("[graded ground] node move beside a long diagonal: re-prepared %d roads by chunks, %d by boxes (%d steps compared, %d with fewer)\n", ua.roads_reprepared, ub.roads_reprepared, steps, fewer);
    CHECK(ua.roads_reprepared <= ub.roads_reprepared);
    CHECK(same_tiles(*a.gg, a.fresh(chunked)));
    CHECK(far_diff(*a.gg, *c.gg, -450, -450, 450, -250, 120) < 1e-4);
    REQUIRE(a.st.undo());
    REQUIRE(c.st.undo());
    a.sync();
    c.sync();
    CHECK(same_tiles(*a.gg, a.fresh(chunked)));
    CHECK(far_diff(*a.gg, *c.gg, -450, -450, 450, -250, 120) < 1e-4);
}

