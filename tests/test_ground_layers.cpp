// The graded-ground and structures WorldCache layers (cp/grading_layer.h, cp/structure_layer.h): a road drawn, edited,
// deleted or undone updates the ground only where it changed, bit-identically to a from-scratch build.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "cp/road_commands.h"
#include "cp/structure_layer.h"
#include "cp/test_world.h"
#include "doctest/doctest.h"
#include "portable_rng.h"

using namespace cp;

namespace {

bool verbose() {
    const char* v = std::getenv("CP_TEST_VERBOSE");
    return v && v[0] != '0';
}

double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

// Rolling hill with a cross slope (side-hill cuttings and walls) and a gully (bridge). Deterministic.
std::shared_ptr<const Heightfield> make_hill(double size = 900, double cell = 3, double cross = 0.30, double ox = 0, double oy = 0) {
    const int n = static_cast<int>(size / cell) + 1;
    auto hf = std::make_shared<Heightfield>(Vec2{ox - size / 2, oy - size / 2}, cell, n, n);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const double x = -size / 2 + i * cell, y = -size / 2 + j * cell;  // the hill is the same wherever the world is placed
            const double gx = (x - 60) / 16.0;
            const double h = cross * y + 4.0 * std::sin(x / 38.0) + 3.0 * std::cos(x / 70.0 + y / 55.0) - 9.0 * std::exp(-gx * gx);
            hf->set(i, j, static_cast<float>(h));
        }
    return hf;
}

std::shared_ptr<const Heightfield> make_flat(double z, double size = 900) {
    const int n = static_cast<int>(size / 10) + 1;
    return std::make_shared<Heightfield>(Vec2{-size / 2, -size / 2}, 10.0, n, n, static_cast<float>(z));
}

struct GNet {
    std::shared_ptr<const RegionPack> region;
    std::shared_ptr<const Heightfield> hf;
    std::shared_ptr<GroundLayerConfig> cfg;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    std::unique_ptr<WorldCache> cache;

    explicit GNet(std::shared_ptr<const Heightfield> terrain, double tile = 128, int block = 64, bool structures = true) : hf(std::move(terrain)) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        region = std::make_shared<const RegionPack>(*p);
        g.set_region(region);
        cfg = std::make_shared<GroundLayerConfig>();
        cfg->natural = hf;
        cfg->block_cells = block;
        cfg->structures = structures;
        WorldCacheParams params;
        params.tile_size = tile;
        params.generate_markings = false;
        params.generate_street_lights = false;
        params.ground = cfg;
        cache = std::make_unique<WorldCache>(g, region, nullptr, params);
        REQUIRE(cache->layer_errors().empty());
    }

    double gz(double x, double y) const { return hf->height(x, y); }
    Vec3 on_ground(double x, double y, double dz = 0) const { return {x, y, gz(x, y) + dz}; }

    EdgeId road(Vec3 a, Vec3 b, const char* type = "residential", NodeId na = {}, NodeId nb = {}, std::vector<Vec3> mid = {}) {
        DrawRoadSpec s;
        s.road_type = type;
        s.start.pos = a;
        s.end.pos = b;
        s.start.existing_node = na;
        s.end.existing_node = nb;
        s.interior = std::move(mid);
        const std::size_t before = g.edges().size();
        if (!st.execute(make_draw_road(s)) || g.edges().size() <= before) return {};
        return g.edges().rbegin()->first;
    }
    ChangeList update() { return cache->update(); }
};

template <class T>
std::map<TileKey, std::shared_ptr<const T>> snapshot(const WorldCache& c, std::string_view layer) {
    std::map<TileKey, std::shared_ptr<const T>> m;
    for (const TileKey& t : c.tiles(layer)) m[t] = c.tile<T>(layer, t);
    return m;
}

// Empty when both caches hold bit-identical tiles of the two earthworks layers, else the first difference.
std::string diff_layers(const WorldCache& a, const WorldCache& b) {
    {
        const auto ma = snapshot<GradedGround>(a, kLayerGradedGround), mb = snapshot<GradedGround>(b, kLayerGradedGround);
        if (ma.size() != mb.size()) return "graded tile count " + std::to_string(ma.size()) + " vs " + std::to_string(mb.size());
        for (const auto& [t, x] : ma) {
            const auto it = mb.find(t);
            if (it == mb.end()) return "graded tile missing " + std::to_string(t.i) + "," + std::to_string(t.j);
            if (!same_content(*x, *it->second)) return "graded tile differs " + std::to_string(t.i) + "," + std::to_string(t.j);
        }
    }
    {
        const auto ma = snapshot<MeshChunk>(a, kLayerStructures), mb = snapshot<MeshChunk>(b, kLayerStructures);
        if (ma.size() != mb.size()) return "structure tile count " + std::to_string(ma.size()) + " vs " + std::to_string(mb.size());
        for (const auto& [t, x] : ma) {
            const auto it = mb.find(t);
            if (it == mb.end()) return "structure tile missing " + std::to_string(t.i) + "," + std::to_string(t.j);
            if (!same_content(*x, *it->second)) return "structure tile differs " + std::to_string(t.i) + "," + std::to_string(t.j);
        }
    }
    return "";
}

