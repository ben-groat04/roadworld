// Edit cost against network size, on the layers the game runs (docs/progress/m2fix5b): a CONNECTED lattice of roads (shared nodes) with a ring of
// long roads around it, on the test world's hills, with every world-cache layer the engine registers (junctions, road_mesh, markings,
// street_lights, veg_corridor, world_cover, vegetation) and the graded ground. Per edit it reports the game-thread cost the player waits for:
//   cache  = WorldCache::update() (all layers, world_cover included)
//   plan   = GradedGround::plan_update (resample, prepare, copy: no grading)
//   apply  = GradedGround::apply_* of the finished tiles (mesh conversion in the engine is on top, per tile)
// and the worker's execute() separately. Expected values: the brief's limits (1.5x growth from the smallest to the largest network,
// 100 ms per edit), no golden numbers.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/graded_ground.h"
#include "cp/road_commands.h"
#include "cp/test_world.h"
#include "cp/vegetation.h"
#include "cp/world_cache.h"

using namespace cp;

namespace {

double now_wall_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

// Wall clock: the player waits on wall time, and the mesh and cover work uses worker threads that thread-CPU time would not see.
double now_ms() { return now_wall_ms(); }

struct EditCost {
    double cache_ms = 0, plan_ms = 0, apply_ms = 0, exec_ms = 0, cover_ms = 0;
    std::vector<std::pair<std::string, double>> layers;
    int tiles = 0, cover_tiles = 0;
    GradedGroundUpdate stat;
    double game_ms() const { return cache_ms + plan_ms + apply_ms; }
};

struct Scale {
    std::shared_ptr<const RegionPack> region;
    std::shared_ptr<const MarkingRules> rules;
    TestWorldBundle bundle;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    std::unique_ptr<WorldCache> cache;
    std::unique_ptr<GradedGround> gg;
    std::map<std::pair<int, int>, NodeId> at;   // lattice nodes
    int k = 0;
    double spacing = 90.0;
    std::size_t roads = 0, long_roads = 0;
    double build_ms = 0;

    explicit Scale(int lattice_k, bool with_cover = true, bool async_cover = false) : k(lattice_k) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        region = std::make_shared<const RegionPack>(*p);
        auto mr = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(mr, mr.error);
        rules = std::make_shared<const MarkingRules>(*mr);
        std::shared_ptr<const VegetationRules> veg;
        if (with_cover) {
            auto v = load_vegetation_rules_by_id(CP_DATA_DIR, "uk", region.get());
            REQUIRE_MESSAGE(v, v.error);
            veg = std::make_shared<const VegetationRules>(*v);
        }
        TestWorldParams tp;   // the engine's world: seed 1, 2048 m, 4 m cells
        tp.seed = 1;
        tp.size_m = 2048.0;
        tp.cell_m = 4.0;
        bundle = make_test_world(tp, veg);
        g.set_region(region);
        WorldCacheParams wp;
        wp.mesh.chord_tolerance = 0.02;
        wp.markings = MarkingParams::for_mesh_tolerance(wp.mesh.chord_tolerance);
        wp.marking_lift_m = 0.003;
        cache = std::make_unique<WorldCache>(g, region, rules, wp);
        gg = std::make_unique<GradedGround>(*bundle.terrain, g, GradedGroundParams{});
        REQUIRE(gg->enabled());
        if (veg) {
            VegetationParams vp;
            apply_to_vegetation_params(bundle, 1, vp);
            vp.async_cover = async_cover;
            std::string err;
            REQUIRE_MESSAGE(add_vegetation_layers(*cache, veg, vp, &err), err);
        }
        build_network();
        const double t0 = now_ms();
        const ChangeList ch = cache->update();
        gg->update(*cache, ch);
        build_ms = now_ms() - t0;
        cache->poll(true);
    }

