#include "scene_fixture.h"

#include "cp/junction_roundabout.h"
#include "cp/test_layouts.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <fstream>
#include <sstream>

#include "nlohmann/json.hpp"

namespace cp::tools {
namespace {

constexpr double kDeg = kPi / 180;
using D = InterchangeDims;

struct Builder {
    Scene& sc;
    std::string err;

    bool fail(const std::string& m) {
        if (err.empty()) err = m;
        return false;
    }

    // Edge whose centreline passes closest to p (xy), with the arc length of that point.
    EdgeId edge_near(Vec2 p, double* s_out, double max_dist = 1.0) const {
        EdgeId best;
        double best_d = max_dist, best_s = 0;
        for (const auto& [id, e] : sc.graph.edges()) {
            const double L = e.horizontal.length();
            for (double s = 0; s <= L; s += 0.25) {
                const double d = (edge_point(e, s).xy() - p).length();
                if (d < best_d) {
                    best_d = d;
                    best = id;
                    best_s = s;
                }
            }
        }
        if (s_out) *s_out = best_s;
        return best;
    }

    NodeId node_near(Vec2 p, double tol = 0.5) const {
        for (const auto& [id, n] : sc.graph.nodes())
            if ((n.pos.xy() - p).length() < tol) return id;
        return {};
    }

    RoadEnd end_at(Vec3 p, std::optional<double> heading) {
        RoadEnd r;
        r.pos = p;
        r.heading = heading;
        // Attach to an existing node, else split the edge passing through p, else a new node.
        if (NodeId n = node_near(p.xy()); n.valid()) {
            r.existing_node = n;
        } else {
            double s = 0;
            if (EdgeId e = edge_near(p.xy(), &s); e.valid()) {
                r.split_edge = e;
                r.split_s = s;
            }
        }
        return r;
    }

    EdgeId draw(Vec3 a, std::optional<double> ha, std::vector<Vec3> interior, Vec3 b, std::optional<double> hb,
                const char* type, bool one_way, bool snap_a, bool snap_b) {
        DrawRoadSpec s;
        s.road_type = type;
        s.one_way = one_way;
        s.start = snap_a ? end_at(a, ha) : RoadEnd{a, {}, {}, 0, ha};
        s.end = snap_b ? end_at(b, hb) : RoadEnd{b, {}, {}, 0, hb};
        s.interior = std::move(interior);
        const std::size_t before = sc.graph.edges().size();
        (void)before;
        if (!sc.stack.execute(make_draw_road(std::move(s)))) {
            fail(std::string("draw_road failed for ") + type);
            return {};
        }
        return sc.graph.edges().rbegin()->first;  // most recently allocated id
    }

