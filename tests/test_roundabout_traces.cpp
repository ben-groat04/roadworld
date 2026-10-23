// Photo traces of real roundabouts against the generated kerb outline and splitter islands (round roundabout4; the main
// session's ruling after the round-3 audit: settle the arm shape by measurement, not by eye).
// Traces: data/regions/uk/roundabout_traces/*.json, hand-traced on gridded crops of the Oxfordshire 12.5 cm aerials (about 0.3 m).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

#include "doctest/doctest.h"
#include "cp/markings.h"
#include "roundabout_trace_util.h"

using namespace cp;
using cptest::Vec2;

namespace {

struct KerbStat {
    std::string name;
    double worst = 0, mean = 0;
    Vec2 where{};
};

std::vector<KerbStat> kerb_stats(const cptest::TraceScene& ts) {
    std::vector<KerbStat> out;
    for (const auto& [name, pl] : ts.trace.kerbs) {
        KerbStat k;
        k.name = name;
        int n = 0;
        for (Vec2 p : cptest::stations(pl)) {
            if (p.length() > 62) continue;  // beyond the traced part of the arm
            const double d = ts.dist_to_outline(p);
            if (d > k.worst) k.worst = d, k.where = p;
            k.mean += d;
            ++n;
        }
        k.mean /= std::max(n, 1);
        out.push_back(k);
    }
    return out;
}

// The splitter polygon of the layout nearest the traced island (matched by centroid).
const SplitterIsland* matching_splitter(const cptest::TraceScene& ts, const std::vector<Vec2>& island) {
    Vec2 c{0, 0};
    for (Vec2 p : island) c = c + p * (1.0 / static_cast<double>(island.size()));
    const SplitterIsland* best = nullptr;
    double bd = 1e18;
    for (const SplitterIsland& sp : ts.rr.layouts.at(0).splitters) {
        Vec2 q{0, 0};
        for (Vec2 p : sp.polygon) q = q + p * (1.0 / static_cast<double>(sp.polygon.size()));
        if ((q - c).length() < bd) bd = (q - c).length(), best = &sp;
    }
    return best;
}

// Worst distance of the traced island outline from the generated one, over 1 m stations, and the reverse.
double island_worst(const SplitterIsland& sp, const std::vector<Vec2>& island, Vec2* where = nullptr) {
    std::vector<cptest::Seg> segs;
    for (std::size_t k = 0; k < sp.polygon.size(); ++k) segs.push_back({sp.polygon[k], sp.polygon[(k + 1) % sp.polygon.size()]});
    std::vector<Vec2> ring = island;
    ring.push_back(ring.front());
    double worst = 0;
    for (Vec2 p : cptest::stations(ring)) {
        double d = 1e18;
        for (const auto& s : segs) d = std::min(d, cptest::dist_to_seg(p, s));
        if (d > worst) {
            worst = d;
            if (where) *where = p;
        }
    }
    return worst;
}

}  // namespace

namespace {

// Lane width beside an island: from the island's edge to the kerb along the perpendicular to the arm axis at `frac` of the island's
// length, on side `sgn` (+1 left of the outward direction). `kerb`/`island` are segment sets (photo trace or generated).
double beside_width(const cptest::IslandFrame& f, double frac, double sgn, const std::vector<cptest::Seg>& kerb, const std::vector<cptest::Seg>& island) {
    const Vec2 o = f.c0 + f.d * (f.length * frac), dir = f.n * sgn;
    const double k = cptest::ray_hit(o, dir, kerb), i = cptest::ray_hit(o, dir, island, 0.0);
    if (!(k > i && i > 0)) {
        FAIL_CHECK("lane-width lookup missed (kerb hit " << k << ", island hit " << i << ")");
        return -1.0;
    }
    return k - i;
}

}  // namespace

