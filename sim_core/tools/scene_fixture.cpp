#include "scene_fixture.h"

#include "cp/junction_roundabout.h"
#include "cp/test_layouts.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <fstream>
#include <set>
#include <sstream>
#include <cstdlib>
#include <cstdio>

#include "nlohmann/json.hpp"

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4702)
#endif
#include "clipper2/clipper.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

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
        // the arm is drawn inbound: the nearside of travel is the arm's right looking outward when traffic keeps left
        const bool near_is_left = sc.region->driving_side == DrivingSide::Left;
        const bool foot_near = near_is_left ? a.footway_right : a.footway_left, foot_far = near_is_left ? a.footway_left : a.footway_right;
        const char* arm_type = foot_near && foot_far ? "b_road" : foot_near ? "b_road_foot_nearside" : foot_far ? "b_road_foot_offside" : "b_road_verge";
        b.draw({far.x, far.y, 0}, std::nullopt, interior, {inner.x, inner.y, 0}, std::nullopt, arm_type, false, false, false);
    }
    if (!b.err.empty()) {
        error = b.err;
        return false;
    }
    if (!place_roundabout_at(sc, {tr.ring_centre.x, tr.ring_centre.y, 0}, radius, error, ring)) return false;
    // The player's own kerbs and islands: every approach gets the kerb profile drawn along the traced kerbs and the island outline
    // traced from the photo (authored overrides, the same data a player's edit produces). The corner between an approach kerb and the
    // ring is a fillet whose radius and starting point are the trace's `corner_fit` (fitted once, offline, see fit_corners below).
    const RoundaboutScan scan = find_roundabouts(sc.graph, *sc.region);
    if (scan.groups.empty()) {
        error = "the photo roundabout did not form a ring";
        return false;
    }
    const JunctionGroup& g = scan.groups.front();
    struct ArmGeom {
        ArmKey key;
        const Edge* e = nullptr;
        bool at_a = true;
        double L = 0;
        const PhotoArm* photo = nullptr;
    };
    const auto out_pt = [](const ArmGeom& a, double s) {  // centreline point and left normal of the arm at s from the node
        const double se = a.at_a ? s : a.L - s;
        double h = edge_heading(*a.e, se);
        if (!a.at_a) h += kPi;
        return std::pair<Vec2, Vec2>{edge_point(*a.e, se).xy(), Vec2{-std::sin(h), std::cos(h)}};
    };
    const auto frame_of = [&](const ArmGeom& a, Vec2 p) {  // (s, lateral) of a plan point in the arm frame
        double best = 1e18, bs = 0;
        for (double s = 0; s <= a.L; s += 0.1) {
            const double d = (out_pt(a, s).first - p).length();
            if (d < best) best = d, bs = s;
        }
        for (double s = std::max(0.0, bs - 0.1); s <= std::min(a.L, bs + 0.1); s += 0.01) {
            const double d = (out_pt(a, s).first - p).length();
            if (d < best) best = d, bs = s;
        }
        const auto [c, n] = out_pt(a, bs);
        return std::pair<double, double>{bs, (p - c).dot(n)};
    };
    const auto dense = [](const std::vector<Vec2>& pl, double step, bool closed) {
        std::vector<Vec2> out;
        const std::size_t n = pl.size() + (closed ? 1 : 0);
        for (std::size_t i = 0; i + 1 < n; ++i) {
            const Vec2 a = pl[i], b = pl[(i + 1) % pl.size()];
            const int k = std::max(1, static_cast<int>(std::ceil((b - a).length() / step)));
            for (int q = 0; q < k; ++q) out.push_back(a + (b - a) * (static_cast<double>(q) / k));
        }
        if (!closed) out.push_back(pl.back());
        return out;
    };
    std::vector<ArmGeom> arms;
    for (const RoundaboutArm& ra : g.arms) {
        ArmGeom a;
        const NodeId nd = g.nodes[static_cast<std::size_t>(ra.ring_index)];
        a.e = sc.graph.edge(ra.edge);
        a.at_a = a.e->a == nd;
        a.L = a.e->horizontal.length();
        a.key = {nd, ra.edge, a.at_a};
        const Vec2 q = out_pt(a, std::min(30.0, a.L)).first;
        double best_d = 1e18;
        for (const PhotoArm& pa : tr.arms)
            for (const Vec2& p : pa.centreline)
                if ((p - q).length() < best_d) best_d = (p - q).length(), a.photo = &pa;
        arms.push_back(a);
    }
    const double ring_out_r = radius + ex.out_ext;

    // ---- per arm and side: the traced kerb in the arm frame (smoothed lateral against s, from the far end to where it merges into the
    // ring) and the traced points of that run (to measure a corner against)
    struct Side {
        std::size_t arm = 0;
        bool left = true;
        std::vector<std::pair<double, double>> tab;  // (s, lateral magnitude), 1 m steps, rising s
        std::vector<Vec2> zone;
        double base = 3.4;                            // the arm's own kerb line
        std::size_t neighbour_corner_arm = 0;         // index into collect_arms() of the arm across the corner on this side
        std::vector<JunctionArm> node_arms;
    };
    std::vector<Side> sides;
    for (std::size_t ai = 0; ai < arms.size(); ++ai) {
        const ArmGeom& a = arms[ai];
        if (!a.photo) continue;
        const std::vector<JunctionArm> node_arms = collect_arms(sc.graph, a.key.node, *sc.region);
        for (const bool left : {true, false}) {
            std::vector<std::pair<double, double>> raw;
            std::vector<Vec2> zone;
            for (const auto& [kname, pl] : tr.kerbs) {
                const std::vector<Vec2> pts = dense(pl, 0.5, false);
                std::vector<std::pair<double, double>> fr;
                for (const Vec2& p : pts) fr.push_back(frame_of(a, p));
                // the point of this kerb furthest out along the arm that is still on this side of it (within 8 m of the centreline)
                int far = -1;
                for (std::size_t k = 0; k < fr.size(); ++k)
                    if (std::fabs(fr[k].second) < 8.0 && fr[k].second * (left ? 1.0 : -1.0) > 0 && fr[k].first < a.L - 0.5 && (far < 0 || fr[k].first > fr[static_cast<std::size_t>(far)].first)) far = static_cast<int>(k);
                if (far < 0 || fr[static_cast<std::size_t>(far)].first < 20.0) continue;
                // the traced kerb runs toward the ring in one direction along the polyline: s falls
                const int dir = (far + 6 < static_cast<int>(fr.size()) && fr[static_cast<std::size_t>(far + 6)].first < fr[static_cast<std::size_t>(far)].first) ? 1 : -1;
                std::vector<std::pair<double, double>> run;
                std::vector<Vec2> zn;
                double prev = 1e18;
                for (int k = far; k >= 0 && k < static_cast<int>(pts.size()); k += dir) {
                    const auto [s, lat] = fr[static_cast<std::size_t>(k)];
                    const Vec2 p = pts[static_cast<std::size_t>(k)];
                    if (s > prev + 0.3 || std::fabs(lat) > 18.0) break;
                    prev = std::min(prev, s);
                    zn.push_back(p);
                    if ((p - tr.ring_centre).length() < ring_out_r + 0.35) break;  // merged into the ring
                    run.push_back({s, std::fabs(lat)});
                }
                if (run.size() > raw.size()) raw = run, zone = zn;
            }
            if (raw.size() < 4) continue;
            std::sort(raw.begin(), raw.end());
            Side sd;
            sd.arm = ai;
            sd.left = left;
            sd.zone = zone;
            // resample every metre, then smooth the lateral (the trace is a polyline of straight pieces: no corners in the kerb)
            for (double s = std::ceil(raw.front().first); s <= raw.back().first + 1e-9; s += 1.0) {
                std::size_t k = 1;
                while (k + 1 < raw.size() && raw[k].first < s) ++k;
                const double u = std::clamp((s - raw[k - 1].first) / std::max(raw[k].first - raw[k - 1].first, 1e-9), 0.0, 1.0);
                sd.tab.push_back({s, raw[k - 1].second + (raw[k].second - raw[k - 1].second) * u});
            }
            for (int pass = 0; pass < 3; ++pass) {
                auto sm = sd.tab;
                for (std::size_t k = 1; k + 1 < sd.tab.size(); ++k) sm[k].second = 0.25 * sd.tab[k - 1].second + 0.5 * sd.tab[k].second + 0.25 * sd.tab[k + 1].second;
                sd.tab = sm;
            }
            sd.node_arms = node_arms;
            for (const JunctionArm& ja : node_arms)
                if (ja.edge == a.key.edge && ja.at_a == a.at_a) sd.base = left ? ja.kerb_left : ja.kerb_right;
            sides.push_back(std::move(sd));
        }
    }

    // ---- the corner fit of one side: the profile stops once the traced kerb is within `cut` m of the ring's outer circle, and the corner
    // from there into the ring is a fillet of `radius` m
    struct CornerFit {
        double cut = 6.0, radius = 14.0;
    };
    const auto fit_key = [&](const Side& sd) { return arms[sd.arm].photo->name + (sd.left ? ".left" : ".right"); };
    const auto apply_fits = [&](const std::map<std::string, CornerFit>& fits) {
        sc.overrides.kerb_profile.clear();
        sc.overrides.corner_radius.clear();
        std::map<std::size_t, KerbProfileOverride> kps;
        for (const Side& sd : sides) {
            const ArmGeom& a = arms[sd.arm];
            CornerFit cf;
            if (const auto it = fits.find(fit_key(sd)); it != fits.end()) cf = it->second;
            auto tab = sd.tab;
            // drop the stations nearer the ring than the cut
            while (tab.size() > 2) {
                const auto [cpt, n] = out_pt(a, tab[1].first);
                if ((cpt + n * (sd.left ? tab[1].second : -tab[1].second) - tr.ring_centre).length() >= ring_out_r + cf.cut) break;
                tab.erase(tab.begin());
            }
            const double s_end = std::min(tab.back().first, a.L - 8.0);
            while (tab.size() > 1 && tab.back().first > s_end) tab.pop_back();
            // run out to the arm's own kerb
            tab.push_back({tab.back().first + 4.0, sd.base});
            tab.push_back({tab.back().first + 4.0, sd.base});
            (sd.left ? kps[sd.arm].left : kps[sd.arm].right) = tab;
            // the corner is between this arm and its neighbour on this side
            for (std::size_t k = 0; k < sd.node_arms.size(); ++k) {
                if (sd.node_arms[k].edge != a.key.edge || sd.node_arms[k].at_a != a.at_a) continue;
                const JunctionArm& nb = sd.left ? sd.node_arms[(k + 1) % sd.node_arms.size()] : sd.node_arms[(k + sd.node_arms.size() - 1) % sd.node_arms.size()];
                sc.overrides.corner_radius[sd.left ? CornerKey{a.key.node, nb.edge, a.key.edge} : CornerKey{a.key.node, a.key.edge, nb.edge}] = cf.radius;
            }
        }
        for (const auto& [ai, kp] : kps)
            if (!kp.left.empty() && !kp.right.empty()) sc.overrides.kerb_profile[arms[ai].key] = kp;
    };
    std::map<std::string, CornerFit> fits;
    for (const auto& [k, v] : tr.corner_fit) fits[k] = {v.first, v.second};
    apply_fits(fits);

    // ---- islands: the traced outline in the arm frame, the lateral extent of its left and right edge every metre from the ring to the nose
    sc.overrides.splitter_island.clear();
    for (const ArmGeom& a : arms) {
        if (!a.photo || a.photo->island.size() < 3) continue;
        std::vector<std::pair<double, double>> fi;
        for (const Vec2& p : dense(a.photo->island, 0.25, true)) fi.push_back(frame_of(a, p));
        double s_min = 1e18, s_max = -1e18;
        for (const auto& [s, l] : fi) s_min = std::min(s_min, s), s_max = std::max(s_max, s);
        SplitterIslandOverride io;
        const auto extent = [&](double s, double& lo, double& hi) {
            lo = 1e18, hi = -1e18;
            for (std::size_t k = 0; k < fi.size(); ++k) {
                const auto &p = fi[k], &q = fi[(k + 1) % fi.size()];
                if ((p.first - s) * (q.first - s) > 0 || std::fabs(q.first - p.first) < 1e-9) continue;
                const double l = p.second + (q.second - p.second) * ((s - p.first) / (q.first - p.first));
                lo = std::min(lo, l), hi = std::max(hi, l);
            }
            return hi > -1e17;
        };
        std::vector<double> stations;
        for (double s = s_min + 0.05; s < s_max - 0.05; s += 1.0) stations.push_back(s);
        stations.push_back(s_max - 0.05);
        for (const double s : stations) {
            double lo, hi;
            if (!extent(s, lo, hi)) continue;
            io.edge_left.push_back({s, std::max(hi, 0.05)});
            io.edge_right.push_back({s, std::max(-lo, 0.05)});
        }
        if (io.edge_left.size() >= 2) {
            io.length = s_max - ex.out_ext;
            io.width = io.edge_left.front().second + io.edge_right.front().second;
            sc.overrides.splitter_island[a.key] = io;
        }
    }

    // ---- offline fit of the corners (CP_TRACE_FIT=1 prints the JSON for the trace's corner_fit): for every cut and radius the whole ring
    // is built once and each side keeps the pair that puts the generated kerb closest to its traced run.
    if (std::getenv("CP_TRACE_FIT")) {
        std::map<std::string, CornerFit> best;
        std::map<std::string, double> best_err;
        for (const double cut : {2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0})
            for (double R = 4.0; R <= 40.0; R += 2.0) {
                std::map<std::string, CornerFit> trial;
                for (const Side& sd : sides) trial[fit_key(sd)] = {cut, R};
                apply_fits(trial);
                RoundaboutResult rr;
                const JunctionSet js = scene_junctions(sc, &rr);
                Clipper2Lib::PathsD paths;
                for (const auto& [nid, j] : js.junctions)
                    for (const auto& poly : j.carriageway) {
                        Clipper2Lib::PathD p;
                        for (const Vec2& v : poly) p.emplace_back(v.x, v.y);
                        paths.push_back(std::move(p));
                    }
                std::vector<std::pair<Vec2, Vec2>> segs;
                for (const auto& path : Clipper2Lib::Union(paths, Clipper2Lib::FillRule::NonZero, 3))
                    for (std::size_t k = 0; k < path.size(); ++k) segs.push_back({{path[k].x, path[k].y}, {path[(k + 1) % path.size()].x, path[(k + 1) % path.size()].y}});
                // a corner whose fillet the trims squeezed below 95% of the radius asked is not a fit of that radius
                std::set<std::pair<std::uint64_t, bool>> squeezed;  // (edge, left side of that arm)
                for (const auto& L : rr.layouts)
                    for (const auto& [nd, j] : L.ring_junctions)
                        for (const CornerCurve& cc : j.corners)
                            if (cc.requested_radius > 1e-6 && cc.angle < 3.0 && cc.radius < 0.95 * cc.requested_radius) {
                                squeezed.insert({cc.edge_r.value, true});
                                squeezed.insert({cc.edge_l.value, false});
                            }
                for (const Side& sd : sides) {
                    if (squeezed.count({arms[sd.arm].key.edge.value, sd.left})) continue;
                    double err = 0;
                    for (const Vec2& z : sd.zone) {
                        if ((z - tr.ring_centre).length() > ring_out_r + 12.0) continue;  // the corner and the first stretch of arm, not the straight far end
                        double d = 1e18;
                        for (const auto& [p, q] : segs) {
                            const Vec2 ab = q - p;
                            const double L2 = ab.dot(ab);
                            const double t = L2 > 1e-12 ? std::clamp((z - p).dot(ab) / L2, 0.0, 1.0) : 0.0;
                            d = std::min(d, (z - (p + ab * t)).length());
                        }
                        err = std::max(err, d);
                    }
                    const std::string key = fit_key(sd);
                    if (!best_err.count(key) || err < best_err[key] - 1e-9) best_err[key] = err, best[key] = {cut, R};
                }
            }
        for (const auto& [k, v] : best) std::fprintf(stderr, "\"%s\": [%.1f, %.1f],   // max %.2f m\n", k.c_str(), v.cut, v.radius, best_err[k]);
        apply_fits(best);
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
            a.footway_left = it.value().value("footway_left", true);
            a.footway_right = it.value().value("footway_right", true);
            t.arms.push_back(std::move(a));
        }
    if (j.contains("kerbs") && j["kerbs"].is_object())
        for (auto it = j["kerbs"].begin(); it != j["kerbs"].end(); ++it) t.kerbs.emplace_back(it.key(), pts(it.value()));
    if (t.arms.empty() || !(t.island_radius > 0)) {
        error = path + ": no arms or island radius";
        return std::nullopt;
    }
    if (j.contains("ring_centre_m") && j["ring_centre_m"].is_array() && j["ring_centre_m"].size() >= 2) t.ring_centre = {j["ring_centre_m"][0].get<double>(), j["ring_centre_m"][1].get<double>()};
    if (j.contains("corner_fit") && j["corner_fit"].is_object())
        for (auto it = j["corner_fit"].begin(); it != j["corner_fit"].end(); ++it)
            if (it.value().is_array() && it.value().size() >= 2) t.corner_fit[it.key()] = {it.value()[0].get<double>(), it.value()[1].get<double>()};
    return t;
}

std::vector<std::string> scene_names() { return {"interchange", "roundabout", "roundabout3", "roundabout5", "roundabout_small", "roundabout_large", "roundabout_2lane", "roundabout_r20", "roundabout_verge", "roundabout_r14", "photo_bloxham_a361"}; }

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
    if (name == "roundabout3" || name == "roundabout5" || name == "roundabout_small" || name == "roundabout_large" || name == "roundabout_2lane" || name == "roundabout_r20" || name == "roundabout_verge" || name == "roundabout_r14") {
        const int arms = name == "roundabout3" ? 3 : name == "roundabout5" ? 5 : 4;
        const double r = name == "roundabout_small" ? 8.0 : name == "roundabout_large" ? 30.0 : name == "roundabout_r14" ? 14.5 : name == "roundabout_r20" || name == "roundabout_verge" ? 20.0 : 18.0;  // r20: outer kerb diameter 44.5 m as aerial 64 (Bloxham A361)
        if (!build_roundabout_fixture(*sc, error, arms, r, name == "roundabout_2lane" || name == "roundabout_r14" ? "roundabout_ring_2lane" : "",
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