    // One slip road. `canon` is the north-west diverge (EB off-slip) polyline from the
    // dual (first) to the terminal (last); the other three are mirrors/rotations of it.
    //   mirror_x: x -> -x and reverse (on-slip);  rot180: (x,y) -> (-x,-y).
    void slip(bool mirror_x, bool rot180, double dual_off) {
        std::vector<Vec3> pts = {
            {-D::slip_x, dual_off, 0}, {-190, 23, 1.5}, {-120, 52, 3.7}, {-50, 72, 5.4}, {0, D::rb_y, 6.25}};
        double h0 = 10 * kDeg, h1 = 0;  // heading leaving the dual / arriving at the terminal
        if (mirror_x) {
            for (auto& p : pts) p.x = -p.x;
            std::reverse(pts.begin(), pts.end());
            h0 = 0;           // departs the terminal heading east
            h1 = -10 * kDeg;  // joins the dual heading south-east
        }
        if (rot180) {
            for (auto& p : pts) {
                p.x = -p.x;
                p.y = -p.y;
            }
            h0 = wrap_angle(h0 + kPi);
            h1 = wrap_angle(h1 + kPi);
        }
        std::vector<Vec3> interior(pts.begin() + 1, pts.end() - 1);
        draw(pts.front(), h0, interior, pts.back(), h1, "b_road", true, true, true);
    }
};

}  // namespace

bool place_interchange_roundabout(Scene& sc, NodeId node, double radius, std::string& error, const std::string& ring_type = {});  // scene_roundabout.cpp
bool place_roundabout_at(Scene& sc, Vec3 centre, double radius, std::string& error, const std::string& ring_type = {});  // scene_roundabout.cpp

namespace {

bool build_interchange(Scene& sc, std::string& error) {
    Builder b{sc, {}};
    const double o = interchange_dual_offset(*sc.region);
    if (!(o > 0)) {
        error = "road type a_road_dual missing from the region pack";
        return false;
    }
    const double dual_end = 400;

    // East-west A-road dual carriageway: eastbound on the north side (left-hand traffic).
    b.draw({-dual_end, o, 0}, 0.0, {}, {dual_end, o, 0}, 0.0, "a_road_dual", true, false, false);
    b.draw({dual_end, -o, 0}, kPi, {}, {-dual_end, -o, 0}, kPi, "a_road_dual", true, false, false);

    // Minor road south -> north with constant-gradient approaches to the bridge deck.
    const double zt = 6.25;  // level of the terminals
    std::vector<Vec3> mi = {{0, -215, 0},  {0, -95, zt}, {0, -45, zt}, {0, -30, D::deck_z},
                            {0, 30, D::deck_z}, {0, 45, zt}, {0, 105, zt}, {0, 215, 0}};
    b.draw({0, -250, 0}, kPi / 2, mi, {0, 350, 0}, kPi / 2, "b_road", false, false, false);

    // Slips: EB off (to the north terminal), EB on, WB off (south), WB on.
    b.slip(false, false, o);  // EB off-slip
    b.slip(true, false, o);   // EB on-slip
    // South terminal: rotate 180 degrees; the terminal is on the minor road at y = -rb_y.
    b.slip(false, true, o);   // WB off-slip
    b.slip(true, true, o);    // WB on-slip

    // T-junction: residential side road to the east, 150 m north of the roundabout.
    b.draw({0, D::tee_y, 0}, 0.0, {}, {160, D::tee_y, 0}, 0.0, "residential", false, true, false);
    if (!b.err.empty()) {
        error = b.err;
        return false;
    }

    // Bridge: minor road over the dual, +-20 m of the crossing.
    double s_mid = 0;
    EdgeId mid = b.edge_near({0, 0}, &s_mid, 0.6);
    // Find the minor-road piece covering y = 0 (the dual edges also pass near (0, +-o)).
    mid = {};
    for (const auto& [id, e] : sc.graph.edges()) {
        if (e.road_type != "b_road" || e.one_way) continue;
        const double L = e.horizontal.length();
        for (double s = 0; s <= L; s += 0.25)
            if (std::abs(edge_point(e, s).y) < 0.13 && std::abs(edge_point(e, s).x) < 0.5) {
                mid = id;
                s_mid = s;
            }
    }
    if (!mid.valid()) {
        error = "minor road piece over the dual not found";
        return false;
    }
    if (!sc.stack.execute(make_set_structure_span(mid, s_mid - 20, s_mid + 20, StructureKind::Bridge))) {
        error = "set_structure_span failed";
        return false;
    }

    // North terminal: roundabout on the minor road.
    NodeId rb = b.node_near({0, D::rb_y});
    if (!rb.valid()) {
        error = "roundabout node missing";
        return false;
    }
    return place_interchange_roundabout(sc, rb, D::rb_radius, error);
}

}  // namespace

namespace {

// A plain UK roundabout: n B roads radiating from the centre (first arm points east, equal angles), ring radius R,
// one lane per direction on every arm, ring from the region's roundabout_ring road type. Default 4 arms, R 18 m (about 42 m
// outer diameter, like Bloxham aerial 64/66); the variants exist to look at 3 and 5 arms and small and large rings.
bool build_roundabout_fixture(Scene& sc, std::string& error, int arms = 4, double ring_radius = 18.0, const std::string& ring_type = {},
                              const std::string& arm_type = "b_road") {
    Builder b{sc, {}};
    const double L = 180;
    for (int k = 0; k < arms; ++k) {
        const double th = 2 * kPi * k / arms;
        b.draw({0, 0, 0}, th, {}, {L * std::cos(th), L * std::sin(th), 0}, th, arm_type.c_str(), false, k > 0, false);
    }
    if (!b.err.empty()) {
        error = b.err;
        return false;
    }
    const NodeId c = b.node_near({0, 0});
    if (!c.valid()) {
        error = "roundabout centre node missing";
        return false;
    }
    return place_interchange_roundabout(sc, c, ring_radius, error, ring_type);
}

// A roundabout built from a photo trace: the ring from the traced island radius and the ring road type, every arm drawn as a
// road along its traced centreline (so the arms bend and meet the ring off-centre as in the photo), then cut by the ring tool.
bool build_photo_roundabout_fixture(Scene& sc, const PhotoRoundabout& tr, std::string& error) {
    Builder b{sc, {}};
    // ring type and radius: the island kerb sits at the traced island radius
    double radius = tr.island_radius + 4.0;
    std::string ring;
    RingExtents ex;
    for (int it = 0; it < 4; ++it) {
        ring = default_ring_road_type(*sc.region, radius);
        ex = ring_extents(*sc.region, ring);
        if (!ex.ok) {
            error = "no ring road type for the photo roundabout";
            return false;
        }
        radius = tr.island_radius + ex.in_ext;
    }
    for (const PhotoArm& a : tr.arms) {
        if (a.centreline.size() < 2) {
            error = "arm " + a.name + " has fewer than two centreline points";
            return false;
        }
        const Vec2 d0 = (a.centreline[1] - a.centreline[0]) * (1.0 / (a.centreline[1] - a.centreline[0]).length());
        const Vec2 inner = a.centreline[0] - d0 * 12.0;  // inside the ring: the part within the circle is cut away
        std::vector<Vec3> interior;
        for (std::size_t k = a.centreline.size() - 2; k >= 1; --k) {
            interior.push_back({a.centreline[k].x, a.centreline[k].y, 0});
            if (k == 1) break;
        }
        interior.push_back({a.centreline[0].x, a.centreline[0].y, 0});
        const Vec2 far = a.centreline.back();
        b.draw({far.x, far.y, 0}, std::nullopt, interior, {inner.x, inner.y, 0}, std::nullopt, "b_road", false, false, false);
    }
    if (!b.err.empty()) {
        error = b.err;
        return false;
    }
    if (!place_roundabout_at(sc, {0, 0, 0}, radius, error, ring)) return false;
    // The player's own island sizes: each traced island's length and base width, set on the arm that runs along its trace.
    const RoundaboutScan scan = find_roundabouts(sc.graph, *sc.region);
    if (scan.groups.empty()) {
        error = "the photo roundabout did not form a ring";
        return false;
    }
    const JunctionGroup& g = scan.groups.front();
    for (const RoundaboutArm& ra : g.arms) {
        const NodeId nd = g.nodes[static_cast<std::size_t>(ra.ring_index)];
        const Edge* e = sc.graph.edge(ra.edge);
        const bool at_a = e->a == nd;
        const double L = e->horizontal.length();
        const Vec2 q = edge_point(*e, at_a ? std::min(30.0, L) : std::max(0.0, L - 30.0)).xy();
        const PhotoArm* best = nullptr;
        double best_d = 1e18;
        for (const PhotoArm& a : tr.arms)
            for (const Vec2& p : a.centreline)
                if ((p - q).length() < best_d) best_d = (p - q).length(), best = &a;
        if (!best || best->island.size() < 3) continue;
        const Vec2 c0 = best->centreline[0];
        const Vec2 d = (best->centreline[1] - c0) * (1.0 / (best->centreline[1] - c0).length());
        const Vec2 n{-d.y, d.x};
        double len = 0, lo = 1e18, hi = -1e18;
        for (const Vec2& p : best->island) {
            const double along = (p - c0).dot(d), across = (p - c0).dot(n);
            len = std::max(len, along);
            if (along < 1.2) lo = std::min(lo, across), hi = std::max(hi, across);
        }
        sc.overrides.splitter_island[{nd, ra.edge, at_a}] = {len, hi - lo};
    }
    return true;
}

}  // namespace

std::optional<PhotoRoundabout> load_photo_roundabout(const std::string& data_dir, const std::string& id, std::string& error) {
    const std::string path = data_dir + "/regions/uk/roundabout_traces/" + id + ".json";
    std::ifstream in(path);
    if (!in) {
        error = "cannot open " + path;
        return std::nullopt;
    }
    const nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        error = "cannot parse " + path;
        return std::nullopt;
    }
    const auto pts = [](const nlohmann::json& a) {
        std::vector<Vec2> v;
        if (a.is_array())
            for (const auto& p : a)
                if (p.is_array() && p.size() >= 2) v.push_back({p[0].get<double>(), p[1].get<double>()});
        return v;
    };
    PhotoRoundabout t;
    t.id = id;
    t.photo = j.value("photo", std::string());
    t.px_per_m = j.value("photo_px_per_m", 0.0);
    t.island_radius = j.value("island_radius_m", 0.0);
    t.ring_outer_radius = j.value("ring_outer_radius_m", 0.0);
    if (j.contains("arms") && j["arms"].is_object())
        for (auto it = j["arms"].begin(); it != j["arms"].end(); ++it) {
            PhotoArm a;
            a.name = it.key();
            a.centreline = pts(it.value().value("centreline", nlohmann::json::array()));
            a.island = pts(it.value().value("island", nlohmann::json::array()));
            t.arms.push_back(std::move(a));
        }
    if (j.contains("kerbs") && j["kerbs"].is_object())
        for (auto it = j["kerbs"].begin(); it != j["kerbs"].end(); ++it) t.kerbs.emplace_back(it.key(), pts(it.value()));
    if (t.arms.empty() || !(t.island_radius > 0)) {
        error = path + ": no arms or island radius";
        return std::nullopt;
    }
    return t;
}