// Incremental state == a cache built from scratch on the same graph.
bool matches_fresh(GNet& n, std::string* why = nullptr) {
    WorldCache fresh(n.g, n.region, nullptr, n.cache->params());
    fresh.rebuild_all();
    const std::string d = diff_layers(*n.cache, fresh);
    if (why) *why = d;
    if (!d.empty()) MESSAGE("incremental differs from rebuild: " << d);
    return d.empty();
}

}  // namespace

TEST_CASE("ground layers: registered by WorldCacheParams::ground, errors reported") {
    GNet n(make_flat(20));
    const auto names = n.cache->layer_names();
    CHECK(std::find(names.begin(), names.end(), "graded_ground") != names.end());
    CHECK(std::find(names.begin(), names.end(), "structures") != names.end());
    // invalid: block does not divide the tile
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE(p);
    RoadGraph g;
    auto cfg = std::make_shared<GroundLayerConfig>();
    cfg->natural = make_flat(0);
    cfg->block_cells = 100;  // 256 texels per 128 m tile
    WorldCacheParams params;
    params.tile_size = 128;
    params.ground = cfg;
    WorldCache c(g, std::make_shared<const RegionPack>(*p), nullptr, params);
    CHECK(c.layer_errors().size() == 1);
    const auto cn = c.layer_names();
    CHECK(std::find(cn.begin(), cn.end(), "graded_ground") == cn.end());
}

TEST_CASE("ground layers: a drawn road grades the ground under it") {
    GNet n(make_flat(20));
    REQUIRE(n.road({-100, 5, 20}, {100, 5, 20}).valid());
    const ChangeList cl = n.update();
    const LayerChanges* lc = cl.find(kLayerGradedGround);
    REQUIRE(lc);
    CHECK(!lc->added.empty());
    const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
    REQUIRE(st);
    const TileKey t = tile_of({0, 5}, 128);
    const auto g = n.cache->tile<GradedGround>(kLayerGradedGround, t);
    REQUIRE(g);
    CHECK(g->nx == 257);
    // The texel at the road centre is road footprint at formation level; 40 m off the road it is natural ground.
    const auto texel = [&](double x, double y) {
        const int i = static_cast<int>(std::lround((x - g->origin.x) / g->res)), j = static_cast<int>(std::lround((y - g->origin.y) / g->res));
        return static_cast<std::size_t>(j) * static_cast<std::size_t>(g->nx) + static_cast<std::size_t>(i);
    };
    CHECK(g->footprint[texel(10, 5)] == 1);
    CHECK(g->height[texel(10, 5)] == doctest::Approx(20 - st->params->formation_drop).epsilon(1e-5));
    CHECK(g->footprint[texel(10, 45)] == 0);
    CHECK(g->height[texel(10, 45)] == doctest::Approx(20.0).epsilon(1e-6));
    CHECK(matches_fresh(n));
    // No road, no tiles.
    CHECK(n.cache->tiles(kLayerGradedGround).size() > 0);
    CHECK(n.st.undo());
    n.update();
    CHECK(n.cache->tiles(kLayerGradedGround).empty());
    CHECK(n.cache->tiles(kLayerStructures).empty());
}

namespace {

bool has_surface(const WorldCache& c, const char* surface) {
    for (const TileKey& t : c.tiles(kLayerStructures)) {
        const auto m = c.tile<MeshChunk>(kLayerStructures, t);
        if (m && m->surfaces.count(surface)) return true;
    }
    return false;
}

}  // namespace

TEST_CASE("ground layers: scripted edits on hilly ground equal a rebuild (draw, bridge, junction, move, delete, undo, redo)") {
    GNet n(make_hill());
    const auto step = [&](const char* what) {
        n.update();
        std::string why;
        const bool ok = matches_fresh(n, &why);
        CHECK_MESSAGE(ok, what << ": " << why);
        if (verbose()) std::fprintf(stderr, "[ground layers] %-28s graded tiles %zu, structure tiles %zu\n", what, n.cache->tiles(kLayerGradedGround).size(), n.cache->tiles(kLayerStructures).size());
    };
    const EdgeId a = n.road(n.on_ground(-120, 0), n.on_ground(120, 0), "b_road");
    REQUIRE(a.valid());
    step("draw A");
    // The cross slope forces cuttings and fills with walls on this side hill; the gully at x = 60 gets a bridge.
    const Edge* ea = n.g.edge(a);
    REQUIRE(ea);
    const double len = ea->horizontal.length();
    REQUIRE(n.st.execute(make_set_structure_span(a, len * (60 - 22 + 120) / 240, len * (60 + 22 + 120) / 240, StructureKind::Bridge)));
    step("bridge over the gully");
    CHECK(has_surface(*n.cache, structure_surface::concrete));
    const EdgeId b = n.road({}, n.on_ground(130, 140), "residential", n.g.edge(a)->b);
    REQUIRE(b.valid());
    step("draw B from A's end (junction)");
    const EdgeId c = n.road(n.on_ground(-100, -150), n.on_ground(100, -125), "residential");
    REQUIRE(c.valid());
    step("draw C (separate)");
    {   // a full rebuild of an up-to-date cache changes no tile and bumps no version
        std::map<TileKey, std::uint64_t> ver;
        for (const TileKey& t : n.cache->tiles(kLayerGradedGround)) ver[t] = n.cache->tile_version(kLayerGradedGround, t);
        const ChangeList rb = n.cache->rebuild_all();
        for (const auto layer : {kLayerGradedGround, kLayerStructures}) {
            const LayerChanges* lc = rb.find(layer);
            CHECK((!lc || lc->tiles_empty()));
        }
        for (const auto& [t, v] : ver) CHECK(n.cache->tile_version(kLayerGradedGround, t) == v);
    }
    REQUIRE(n.st.execute(make_move_node(n.g.edge(a)->a, n.on_ground(-120, 25))));
    step("move A's start");
    REQUIRE(n.st.undo());
    step("undo move");
    REQUIRE(n.st.redo());
    step("redo move");
    REQUIRE(n.st.execute(make_delete_edge(b)));
    step("delete B");
    REQUIRE(n.st.undo());
    step("undo delete");
    while (n.st.undo()) step("undo");
    CHECK(n.cache->tiles(kLayerGradedGround).empty());
    CHECK(n.cache->tiles(kLayerStructures).empty());
}

