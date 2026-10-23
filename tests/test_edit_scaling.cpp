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
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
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

// CPU time of the process (the timed phases run on the calling thread, so this is the game-thread cost without the load other programs put on the machine).
#ifdef _WIN32
double now_ms() {
    FILETIME c, e, k, u;
    GetThreadTimes(GetCurrentThread(), &c, &e, &k, &u);
    const auto t = [](const FILETIME& f) { return static_cast<double>((static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime) / 1e4; };
    return t(k) + t(u);
}
#else
double now_ms() {
    timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}
#endif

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
            for (int i = 0; i < k; ++i) {
                if (i > 0) REQUIRE(road(lat(i - 1, j), lat(i, j)));
                if (j > 0) REQUIRE(road(lat(i, j - 1), lat(i, j)));
            }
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

TEST_CASE("edit scaling profile" * doctest::skip(false)) {
    std::vector<int> ks{4, 11, 22};
    if (const char* e = std::getenv("EDIT_SCALING_K")) ks = {std::atoi(e)};
    for (int k : ks) {
        Scale w(k, true, std::getenv("EDIT_SCALING_SYNC") == nullptr);
        std::printf("[edit scaling] lattice %d: %zu roads (%zu long), %zu nodes, first build %.0f ms\n", k, w.roads, w.long_roads, w.g.nodes().size(), w.build_ms);
        const NodeId centre = w.node_at(w.lat(k / 2, k / 2));
        const NodeId corner = w.node_at(w.lat(0, 0));
        REQUIRE(centre.value != 0);
        REQUIRE(corner.value != 0);
        for (int rep = 0; rep < 2; ++rep) {
            const Vec3 q = w.g.node(centre)->pos;
            REQUIRE(w.st.execute(make_move_node(centre, w.on(q.x + 4, q.y + 3))));
            print_cost("centre node moved", w.roads, w.sync());
            w.cache->poll(true);
            REQUIRE(w.st.undo());
            print_cost("  undone", w.roads, w.sync());
            w.cache->poll(true);
            const Vec3 q2 = w.g.node(corner)->pos;
            REQUIRE(w.st.execute(make_move_node(corner, w.on(q2.x - 4, q2.y - 3))));
            print_cost("corner node moved", w.roads, w.sync());
            w.cache->poll(true);
            REQUIRE(w.st.undo());
            print_cost("  undone", w.roads, w.sync());
            w.cache->poll(true);
        }
    }
}