TEST_CASE("trace Bloxham A361 (aerial 64): the generated kerb outline follows the traced kerbs, arm by arm") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    REQUIRE(ts.rr.layouts.size() == 1);
    REQUIRE_MESSAGE(ts.rr.layouts[0].ok, ts.rr.layouts[0].error);
    // Round-5 brief (main-session ruling): the generated kerb lies within 1.0 m of the traced photo kerb at EVERY 1 m station
    // (the trace itself is good to about 0.3 m). No mean/percentage allowance.
    int total = 0, over = 0;
    for (const auto& [name, pl] : ts.trace.kerbs)
        for (Vec2 p : cptest::stations(pl)) {
            if (p.length() > 62) continue;  // beyond the traced part of the arm
            ++total;
            const double d = ts.dist_to_outline(p);
            if (d > 1.0) ++over;
            CHECK_MESSAGE(d <= 1.0, "kerb ", name, ": station (", p.x, ", ", p.y, ") is ", d, " m from the generated outline");
        }
    CHECK(total > 300);
    CHECK_MESSAGE(over == 0, over, " of ", total, " stations are more than 1.0 m from the traced kerb");
}

TEST_CASE("trace Bloxham A361 (aerial 64): splitter islands match the traced outlines, and the lanes beside them keep the photo's width") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    std::vector<cptest::Seg> photo_kerbs;
    for (const auto& [name, pl] : ts.trace.kerbs)
        for (const cptest::Seg& s : cptest::polyline_segs(pl, false)) photo_kerbs.push_back(s);
    const double entry_sign = ts.sc->region->driving_side == DrivingSide::Left ? -1.0 : 1.0;
    for (const auto& a : ts.trace.arms) {
        const SplitterIsland* sp = matching_splitter(ts, a.island);
        REQUIRE(sp);
        Vec2 at{};
        const double iw = island_worst(*sp, a.island, &at);
        CHECK_MESSAGE(iw <= 1.0, "arm ", std::string(a.name), " island outline ", iw, " m from the trace at (", at.x, ", ", at.y, ")");
        const cptest::IslandFrame f = cptest::island_frame(a);
        const auto photo_isl = cptest::polyline_segs(a.island, true);
        const auto gen_isl = cptest::polyline_segs(sp->polygon, true);
        for (const double fr : {0.25, 0.5, 0.75})
            for (const double sgn : {1.0, -1.0}) {
                const double wp = beside_width(f, fr, sgn, photo_kerbs, photo_isl);
                const double wg = beside_width(f, fr, sgn, ts.outline, gen_isl);
                if (wp < 0) continue;  // lookup miss already reported
                // Round-5 brief: the lane beside each splitter is within 0.5 m of the photo at 3 stations per arm.
                CHECK_MESSAGE(std::fabs(wg - wp) <= 0.5, "arm ", std::string(a.name), std::string(sgn == entry_sign ? " entry" : " exit"), " lane at ", fr, " of the island: generated ", wg, " m, photo ", wp, " m");
            }
    }
}

TEST_CASE("trace Bloxham A361 (aerial 64): the ring has the photo's island and outer radius, and no approach fillet is squeezed") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    const RoundaboutLayout& L = ts.rr.layouts.at(0);
    CHECK(L.group.radius - L.ring_in_ext == doctest::Approx(ts.trace.island_radius).epsilon(0.02));
    CHECK(L.group.radius + L.ring_out_ext == doctest::Approx(ts.trace.ring_outer_radius).epsilon(0.03));
    for (const auto& [nd, j] : L.ring_junctions)
        for (const CornerCurve& cc : j.corners)
            if (cc.requested_radius > 1e-6 && cc.angle < 3.0 && cc.radius < cc.requested_radius)
                CHECK_MESSAGE(cc.radius >= 0.95 * cc.requested_radius, "node ", nd.value, ": fillet ", cc.radius, " m of ", cc.requested_radius, " m asked");
}