TEST_CASE("ground layers: walls and bridges appear on the structures layer") {
    GNet n(make_hill(900, 3, 0.45));
    const EdgeId a = n.road(n.on_ground(-120, 0), n.on_ground(120, 0), "b_road");
    REQUIRE(a.valid());
    const double len = n.g.edge(a)->horizontal.length();
    REQUIRE(n.st.execute(make_set_structure_span(a, len * 0.62, len * 0.80, StructureKind::Bridge)));
    n.update();
    CHECK(has_surface(*n.cache, structure_surface::concrete));
    CHECK(has_surface(*n.cache, structure_surface::wall));
    CHECK(matches_fresh(n));
}

TEST_CASE("ground layers: a tunnel gives bores on the ground tiles and a lining on the structures layer, and removing it takes them away") {
    GNet n(make_hill(900, 3, 0.10));
    const EdgeId a = n.road(n.on_ground(-120, 0, 14), n.on_ground(120, 0, 14), "b_road");  // 14 m above the ground at both ends: the middle is in cutting
    REQUIRE(a.valid());
    const double len = n.g.edge(a)->horizontal.length();
    REQUIRE(n.st.execute(make_set_structure_span(a, len * 0.35, len * 0.65, StructureKind::Tunnel)));
    n.update();
    std::size_t bores = 0;
    for (const TileKey& t : n.cache->tiles(kLayerGradedGround))
        for (const GradedBore& b : n.cache->tile<GradedGround>(kLayerGradedGround, t)->bores) {
            ++bores;
            CHECK(b.edge == a);
            CHECK(b.volume.st.size() >= 10);
        }
    CHECK(bores >= 1);
    CHECK(has_surface(*n.cache, structure_surface::lining));
    CHECK(matches_fresh(n));
    REQUIRE(n.st.execute(make_set_structure_span(a, 0, len, StructureKind::Ground)));
    n.update();
    for (const TileKey& t : n.cache->tiles(kLayerGradedGround)) CHECK(n.cache->tile<GradedGround>(kLayerGradedGround, t)->bores.empty());
    CHECK(!has_surface(*n.cache, structure_surface::lining));
    CHECK(matches_fresh(n));
}

TEST_CASE("ground layers: an edit that changes nothing changes no tile") {
    GNet n(make_hill());
    const EdgeId a = n.road(n.on_ground(-120, 0), n.on_ground(120, 0), "b_road");
    REQUIRE(a.valid());
    n.update();
    const auto before = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
    std::map<TileKey, std::uint64_t> ver;
    for (const auto& [t, x] : before) ver[t] = n.cache->tile_version(kLayerGradedGround, t);
    REQUIRE(n.st.execute(make_move_node(n.g.edge(a)->a, n.g.node(n.g.edge(a)->a)->pos)));  // same place: the edge is refitted to the same curve
    const ChangeList cl = n.update();
    const LayerChanges* lc = cl.find(kLayerGradedGround);
    CHECK((!lc || lc->tiles_empty()));
    const LayerChanges* ls = cl.find(kLayerStructures);
    CHECK((!ls || ls->tiles_empty()));
    for (const auto& [t, v] : ver) {
        CHECK(n.cache->tile_version(kLayerGradedGround, t) == v);
        CHECK(n.cache->tile<GradedGround>(kLayerGradedGround, t) == before.at(t));
    }
    CHECK(matches_fresh(n));
}