    Vec3 on(double x, double y) const { return {x, y, bundle.terrain->height(x, y)}; }
    NodeId node_at(Vec2 p) const {
        for (const auto& [id, n] : g.nodes())
            if (std::abs(n.pos.x - p.x) < 0.01 && std::abs(n.pos.y - p.y) < 0.01) return id;
        return {};
    }
    bool road(Vec2 a, Vec2 b, const char* type = "residential") {
        DrawRoadSpec s;
        s.road_type = type;
        s.start.pos = on(a.x, a.y);
        s.end.pos = on(b.x, b.y);
        s.start.existing_node = node_at(a);
        s.end.existing_node = node_at(b);
        return st.execute(make_draw_road(std::move(s)));
    }
    Vec2 lat(int i, int j) const {
        const double half = (k - 1) * spacing / 2;
        return {-half + i * spacing, -half + j * spacing};
    }
    void build_network() {
        for (int j = 0; j < k; ++j)
            for (int i = 1; i < k; ++i) REQUIRE(road(lat(i - 1, j), lat(i, j)));
        for (int j = 1; j < k; ++j)
            for (int i = 0; i < k; ++i) REQUIRE(road(lat(i, j - 1), lat(i, j)));
        // A ring of long roads 100 m outside the lattice, tied to its four corners (the long, connected roads of the brief).
        const double r = (k - 1) * spacing / 2 + 90.0;
        const Vec2 c0{-r, -r}, c1{r, -r}, c2{r, r}, c3{-r, r};
        REQUIRE(road(c0, c1, "b_road"));
        REQUIRE(road(c1, c2, "b_road"));
        REQUIRE(road(c2, c3, "b_road"));
        REQUIRE(road(c3, c0, "b_road"));
        REQUIRE(road(c0, lat(0, k / 2)));   // (spokes at the middle of each side, so no corner of the lattice touches a long road)
        REQUIRE(road(c1, lat(k / 2, 0)));
        REQUIRE(road(c2, lat(k - 1, k / 2)));
        REQUIRE(road(c3, lat(k / 2, k - 1)));
        roads = g.edges().size();
        long_roads = 4;
    }

    // Brings cache and ground up to date as the engine does (plan on the "game thread", execute on the "worker", apply in plan order).
    EditCost sync() {
        EditCost c;
        const double t0 = now_ms();
        const ChangeList ch = cache->update();
        c.cache_ms = now_ms() - t0;
        c.layers = ch.layer_ms;
        for (const auto& [n, ms] : ch.layer_ms)
            if (n == "world_cover") c.cover_ms = ms;
        if (const LayerChanges* lc = ch.find("world_cover")) c.cover_tiles = static_cast<int>(lc->added.size() + lc->changed.size() + lc->removed.size());
        const double t1 = now_ms();
        std::shared_ptr<GradingPlan> plan = gg->plan_update(*cache, ch);
        c.plan_ms = now_ms() - t1;
        const double t2 = now_ms();
        gg->execute(*plan);
        c.exec_ms = now_ms() - t2;
        gg->publish(*plan);
        const double t3 = now_ms();
        GradedGroundUpdate out;
        for (std::size_t i = 0; i < plan->jobs.size(); ++i) gg->apply_job(*plan, i, out);
        for (std::size_t i = 0; i < plan->restores.size(); ++i) gg->apply_restore(*plan, i, out);
        c.apply_ms = now_ms() - t3;
        c.tiles = static_cast<int>(plan->jobs.size());
        c.stat = plan->stat;
        return c;
    }
};

}  // namespace
namespace {
void print_cost(const char* what, std::size_t roads, const EditCost& c) {
    std::string layers;
    for (const auto& [n, ms] : c.layers) layers += n + " " + std::to_string(ms).substr(0, 6) + ", ";
    std::printf("[edit scaling] %zu roads, %s: game %.1f ms (cache %.1f [cover %.1f ms, %d tiles], plan %.1f, apply %.1f), worker %.1f ms, %d tiles; layers: %s\n", roads, what, c.game_ms(), c.cache_ms,
                c.cover_ms, c.cover_tiles, c.plan_ms, c.apply_ms, c.exec_ms, c.tiles, layers.c_str());
    std::printf("      plan: resampled %d, re-prepared %d, in prepare %d; sample %.1f ms, prepare %.1f ms\n", c.stat.roads_resampled, c.stat.roads_reprepared, c.stat.roads_in_prepare, c.stat.ms_sample, c.stat.ms_prepare);
}

}  // namespace