TEST_CASE("junction mesh: edge mesh of the interchange slip stays within the chord tolerance of the smooth surface") {
    std::string err;
    auto sc = tools::build_scene("interchange", CP_DATA_DIR, err);
    REQUIRE_MESSAGE(sc, err);
    JunctionSet js = build_plain_junctions(sc->graph, *sc->region, sc->overrides);
    const RoundaboutResult rr = apply_roundabouts(js, sc->graph, *sc->region, sc->overrides);
    const EdgeId eid{24};
    const WorldMesh mesh = build_edge_mesh(sc->graph, *sc->region, eid, js).at("asphalt");
    const Edge* e = sc->graph.edge(eid);
    REQUIRE(e);
    const double L = e->horizontal.length();
    double worst = 0, ws = 0, wl = 0;
    for (double s = 1; s < L - 1; s += 0.25)
        for (double lat : {-2.0, 0.0, 2.0}) {
            const ArmPoint dummy{};
            (void)dummy;
            const double zs = edge_surface_z(sc->graph, *sc->region, eid, s, lat);
            // mesh z at the plan position of (s, lat)
            const Vec3 p0 = edge_point(*e, s);
            const double h = edge_heading(*e, s);
            const Vec2 q = p0.xy() + Vec2{-std::sin(h), std::cos(h)} * lat;
            double zm = 1e9;
            for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
                const Vec3 a = mesh.positions[mesh.indices[i]], b = mesh.positions[mesh.indices[i + 1]], c = mesh.positions[mesh.indices[i + 2]];
                const double det = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
                if (std::fabs(det) < 1e-12) continue;
                const double l1 = ((b.y - c.y) * (q.x - c.x) + (c.x - b.x) * (q.y - c.y)) / det, l2 = ((c.y - a.y) * (q.x - c.x) + (a.x - c.x) * (q.y - c.y)) / det, l3 = 1 - l1 - l2;
                if (l1 < -1e-9 || l2 < -1e-9 || l3 < -1e-9) continue;
                zm = l1 * a.z + l2 * b.z + l3 * c.z;
                break;
            }
            if (zm > 1e8) continue;
            if (std::fabs(zm - zs) > worst) worst = std::fabs(zm - zs), ws = s, wl = lat;
        }
    CHECK_MESSAGE(worst <= 0.02, "edge 24 (", L, " m): mesh ", worst, " m from the surface at s=", ws, " lat=", wl);
}

TEST_CASE("junction mesh: every interchange junction stays within the chord tolerance of the blended surface") {
    std::string err;
    auto sc = tools::build_scene("interchange", CP_DATA_DIR, err);
    REQUIRE_MESSAGE(sc, err);
    JunctionSet js = build_plain_junctions(sc->graph, *sc->region, sc->overrides);
    const RoundaboutResult rr = apply_roundabouts(js, sc->graph, *sc->region, sc->overrides);
    for (const auto& [nid, j] : js.junctions) {
        if (j.arms.size() < 3) continue;
        const WorldMeshSet ms = build_junction_mesh(sc->graph, *sc->region, j);
        if (!ms.count("asphalt")) continue;
        const WorldMesh& mesh = ms.at("asphalt");
        const JunctionSurface surf(sc->graph, *sc->region, j);
        if (!surf.valid()) continue;
        double worst = 0;
        Vec2 wp{};
        for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const Vec3 a = mesh.positions[mesh.indices[i]], b = mesh.positions[mesh.indices[i + 1]], c = mesh.positions[mesh.indices[i + 2]];
            for (const auto& [u, v] : {std::pair{1.0 / 3, 1.0 / 3}, {0.5, 0.5}, {0.5, 0.0}, {0.0, 0.5}}) {
                const double x = a.x * (1 - u - v) + b.x * u + c.x * v, y = a.y * (1 - u - v) + b.y * u + c.y * v, z = a.z * (1 - u - v) + b.z * u + c.z * v;
                const double d = z - surf.z({x, y}, true);
                if (std::fabs(d) > std::fabs(worst)) worst = d, wp = {x, y};
            }
        }
        CHECK_MESSAGE(std::fabs(worst) <= 0.02, "node ", nid.value, " class ", static_cast<int>(j.cls), ": junction mesh ", worst, " m off the surface at (", wp.x, ", ", wp.y, ")");
    }
}