TEST_CASE("ground layers: GradedGround::sample is the bilinear height of the texels") {
    GNet n(make_flat(20));
    REQUIRE(n.road({-100, 5, 20}, {100, 5, 20}).valid());
    n.update();
    const auto g = n.cache->tile<GradedGround>(kLayerGradedGround, tile_of({0, 5}, 128));
    REQUIRE(g);
    const auto h = [&](int i, int j) { return static_cast<double>(g->height[static_cast<std::size_t>(j) * static_cast<std::size_t>(g->nx) + static_cast<std::size_t>(i)]); };
    for (const auto& [i, j] : {std::pair{10, 20}, std::pair{128, 128}, std::pair{255, 3}}) {
        const double x = g->origin.x + i * g->res, y = g->origin.y + j * g->res;
        CHECK(g->sample(x, y) == doctest::Approx(h(i, j)).epsilon(1e-9));
        CHECK(g->sample(x + g->res / 2, y) == doctest::Approx((h(i, j) + h(i + 1, j)) / 2).epsilon(1e-9));
        CHECK(g->sample(x + g->res / 2, y + g->res / 2) == doctest::Approx((h(i, j) + h(i + 1, j) + h(i, j + 1) + h(i + 1, j + 1)) / 4).epsilon(1e-9));
    }
}

TEST_CASE("ground layers: undo restores the graded ground bit for bit, and only the tiles of the edit change") {
    GNet n(make_hill());
    const EdgeId a = n.road(n.on_ground(-120, 0), n.on_ground(120, 0), "b_road");
    REQUIRE(a.valid());
    const EdgeId far = n.road(n.on_ground(-60, 300), n.on_ground(100, 330), "residential");
    REQUIRE(far.valid());
    n.update();
    const auto before_g = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
    const auto before_s = snapshot<MeshChunk>(*n.cache, kLayerStructures);
    std::map<TileKey, GradedGround> deep;  // a private copy: published snapshots are never modified afterwards
    for (const auto& [t, x] : before_g) deep[t] = *x;
    std::map<TileKey, std::uint64_t> ver;
    for (const auto& [t, x] : before_g) ver[t] = n.cache->tile_version(kLayerGradedGround, t);

    // Edit road A: only the tiles near A change; the far road's tiles keep their snapshot and version.
    REQUIRE(n.st.execute(make_move_node(n.g.edge(a)->a, n.on_ground(-120, 30))));
    const ChangeList cl = n.update();
    const LayerChanges* lc = cl.find(kLayerGradedGround);
    REQUIRE(lc);
    CHECK(!lc->changed.empty());
    for (const TileVersion& tv : lc->changed) CHECK(tv.tile.j <= 0);  // tiles near y = 300 are not touched
    for (const auto& [t, x] : before_g)
        if (t.j >= 2) {
            CHECK(n.cache->tile<GradedGround>(kLayerGradedGround, t) == x);  // the same snapshot object
            CHECK(n.cache->tile_version(kLayerGradedGround, t) == ver[t]);
        }
    CHECK(matches_fresh(n));
    for (const auto& [t, x] : before_g) CHECK(same_content(*x, deep[t]));  // the held snapshot is untouched by the update

    REQUIRE(n.st.undo());
    n.update();
    const auto after_g = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
    const auto after_s = snapshot<MeshChunk>(*n.cache, kLayerStructures);
    REQUIRE(after_g.size() == before_g.size());
    for (const auto& [t, x] : before_g) {
        REQUIRE(after_g.count(t));
        CHECK(same_content(*x, *after_g.at(t)));  // bit-identical heightfield and footprint
    }
    REQUIRE(after_s.size() == before_s.size());
    for (const auto& [t, x] : before_s) {
        REQUIRE(after_s.count(t));
        CHECK(same_content(*x, *after_s.at(t)));
    }
    // Draw then undo a third road: back to the same ground, and its tiles are gone again.
    const EdgeId c = n.road(n.on_ground(-100, -150), n.on_ground(100, -125), "residential");
    REQUIRE(c.valid());
    n.update();
    CHECK(n.cache->tiles(kLayerGradedGround).size() > before_g.size());
    REQUIRE(n.st.undo());
    n.update();
    const auto back = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
    REQUIRE(back.size() == before_g.size());
    for (const auto& [t, x] : before_g) CHECK(same_content(*x, *back.at(t)));
}

namespace {

struct Texel {
    float h = 0;
    std::uint8_t fp = 0;
    friend bool operator==(const Texel& a, const Texel& b) { return std::memcmp(&a.h, &b.h, sizeof(float)) == 0 && a.fp == b.fp; }
};

// The texel at tile-local (i, j) of a snapshot map, or natural ground / free where the layer has no tile.
Texel texel_of(const std::map<TileKey, std::shared_ptr<const GradedGround>>& m, const Heightfield& hf, TileKey t, double ts, double res, int i, int j) {
    const auto it = m.find(t);
    if (it != m.end()) {
        const GradedGround& g = *it->second;
        const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(g.nx) + static_cast<std::size_t>(i);
        return {g.height[o], g.footprint[o]};
    }
    return {static_cast<float>(hf.height(static_cast<double>(t.i) * ts + i * res, static_cast<double>(t.j) * ts + j * res)), 0};
}

// Every texel that differs between the ground before an edit and the ground a from-scratch build gives afterwards lies
// in an influence box of the edit grown by the smoothing halo. Returns the number of differing texels; `outside` gets
// the number of those not inside any such box.
std::size_t check_dirty_bound(GNet& n, const std::map<TileKey, std::shared_ptr<const GradedGround>>& before, std::size_t* outside) {
    const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
    REQUIRE(st);
    WorldCache fresh(n.g, n.region, nullptr, n.cache->params());
    fresh.rebuild_all();
    const auto after = snapshot<GradedGround>(fresh, kLayerGradedGround);
    std::set<TileKey> tiles;
    for (const auto& [t, x] : before) tiles.insert(t);
    for (const auto& [t, x] : after) tiles.insert(t);
    const double ts = st->tile_size, res = st->res, halo = st->halo_m + res;
    const int N = static_cast<int>(std::lround(ts / res));
    std::size_t differing = 0;
    *outside = 0;
    for (const TileKey& t : tiles)
        for (int j = 0; j <= N; ++j)
            for (int i = 0; i <= N; ++i) {
                if (texel_of(before, *n.hf, t, ts, res, i, j) == texel_of(after, *n.hf, t, ts, res, i, j)) continue;
                ++differing;
                const double x = static_cast<double>(t.i) * ts + i * res, y = static_cast<double>(t.j) * ts + j * res;
                bool in = false;
                for (const Box2& b : st->influence_dirty)
                    if (x >= b.x0 - halo && x <= b.x1 + halo && y >= b.y0 - halo && y <= b.y1 + halo) {
                        in = true;
                        break;
                    }
                if (!in) ++*outside;
            }
    return differing;
}

}  // namespace