std::vector<std::string> scene_names() { return {"interchange", "roundabout", "roundabout3", "roundabout5", "roundabout_small", "roundabout_large", "roundabout_2lane", "roundabout_r20", "roundabout_verge", "photo_bloxham_a361"}; }

std::unique_ptr<Scene> build_scene(const std::string& name, const std::string& data_dir, std::string& error) {
    auto sc = std::make_unique<Scene>();
    sc->name = name;
    auto pack = load_region_pack_by_id(data_dir, "uk");
    if (!pack) {
        error = pack.error;
        return nullptr;
    }
    sc->region = std::make_shared<const RegionPack>(*pack);
    sc->graph.set_region(sc->region);
    if (name == "interchange") {
        if (!build_interchange(*sc, error)) return nullptr;
        return sc;
    }
    if (name == "roundabout") {
        if (!build_roundabout_fixture(*sc, error)) return nullptr;
        return sc;
    }
    if (name == "roundabout3" || name == "roundabout5" || name == "roundabout_small" || name == "roundabout_large" || name == "roundabout_2lane" || name == "roundabout_r20" || name == "roundabout_verge") {
        const int arms = name == "roundabout3" ? 3 : name == "roundabout5" ? 5 : 4;
        const double r = name == "roundabout_small" ? 8.0 : name == "roundabout_large" ? 30.0 : name == "roundabout_r20" || name == "roundabout_verge" ? 20.0 : 18.0;  // r20: outer kerb diameter 44.5 m as aerial 64 (Bloxham A361)
        if (!build_roundabout_fixture(*sc, error, arms, r, name == "roundabout_2lane" ? "roundabout_ring_2lane" : "",
                                     name == "roundabout_verge" ? "b_road_verge" : "b_road"))
            return nullptr;
        return sc;
    }
    if (name.rfind("photo_", 0) == 0) {
        const auto tr = load_photo_roundabout(data_dir, name.substr(6), error);
        if (!tr || !build_photo_roundabout_fixture(*sc, *tr, error)) return nullptr;
        return sc;
    }
    error = "unknown scene '" + name + "'";
    return nullptr;
}

JunctionSet scene_junctions(const Scene& scene, RoundaboutResult* roundabouts) {
    JunctionSet js = build_plain_junctions(scene.graph, *scene.region, scene.overrides);
    RoundaboutResult rr = apply_roundabouts(js, scene.graph, *scene.region, scene.overrides);
    if (roundabouts) *roundabouts = std::move(rr);
    return js;
}

}  // namespace cp::tools