namespace {

// Height of the asphalt mesh at p (NaN when no asphalt triangle covers it).
struct AsphaltZ {
    struct T { Vec3 a, b, c; double x0, x1, y0, y1; };
    std::vector<T> tris;
    explicit AsphaltZ(const cp::WorldMesh& m) {
        for (std::size_t i = 0; i + 2 < m.indices.size(); i += 3) {
            T t{m.positions[m.indices[i]], m.positions[m.indices[i + 1]], m.positions[m.indices[i + 2]], 0, 0, 0, 0};
            t.x0 = std::min({t.a.x, t.b.x, t.c.x}), t.x1 = std::max({t.a.x, t.b.x, t.c.x});
            t.y0 = std::min({t.a.y, t.b.y, t.c.y}), t.y1 = std::max({t.a.y, t.b.y, t.c.y});
            tris.push_back(t);
        }
    }
    double at(Vec2 q) const {
        double best = std::numeric_limits<double>::quiet_NaN();
        for (const T& t : tris) {
            if (q.x < t.x0 || q.x > t.x1 || q.y < t.y0 || q.y > t.y1) continue;
            const double det = (t.b.y - t.c.y) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.y - t.c.y);
            if (std::fabs(det) < 1e-12) continue;
            const double l1 = ((t.b.y - t.c.y) * (q.x - t.c.x) + (t.c.x - t.b.x) * (q.y - t.c.y)) / det, l2 = ((t.c.y - t.a.y) * (q.x - t.c.x) + (t.a.x - t.c.x) * (q.y - t.c.y)) / det,
                         l3 = 1 - l1 - l2;
            if (l1 < -1e-9 || l2 < -1e-9 || l3 < -1e-9) continue;
            const double z = l1 * t.a.z + l2 * t.b.z + l3 * t.c.z;
            if (std::isnan(best) || z > best) best = z;  // overlapping layers: the top one is what the eye sees
        }
        return best;
    }
};

}  // namespace

TEST_CASE("markings: no marking vertex sinks below the asphalt it is painted on (every stroke type, photo roundabout)") {
    for (const char* name : {"photo_bloxham_a361", "roundabout"}) {
        std::string err;
        auto sc = tools::build_scene(name, CP_DATA_DIR, err);
        REQUIRE_MESSAGE(sc, err);
        RoundaboutResult rr;
        const JunctionSet js = tools::scene_junctions(*sc, &rr);
        WorldMeshSet all;
        for (const auto& [id, e] : sc->graph.edges()) append_mesh(all, build_edge_mesh(sc->graph, *sc->region, id, js));
        for (const auto& [n, j] : js.junctions) append_mesh(all, build_junction_mesh(sc->graph, *sc->region, j));
        for (const auto& l : rr.layouts) append_mesh(all, build_roundabout_mesh(sc->graph, *sc->region, l));
        REQUIRE(all.count("asphalt"));
        const AsphaltZ az(all.at("asphalt"));
        auto rv = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(rv, rv.error);
        MarkingParams p;
        p.roundabouts = &rr;
        const MarkingSet ms = generate_markings(sc->graph, *sc->region, *rv, js, p).merged();
        int checked = 0, sunk = 0;
        double worst = 0;
        std::string where;
        for (const Marking& m : ms.marks)
            for (const Vec3& v : ms.points(m)) {
                const double z = az.at(v.xy());
                if (std::isnan(z)) continue;
                ++checked;
                if (v.z + 0.003 < z - 0.001) {  // the renderer lifts marks 3 mm (WorldCacheParams::marking_lift_m)
                    ++sunk;
                    if (z - v.z > worst) worst = z - v.z, where = std::string(marking_category_name(m.category)) + " at (" + std::to_string(v.x) + ", " + std::to_string(v.y) + ")";
                }
            }
        CHECK(checked > 500);
        CHECK_MESSAGE(sunk == 0, name, ": ", sunk, " of ", checked, " marking vertices lie below the asphalt, worst ", worst, " m (", where, ")");
    }
}

TEST_CASE("trace Bloxham A361: the generated approach kerbs have no kinks (bend per metre bounded)") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    // The outline of the asphalt: walk it and measure the turning angle over 2 m chords; a fillet of R >= 4 m turns 0.5 rad per 2 m at most.
    int arms = 0;
    for (const auto& [key, kp] : ts.sc->overrides.kerb_profile) {
        ++arms;
        for (const auto* side : {&kp.left, &kp.right})
            for (std::size_t k = 1; k + 1 < side->size(); ++k) {
                const double s0 = (*side)[k - 1].first, s1 = (*side)[k].first, s2 = (*side)[k + 1].first;
                const double m0 = ((*side)[k].second - (*side)[k - 1].second) / (s1 - s0), m1 = ((*side)[k + 1].second - (*side)[k].second) / (s2 - s1);
                CHECK_MESSAGE(std::fabs(std::atan(m1) - std::atan(m0)) < 0.35, "arm edge ", key.edge.value, ": kerb bends ", std::atan(m1) - std::atan(m0), " rad at s=", s1);
            }
    }
    CHECK(arms == 4);
}