TEST_CASE("ground layers: no texel outside the dirty set changes (influence boxes + smoothing halo)") {
    GNet n(make_hill());
    const auto edit = [&](const char* what, auto&& fn) {
        n.update();
        const auto before = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
        fn();
        n.update();
        std::size_t outside = 0;
        const std::size_t diff = check_dirty_bound(n, before, &outside);
        CHECK_MESSAGE(outside == 0, what << ": " << outside << " of " << diff << " changed texels lie outside the dirty set");
        if (verbose()) std::fprintf(stderr, "[ground layers] dirty bound %-22s changed texels %zu, outside the set %zu\n", what, diff, outside);
        return diff;
    };
    EdgeId a, b;
    CHECK(edit("draw A", [&] { a = n.road(n.on_ground(-120, 0), n.on_ground(120, 0), "b_road"); }) > 0);
    CHECK(edit("draw C far", [&] { n.road(n.on_ground(-60, 260), n.on_ground(100, 290), "residential"); }) > 0);
    CHECK(edit("draw B at the end of A", [&] { b = n.road({}, n.on_ground(130, 140), "residential", n.g.edge(a)->b); }) > 0);
    CHECK(edit("move the start of A", [&] { n.st.execute(make_move_node(n.g.edge(a)->a, n.on_ground(-120, 25))); }) > 0);
    CHECK(edit("bridge on A", [&] {
        const double len = n.g.edge(a)->horizontal.length();
        n.st.execute(make_set_structure_span(a, len * 0.55, len * 0.72, StructureKind::Bridge));
    }) > 0);
    CHECK(edit("delete B", [&] { n.st.execute(make_delete_edge(b)); }) > 0);
    CHECK(edit("undo delete", [&] { n.st.undo(); }) > 0);
}

TEST_CASE("ground layers: tile results do not depend on the block size or the order tiles are built; seams match") {
    const auto hf = make_hill();
    std::map<int, std::unique_ptr<GNet>> nets;
    for (const int block : {32, 64, 128, 256}) {
        auto net = std::make_unique<GNet>(hf, 128, block);
        net->road(net->on_ground(-120, 0), net->on_ground(120, 0), "b_road");
        net->road(net->on_ground(-100, -150), net->on_ground(100, -125), "residential");
        const EdgeId a = net->g.edges().begin()->first;
        const double len = net->g.edge(a)->horizontal.length();
        net->st.execute(make_set_structure_span(a, len * 0.55, len * 0.72, StructureKind::Bridge));
        net->update();
        nets[block] = std::move(net);
    }
    // Tiles are 256 texels: block 256 grades a tile in one piece, 32 in 64 pieces with other halos and another order.
    for (const int block : {32, 64, 128}) {
        const std::string d = diff_layers(*nets[block]->cache, *nets[256]->cache);
        CHECK_MESSAGE(d.empty(), "block " << block << " vs 256: " << d);
    }
    // Seams: the last row / column of a tile is the first row / column of its east / north neighbour, bit for bit.
    const auto m = snapshot<GradedGround>(*nets[64]->cache, kLayerGradedGround);
    std::size_t seams = 0;
    for (const auto& [t, g] : m) {
        const auto e = m.find({t.i + 1, t.j});
        if (e != m.end()) {
            ++seams;
            for (int j = 0; j < g->ny; ++j) {
                const std::size_t a = static_cast<std::size_t>(j) * static_cast<std::size_t>(g->nx) + static_cast<std::size_t>(g->nx - 1),
                                  b = static_cast<std::size_t>(j) * static_cast<std::size_t>(g->nx);
                CHECK(std::memcmp(&g->height[a], &e->second->height[b], sizeof(float)) == 0);
                CHECK(g->footprint[a] == e->second->footprint[b]);
            }
        }
        const auto u = m.find({t.i, t.j + 1});
        if (u != m.end()) {
            ++seams;
            for (int i = 0; i < g->nx; ++i) {
                const std::size_t a = static_cast<std::size_t>(g->ny - 1) * static_cast<std::size_t>(g->nx) + static_cast<std::size_t>(i);
                CHECK(std::memcmp(&g->height[a], &u->second->height[static_cast<std::size_t>(i)], sizeof(float)) == 0);
                CHECK(g->footprint[a] == u->second->footprint[static_cast<std::size_t>(i)]);
            }
        }
    }
    CHECK(seams >= 4);
}