namespace {

struct Series {
    std::vector<double> game, worker;
    int reprepared = 0, cover_tiles = 0;
    long planned = 0;   // most samples any edit of the series had to plan the walls of (the rest came from the memo)
    static double median(std::vector<double> v) {
        std::sort(v.begin(), v.end());
        return v.empty() ? 0.0 : v[v.size() / 2];
    }
    double game_median() const { return median(game); }
    static double pct(std::vector<double> v, double p) {
        std::sort(v.begin(), v.end());
        return v.empty() ? 0.0 : v[std::min(v.size() - 1, static_cast<std::size_t>(p * static_cast<double>(v.size())))];
    }
    double game_max() const { return game.empty() ? 0.0 : *std::max_element(game.begin(), game.end()); }
    double worker_median() const { return median(worker); }
};

enum class Edit { Centre, FarCorner, JoinRoad };

// One edit and its undo, `reps` times; the game-thread cost of each (cache + plan + apply, wall clock) goes into the series.
Series run_edit(Scale& w, Edit what, int reps) {
    Series s;
    const NodeId centre = w.node_at(w.lat(w.k / 2, w.k / 2));
    const NodeId corner = w.node_at(w.lat(0, 0));
    REQUIRE(centre.value != 0);
    REQUIRE(corner.value != 0);
    for (int rep = 0; rep < reps; ++rep) {
        if (what == Edit::JoinRoad) {
            REQUIRE(w.road(w.lat(0, 0), w.lat(1, 1)));
        } else {
            const NodeId n = what == Edit::Centre ? centre : corner;
            const Vec3 q = w.g.node(n)->pos;
            REQUIRE(w.st.execute(make_move_node(n, w.on(q.x + 4, q.y + 3))));
        }
        const EditCost c = w.sync();
        const ChangeList late = w.cache->poll(true);
        if (std::getenv("EDIT_SCALING_VERBOSE")) std::printf("      worker: sample %.0f prepare %.0f plan(total in executor) %.0f grade %.0f imprint %.0f ms, %d tiles graded, blocks graded %d copied %d, wall plans computed %ld reused %ld\n", c.stat.ms_sample, c.stat.ms_prepare, c.stat.ms_plan, c.stat.ms_grade, c.stat.ms_imprint, c.stat.tiles_graded, c.stat.blocks_graded, c.stat.blocks_copied, c.stat.samples_planned, c.stat.samples_reused);
        s.game.push_back(c.game_ms());
        s.worker.push_back(c.exec_ms);
        s.reprepared = std::max(s.reprepared, c.stat.roads_reprepared);
        s.planned = std::max(s.planned, static_cast<long>(c.stat.samples_planned));
        if (const LayerChanges* lc = late.find("world_cover")) s.cover_tiles = std::max(s.cover_tiles, static_cast<int>(lc->added.size() + lc->changed.size() + lc->removed.size()));
        REQUIRE(w.st.undo());
        const EditCost u = w.sync();
        w.cache->poll(true);
        s.game.push_back(u.game_ms());
        s.worker.push_back(u.exec_ms);
    }
    return s;
}

}  // namespace