TEST_CASE("ground layers: a street grid is one cluster, an edit re-prepares it, the result equals a rebuild") {
    GNet n(make_hill(900, 3, 0.12));
    constexpr int K = 4;
    constexpr double S = 70;
    std::map<std::pair<int, int>, NodeId> node;
    const auto pos = [&](int i, int j) { return n.on_ground(-105 + i * S, -105 + j * S); };
    const auto link = [&](int i0, int j0, int i1, int j1) {
        const auto a = node.find({i0, j0}), b = node.find({i1, j1});
        const EdgeId e = n.road(pos(i0, j0), pos(i1, j1), "residential", a == node.end() ? NodeId{} : a->second, b == node.end() ? NodeId{} : b->second);
        REQUIRE(e.valid());
        node[{i0, j0}] = n.g.edge(e)->a;
        node[{i1, j1}] = n.g.edge(e)->b;
    };
    for (int j = 0; j < K; ++j)
        for (int i = 0; i < K; ++i) {
            if (i + 1 < K) link(i, j, i + 1, j);
            if (j + 1 < K) link(i, j, i, j + 1);
        }
    const double t0 = now_ms();
    n.update();
    const double t_build = now_ms() - t0;
    const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
    REQUIRE(st);
    const std::size_t roads = n.g.edges().size();
    CHECK(roads == 24);
    CHECK(matches_fresh(n));
    const auto before = snapshot<GradedGround>(*n.cache, kLayerGradedGround);
    const double t1 = now_ms();
    REQUIRE(n.st.execute(make_move_node(node[{1, 1}], n.on_ground(-105 + S + 8, -105 + S - 6))));
    n.update();
    const double t_edit = now_ms() - t1;
    {   // a dense grid exercises the neighbour rule of the dirty region: nothing outside it may change
        std::size_t outside = 0;
        const std::size_t diff = check_dirty_bound(n, before, &outside);
        CHECK(diff > 0);
        CHECK_MESSAGE(outside == 0, outside << " of " << diff << " changed texels lie outside the dirty set");
    }
    const std::size_t cluster = st->cluster.size();
    if (verbose())
        std::fprintf(stderr, "[ground layers] street grid %zu roads: first build %.0f ms, one moved node: cluster %zu roads, prepare %.1f ms, tiles %.1f ms (%zu blocks graded), total %.0f ms\n", roads,
                     t_build, cluster, st->stats.prepare_ms, st->stats.tiles_ms, st->stats.blocks_graded, t_edit);
    CHECK(cluster >= 4);  // the four streets at the node and their neighbours
    CHECK(matches_fresh(n));
    REQUIRE(n.st.undo());
    n.update();
    CHECK(matches_fresh(n));
}

TEST_CASE("ground layers: fuzz, random draws, deletes, moves, bridges, undo and redo equal a rebuild at every step") {
    // seeds 5 and 6 pack the roads into 160 m so that most of them overlap (clusters of several roads, crossings, medians)
    for (const std::uint64_t seed : {7ull, 21ull, 99ull, 5ull, 6ull}) {
        const bool dense = seed < 10;
        const double ext = dense ? 80 : 200;
        GNet n(make_hill(900, 3, 0.20));
        PortableRng rng{seed};
        const auto rp = [&](double lo, double hi) { return rng.uniform(lo, hi); };
        std::size_t max_cluster = 0;
        for (int step = 0; step < 16; ++step) {
            const int op = static_cast<int>(rng.uniform(0, 10));
            std::string what;
            if (op <= 4 || n.g.edges().empty()) {
                const bool attach = !n.g.nodes().empty() && rng.uniform(0, 1) < 0.5;
                const Vec3 a = n.on_ground(rp(-ext, ext), rp(-ext, ext));
                NodeId na;
                Vec3 start = a;
                if (attach) {
                    auto it = n.g.nodes().begin();
                    std::advance(it, static_cast<long>(rng.uniform(0, static_cast<double>(n.g.nodes().size()) - 0.01)));
                    na = it->first;
                    start = it->second.pos;
                }
                const double ang = rp(0, 6.2831853), len = dense ? rp(40, 100) : rp(60, 160);
                const Vec3 b = n.on_ground(std::clamp(start.x + len * std::cos(ang), -ext - 100, ext + 100), std::clamp(start.y + len * std::sin(ang), -ext - 100, ext + 100));
                what = "draw";
                n.road(start, b, rng.uniform(0, 1) < 0.5 ? "residential" : "b_road", na);
            } else if (op == 5 && !n.g.edges().empty()) {
                auto it = n.g.edges().begin();
                std::advance(it, static_cast<long>(rng.uniform(0, static_cast<double>(n.g.edges().size()) - 0.01)));
                what = "delete";
                n.st.execute(make_delete_edge(it->first));
            } else if (op == 6 && !n.g.nodes().empty()) {
                auto it = n.g.nodes().begin();
                std::advance(it, static_cast<long>(rng.uniform(0, static_cast<double>(n.g.nodes().size()) - 0.01)));
                what = "move node";
                n.st.execute(make_move_node(it->first, n.on_ground(it->second.pos.x + rp(-25, 25), it->second.pos.y + rp(-25, 25))));
            } else if (op == 7 && !n.g.edges().empty()) {
                auto it = n.g.edges().begin();
                std::advance(it, static_cast<long>(rng.uniform(0, static_cast<double>(n.g.edges().size()) - 0.01)));
                const double len = it->second.horizontal.length(), s0 = rp(0.1, 0.5) * len;
                what = "bridge";
                n.st.execute(make_set_structure_span(it->first, s0, s0 + rp(0.15, 0.4) * len, rng.uniform(0, 1) < 0.7 ? StructureKind::Bridge : StructureKind::Tunnel));
            } else if (op == 8) {
                what = "undo";
                n.st.undo();
            } else {
                what = "redo";
                n.st.redo();
            }
            n.update();
            max_cluster = std::max(max_cluster, n.cache->layer_state<GradingState>(kLayerGradedGround)->cluster.size());
            std::string why;
            const bool ok = matches_fresh(n, &why);
            CHECK_MESSAGE(ok, "seed " << seed << " step " << step << " (" << what << "): " << why);
            if (!ok) break;
        }
        if (verbose()) std::fprintf(stderr, "[ground layers] fuzz seed %llu: %zu roads at the end, largest cluster %zu\n", static_cast<unsigned long long>(seed), n.g.edges().size(), max_cluster);
        if (dense) CHECK(max_cluster >= 3);  // the dense scenes really do build multi-road clusters
    }
}

TEST_CASE("ground layers: 20 km from the origin (negative and large tile keys) behaves the same") {
    GNet n(make_hill(900, 3, 0.30, 21000, -33000));
    const double X = 21000, Y = -33000;
    const EdgeId a = n.road(n.on_ground(X - 120, Y), n.on_ground(X + 120, Y), "b_road");
    REQUIRE(a.valid());
    const double len = n.g.edge(a)->horizontal.length();
    REQUIRE(n.st.execute(make_set_structure_span(a, len * 0.62, len * 0.80, StructureKind::Bridge)));
    n.update();
    REQUIRE(n.cache->tiles(kLayerGradedGround).size() >= 4);
    const TileKey t = tile_of({X, Y}, 128);
    CHECK(t.i > 100);
    CHECK(t.j < -200);
    const auto g = n.cache->tile<GradedGround>(kLayerGradedGround, t);
    REQUIRE(g);
    const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
    const int i = static_cast<int>(std::lround((X - g->origin.x) / g->res)), j = static_cast<int>(std::lround((Y - g->origin.y) / g->res));
    const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(g->nx) + static_cast<std::size_t>(i);
    CHECK(g->footprint[o] == 1);
    const Vec3 mid = edge_point(*n.g.edge(a), len / 2);  // the road surface at the centre of the drawn road
    CHECK(std::abs(mid.x - X) < 0.5);
    CHECK(g->height[o] == doctest::Approx(mid.z - st->params->formation_drop).epsilon(1e-4));
    CHECK(matches_fresh(n));
    REQUIRE(n.st.undo());
    n.update();
    REQUIRE(n.st.undo());
    n.update();
    CHECK(n.cache->tiles(kLayerGradedGround).empty());
}

TEST_CASE("ground layers: another texel size (1 m) and tile size (200 m) are honoured and still equal a rebuild") {
    auto hf = make_hill();
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE(p);
    auto region = std::make_shared<const RegionPack>(*p);
    RoadGraph g;
    g.set_region(region);
    CommandStack<RoadGraph> st(g);
    auto cfg = std::make_shared<GroundLayerConfig>();
    cfg->natural = hf;
    cfg->res = 1.0;
    cfg->block_cells = 40;
    WorldCacheParams params;
    params.tile_size = 200;
    params.generate_markings = false;
    params.generate_street_lights = false;
    params.ground = cfg;
    WorldCache cache(g, region, nullptr, params);
    REQUIRE(cache.layer_errors().empty());
    DrawRoadSpec s;
    s.road_type = "b_road";
    s.start.pos = {-120, 0, hf->height(-120, 0)};
    s.end.pos = {120, 0, hf->height(120, 0)};
    REQUIRE(st.execute(make_draw_road(s)));
    cache.update();
    const auto tiles = cache.tiles(kLayerGradedGround);
    REQUIRE(!tiles.empty());
    const auto t0 = cache.tile<GradedGround>(kLayerGradedGround, tiles.front());
    CHECK(t0->nx == 201);
    CHECK(t0->res == 1.0);
    WorldCache fresh(g, region, nullptr, params);
    fresh.rebuild_all();
    CHECK(diff_layers(cache, fresh).empty());
    // the halo is grading's own: (iterations + margin / res + 2) texels
    const auto* gs = cache.layer_state<GradingState>(kLayerGradedGround);
    CHECK(gs->halo_m == doctest::Approx((gs->params->relax_iters + std::ceil(gs->params->relax_margin / 1.0) + 2) * 1.0));
}