// m2fix5b D1/D2: every edit costs the game thread (world cache with world_cover included + ground plan + apply) at most 100 ms, on connected
// networks of about 20, 228 and 932 roads (shared nodes, long walled roads), and the cost does not grow with the network (<= 1.5x from the
// smallest to the largest). Wall clock, median of 5 edits and 5 undos.
TEST_CASE("edit scaling: the game-thread cost of an edit is bounded and does not grow with the network") {
    const int ks[] = {3, 11, 22};
    const char* names[] = {"centre node move", "far-corner node move", "road joining two nodes"};
    const Edit kinds[] = {Edit::Centre, Edit::FarCorner, Edit::JoinRoad};
    double game[3][3] = {};
    std::vector<double> pooled[3], workers[3];   // every edit and undo of a network size, for the p95 (game thread) and the worker's regrade time
    const auto t_start = now_ms();
    int reprepared[3][3] = {}, cover[3][3] = {};
    long planned[3][3] = {};
    std::size_t roads[3] = {};
    for (int ki = 0; ki < 3; ++ki) {
        const double t_build = now_ms();
        Scale w(ks[ki], true, true);
        std::printf("[edit scaling] %zu roads: world built in %.1f s (first update %.1f s)\n", w.roads, (now_ms() - t_build) / 1000.0, w.build_ms / 1000.0);
        roads[ki] = w.roads;
        for (int e = 0; e < 3; ++e) {
            const Series s = run_edit(w, kinds[e], std::getenv("EDIT_SCALING_REPS") ? std::atoi(std::getenv("EDIT_SCALING_REPS")) : 3);
            game[ki][e] = s.game_median();
            pooled[ki].insert(pooled[ki].end(), s.game.begin(), s.game.end());
            workers[ki].insert(workers[ki].end(), s.worker.begin(), s.worker.end());
            reprepared[ki][e] = s.reprepared;
            cover[ki][e] = s.cover_tiles;
            planned[ki][e] = s.planned;
            std::printf("[edit scaling] %zu roads, %s: game thread median %.1f ms (max %.1f), worker median %.0f ms, re-prepared %d roads, cover tiles %d\n", w.roads, names[e],
                        s.game_median(), *std::max_element(s.game.begin(), s.game.end()), s.worker_median(), s.reprepared, s.cover_tiles);
            CHECK_MESSAGE(s.game_median() <= 100.0, roads[ki], " roads, ", names[e], ": median game-thread cost ", s.game_median(), " ms");
        }
        // m2fix5c D2: the tail counts, not the median: p95 over every edit and undo (see below), warm cache (the build is outside the clock)
        const double mx = *std::max_element(pooled[ki].begin(), pooled[ki].end());
        std::printf("[edit scaling] %zu roads: %zu edits and undos, game thread p95 %.1f ms, max %.1f ms\n", roads[ki], pooled[ki].size(), Series::pct(pooled[ki], 0.95), *std::max_element(pooled[ki].begin(), pooled[ki].end()));
        CHECK_MESSAGE(mx <= 150.0, roads[ki], " roads: worst edit ", mx, " ms");
        // m2fix5c decision 1: the worker's regrade (execute: re-prepare, grade, imprint) of one edit, at 228 and 932 roads: median at most 300 ms, worst at most 500 ms
        const double wmed = Series::median(workers[ki]), wmax = *std::max_element(workers[ki].begin(), workers[ki].end());
        std::printf("[edit scaling] %zu roads: worker regrade median %.0f ms, max %.0f ms over %zu edits and undos\n", roads[ki], wmed, wmax, workers[ki].size());
        if (ki > 0) {
            CHECK_MESSAGE(wmed <= 300.0, roads[ki], " roads: median worker regrade ", wmed, " ms");
            CHECK_MESSAGE(wmax <= 500.0, roads[ki], " roads: worst worker regrade ", wmax, " ms");
        }
    }
    std::printf("[edit scaling] test wall time %.1f s\n", (now_ms() - t_start) / 1000.0);
    {   // the tail over every edit and undo of every size (54 at 3 reps), plus the worst of each size
        std::vector<double> all;
        for (auto& p : pooled) all.insert(all.end(), p.begin(), p.end());
        const double p95 = Series::pct(all, 0.95);
        std::printf("[edit scaling] all sizes: %zu edits and undos, game thread p95 %.1f ms\n", all.size(), p95);
        CHECK_MESSAGE(all.size() >= 20, "only ", all.size(), " edits sampled");
        CHECK_MESSAGE(p95 <= 100.0, "p95 game-thread cost ", p95, " ms over ", all.size(), " edits");
    }
    for (int e = 0; e < 3; ++e) {
        CHECK_MESSAGE(game[2][e] <= 1.5 * game[0][e], names[e], ": ", game[0][e], " ms at ", roads[0], " roads -> ", game[2][e], " ms at ", roads[2]);
        // the edit re-prepares the roads around it, not the network: the count may not follow the network size (hop1 / the index replaced by "all roads" fails here)
        CHECK_MESSAGE(reprepared[2][e] <= 1.5 * reprepared[1][e] + 4, names[e], ": ", reprepared[1][e], " roads re-prepared at ", roads[1], " roads -> ", reprepared[2][e], " at ", roads[2]);
        CHECK_MESSAGE(reprepared[2][e] * 4 < static_cast<int>(roads[2]), names[e], ": re-prepared ", reprepared[2][e], " of ", roads[2], " roads");
        // a far edit touches a bounded number of world_cover cells, whatever the network
        // m2fix5c D1: the samples whose walls are planned again are those within the edit's reach: a bounded count, not the length of the long roads
        CHECK_MESSAGE(planned[2][e] <= 1.5 * static_cast<double>(planned[1][e]) + 500, names[e], ": wall plans computed ", planned[1][e], " at ", roads[1], " roads -> ", planned[2][e], " at ", roads[2]);
        CHECK_MESSAGE(planned[2][e] <= 9000, names[e], ": ", planned[2][e], " wall plans computed in one edit");
        CHECK_MESSAGE(cover[2][e] <= 40, names[e], ": ", cover[2][e], " cover tiles changed");
        CHECK_MESSAGE(cover[2][e] <= cover[1][e] + 8, names[e], ": cover tiles ", cover[1][e], " -> ", cover[2][e]);
    }
}