TEST_CASE("ground layers: a dual carriageway pair (medians), edits equal a rebuild") {
    GNet n(make_hill(900, 3, 0.18));
    DrawRoadSpec east, west;
    east.road_type = west.road_type = "a_road_dual";
    east.one_way = west.one_way = true;
    east.start.pos = n.on_ground(-130, 0);
    east.end.pos = n.on_ground(130, 0);
    west.start.pos = n.on_ground(130, 13);
    west.end.pos = n.on_ground(-130, 13);
    REQUIRE(n.st.execute(make_draw_road(east)));
    n.update();
    CHECK(matches_fresh(n));
    REQUIRE(n.st.execute(make_draw_road(west)));
    n.update();
    CHECK(matches_fresh(n));
    {   // the pair really is a dual carriageway to the grading: some station faces its partner
        const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
        std::size_t faces = 0;
        for (const auto& [id, r] : st->roads)
            for (const RoadSample& q : r.samples) faces += (q.mL || q.mR) ? 1 : 0;
        CHECK(faces > 20);
        CHECK(st->cluster.size() == 2);
    }
    const EdgeId first = n.g.edges().begin()->first;
    REQUIRE(n.st.execute(make_move_node(n.g.edge(first)->b, n.on_ground(130, -6))));
    n.update();
    CHECK(matches_fresh(n));
    REQUIRE(n.st.undo());
    n.update();
    CHECK(matches_fresh(n));
    REQUIRE(n.st.undo());
    n.update();
    CHECK(matches_fresh(n));
}

TEST_CASE("ground layers: update budget, a 300 m road on flat and on hilly ground") {
    TestWorldParams wp;
    wp.size_m = 1200;
    wp.cell_m = 4;
    const TestWorldBundle w = make_test_world(wp);
    // Candidate 300 m lines (east-west): the flattest and the roughest by deviation of the ground from the straight profile.
    struct Line { double x0, y0, rough; };
    Line flat{0, 0, 1e9}, hilly{0, 0, -1};
    for (double y = -450; y <= 450; y += 75)
        for (double x = -450; x <= 150; x += 100) {
            const double z0 = w.terrain->height(x, y), z1 = w.terrain->height(x + 300, y);
            double dev = 0;
            for (int k = 0; k <= 30; ++k) dev = std::max(dev, std::abs(w.terrain->height(x + k * 10.0, y) - (z0 + (z1 - z0) * k / 30.0)));
            if (dev < flat.rough) flat = {x, y, dev};
            if (dev > hilly.rough) hilly = {x, y, dev};
        }
    for (int pass = 0; pass < 2; ++pass) {
        const Line& l = pass == 0 ? flat : hilly;
        GNet n(w.terrain, 256, 128);  // production tile size and block
        n.update();
        const auto* st = n.cache->layer_state<GradingState>(kLayerGradedGround);
        REQUIRE(st);
        const char* kind = pass == 0 ? "flat " : "hilly";
        const auto run = [&](const char* what, auto&& fn, bool tileprint = true) {
            const double t0 = now_ms();
            fn();
            const ChangeList cl = n.update();
            const double ms = now_ms() - t0;
            const LayerChanges* lc = cl.find(kLayerGradedGround);
            std::fprintf(stderr, "[ground layers budget] %s ground (max deviation %4.1f m) %-12s %7.1f ms total: prepare %6.1f, tiles %7.1f (%zu blocks graded, %zu natural), cluster %zu road(s); graded tiles added %zu changed %zu removed %zu\n", kind, l.rough, what, ms, st->stats.prepare_ms, st->stats.tiles_ms,
                         st->stats.blocks_graded, st->stats.blocks_natural, st->stats.cluster_roads, lc ? lc->added.size() : 0, lc ? lc->changed.size() : 0, lc ? lc->removed.size() : 0);
            (void)tileprint;
            return ms;
        };
        EdgeId e;
        const double draw = run("draw 300 m", [&] { e = n.road(n.on_ground(l.x0, l.y0), n.on_ground(l.x0 + 300, l.y0), "b_road"); });
        REQUIRE(e.valid());
        const double mv = run("move end 8 m", [&] { n.st.execute(make_move_node(n.g.edge(e)->b, n.on_ground(l.x0 + 300, l.y0 + 8))); });
        const double un = run("undo move", [&] { n.st.undo(); });
        const double del = run("delete", [&] { n.st.execute(make_delete_edge(e)); });
        run("undo delete", [&] { n.st.undo(); });
        const double t0 = now_ms();
        n.cache->rebuild_all();
        std::fprintf(stderr, "[ground layers budget] %s ground full rebuild of the same one-road world: %.1f ms\n", kind, now_ms() - t0);
        CHECK(draw < 20000);  // generous: only guards against a pathological slowdown
        CHECK(mv < 20000);
        CHECK(un < 20000);
        CHECK(del < 20000);
    }
}