namespace {
// Every tile of `a` equals the same tile of `b` bit for bit (the heights), and neither has a tile the other lacks.
bool same_ground(const GradedGround& a, const GradedGround& b) {
    if (a.tiles().size() != b.tiles().size()) return false;
    for (const auto& [k, t] : a.tiles()) {
        const GroundTile* o = b.tile(k);
        if (!o || o->grid.h != t.grid.h) return false;
    }
    return true;
}
}  // namespace

// m2fix5c decision 1: the regrade is restricted to what an edit can change (tight dirty boxes from each road's real reach, unchanged edges skipped), and
// the result is exactly what a full regrade of the edited network gives, after each kind of edit and after its undo. The edit's graded blocks stay few.
TEST_CASE("edit scaling: the incremental ground equals a full regrade after every edit kind, and regrades few blocks") {
    Scale w(7, false, false);
    const NodeId centre = w.node_at(w.lat(3, 3)), corner = w.node_at(w.lat(0, 0));
    REQUIRE(centre.value != 0);
    REQUIRE(corner.value != 0);
    auto fresh_matches = [&]() {
        GradedGround f(*w.bundle.terrain, w.g, GradedGroundParams{});
        f.update(*w.cache, ChangeList{});
        return same_ground(*w.gg, f);
    };
    CHECK(fresh_matches());
    int worst_blocks = 0;
    for (int kind = 0; kind < 3; ++kind) {
        if (kind == 2) {
            REQUIRE(w.road(w.lat(0, 0), w.lat(1, 1)));
        } else {
            const NodeId n = kind == 0 ? centre : corner;
            const Vec3 q = w.g.node(n)->pos;
            REQUIRE(w.st.execute(make_move_node(n, w.on(q.x + 4, q.y + 3))));
        }
        const EditCost c = w.sync();
        worst_blocks = std::max(worst_blocks, c.stat.blocks_graded);
        CHECK_MESSAGE(fresh_matches(), "edit kind ", kind, " differs from a full regrade");
        REQUIRE(w.st.undo());
        const EditCost u = w.sync();
        worst_blocks = std::max(worst_blocks, u.stat.blocks_graded);
        CHECK_MESSAGE(fresh_matches(), "undo of edit kind ", kind, " differs from a full regrade");
    }
    std::printf("[edit scaling] 7x7 lattice: most blocks graded by one edit %d\n", worst_blocks);
    // An edit at a lattice node moves about 4 arms of 90 m; its ground reaches about 25 m beyond them: some tens of 64 m blocks, not hundreds
    CHECK_MESSAGE(worst_blocks <= 60, worst_blocks, " blocks graded by one edit");
}
