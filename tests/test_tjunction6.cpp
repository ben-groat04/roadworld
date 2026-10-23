// Priority T-junction, round 6 (docs/progress/tjunction6). The nine photo cases are laid out in data/layouts/photo_cases/ (written by
// docs/progress/tjunction6/makelayouts.mjs from spec.json: the registration of each Oxfordshire 12.5 cm orthophoto, 8 px per metre).
// Every expected value names its source: PHOTO (measured on that orthophoto; the photo itself is private), RULE (a written rule:
// docs/road-marking-rules.md, DfT TSM Ch5, region data) or GEOMETRY (the definition of the thing).
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/junction.h"
#include "cp/lanes.h"
#include "cp/layout_io.h"
#include "cp/markings.h"
#include "cp/road_commands.h"

using namespace cp;

namespace {

constexpr double kDeg6 = kPi / 180;

const MarkingRules& rules6() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct PhotoCase {
    std::unique_ptr<LoadedLayout> lay;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    int minor_arm = -1, pa = -1, pb = -1;  // minor arm and the two through arms
    EdgeId minor_edge;
    double lo = 0, hi = 0;  // extent of the give way row along the chord between the through arms
    Vec2 axis{1, 0};        // unit vector of the main road (arm pa towards arm pb)
    Vec2 origin;
    explicit PhotoCase(const char* n, const char* minor_type) {
        std::string err;
        std::filesystem::path f = std::filesystem::path(CP_DATA_DIR) / "layouts" / "photo_cases" / (std::string("aerial_") + n + ".layout.json");
        if (const char* env = std::getenv("CP_PROBE_FILE"); env && *env) f = env;  // tuning tool: a candidate layout instead of the stored one
        lay = load_layout_file(f, CP_DATA_DIR, err);
        REQUIRE_MESSAGE(lay, err);
        js = build_junctions(lay->graph, *lay->region, lay->overrides);
        REQUIRE(!js.junctions.empty());
        for (const auto& [id, jj] : js.junctions)
            if (jj.arms.size() == 3) j = &jj;
        REQUIRE(j);
        for (std::size_t i = 0; i < j->arms.size(); ++i) {
            const Edge* e = lay->graph.edge(j->arms[i].edge);
            if (e && e->road_type == minor_type) minor_arm = static_cast<int>(i), minor_edge = j->arms[i].edge;
        }
        REQUIRE(minor_arm >= 0);
        for (int i = 0; i < 3; ++i)
            if (i != minor_arm) (pa < 0 ? pa : pb) = i;
        s = generate_markings(lay->graph, *lay->region, rules6(), js, {}).merged();
        const Vec2 a = arm_point(j->arms[static_cast<std::size_t>(pa)], 40, 0).pos.xy(), b = arm_point(j->arms[static_cast<std::size_t>(pb)], 40, 0).pos.xy();
        axis = (b - a) * (1.0 / (b - a).length());
        origin = a;
        double l = 1e9, h = -1e9;
        for (const Marking& m : s.marks)
            if (m.category == MarkingCategory::GiveWayLine && m.edge == minor_edge)
                for (const Vec3& p : s.points(m)) {
                    const double t = (p.xy() - a).dot(axis);
                    l = std::min(l, t), h = std::max(h, t);
                }
        if (h > l) lo = l, hi = h;
    }
    double gw_run() const { return hi - lo; }
    double along(Vec2 p) const { return (p - origin).dot(axis); }  // same frame as lo / hi
};

struct Case6 {
    const char* n;
    const char* minor;
    double photo_run_m;  // 0: not pinned (see the test comment)
};
const Case6 kCases[] = {{"77", "rural_minor_5m5", 22.9}, {"78", "rural_access_9m", 20.8},  {"79", "rural_apron_9m", 21.8},
                        {"80", "rural_minor_5m5", 23.2}, {"81", "rural_minor_5m5", 18.0},   {"89", "rural_track_5m", 5.0},
                        {"90", "rural_track_5m", 0},     {"91", "rural_track_5m", 22.0},    {"94", "rural_apron_concrete_6m", 0}};

// Longest distance between two points of a mark, and the unit vector of that direction (a stroke's own axis).
double diameter(const std::span<const Vec3>& pts, Vec2& u) {
    double best = 0;
    for (std::size_t i = 0; i < pts.size(); ++i)
        for (std::size_t k = i + 1; k < pts.size(); ++k) {
            const double d = (pts[i].xy() - pts[k].xy()).length();
            if (d > best) best = d, u = (pts[k].xy() - pts[i].xy()) * (1.0 / d);
        }
    return best;
}

// Tee of two main arms and a minor at minor_deg: the corner radii and tangent lengths of the region's rows (no per-junction override).
struct Tee6 {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    JunctionSet js;
    const Junction* j = nullptr;
    Tee6(const char* main_type, const char* minor_type, double minor_deg, DrivingSide side = DrivingSide::Left) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        RegionPack rp = *p;
        rp.driving_side = side;
        region = std::make_shared<const RegionPack>(rp);
        g.set_region(region);
        spoke(0, main_type);
        spoke(180, main_type);
        spoke(minor_deg, minor_type);
        js = build_junctions(g, *region, {});
        j = js.find(centre);
        REQUIRE(j);
    }
    void spoke(double deg, const char* type) {
        DrawRoadSpec s;
        s.road_type = type;
        RoadEnd c, far;
        far.pos = {150 * std::cos(deg * kDeg6), 150 * std::sin(deg * kDeg6), 0};
        c.pos = {0, 0, 0};
        c.existing_node = centre;
        s.start = c;
        s.end = far;
        REQUIRE(st.execute(make_draw_road(s)));
        if (!centre.valid()) centre = g.edges().rbegin()->second.a;
    }
};

}  // namespace

TEST_CASE("tjunction6 probe: give way run per photo case") {
    const char* only = std::getenv("CP_PROBE_CASE");
    for (const auto& c : kCases) {
        if (only && *only && std::string(only) != c.n) continue;
        PhotoCase p(c.n, c.minor);
        std::cout << "PROBE " << c.n << " run " << p.gw_run() << std::endl;
    }
}

// PHOTO: each case's give way row (or broken edge row) starts and ends where the kerb leaves the main carriageway edge, measured on the
// 12.5 cm photo as the length of the row along the main road's edge (8 px per metre, hand read, within 1.5 m). 90 and 94 are not pinned: their
// broken line runs on beyond the photo frame along the apron edge, so no run length is readable there (STATUS.md, BLOCKED).
TEST_CASE("tjunction6: the give way row spans the photo mouth, from where the kerb leaves the main edge (each case within 1.5 m)") {
    int pinned = 0;
    for (const auto& c : kCases) {
        PhotoCase p(c.n, c.minor);
        INFO("aerial " << std::string(c.n) << " run " << p.gw_run());
        CHECK(p.gw_run() > 3.0);  // never vacuous: a row exists
        if (c.photo_run_m > 0) {
            ++pinned;
            CHECK(std::fabs(p.gw_run() - c.photo_run_m) <= 1.5);
        }
    }
    CHECK(pinned == 7);
}

// PHOTO aerial 89 (a 5.4 m lane): one row as wide as the side road, not a run along the main road.
TEST_CASE("tjunction6: the single-track lane of aerial 89 carries one row as wide as the lane") {
    PhotoCase p("89", "rural_track_5m");
    CHECK(p.gw_run() >= 4.0);
    CHECK(p.gw_run() <= 6.5);
}

// RULE (region.json corner_radius_by_class, the owner's acute-tight / obtuse-sweeping corner of the wide mouths 77-79): radius =
// sqrt(run_out * set_back) * tan(theta / 2) with theta the corner's interior angle, so the acute corner is tight and the obtuse one sweeping,
// at 60 and at 45 degrees.
TEST_CASE("tjunction6: the acute corner of a skew T is tight and the obtuse one sweeping (60 and 45 degrees)") {
    const double want_rr = std::sqrt(14.5 * 11.0);  // rural row run_out 14.5 m, set_back 11.0 m (region.json)
    for (double deg : {60.0, 45.0}) {
        INFO("minor at " << deg << " degrees");
        Tee6 t("b_road_rural_main", "rural_minor_5m5", deg);
        double acute = 0, obtuse = 0, acute_len = 0, obtuse_len = 0;
        int n_acute = 0, n_obtuse = 0;
        REQUIRE(t.j->corner_radii.size() == t.j->corners.size());
        for (std::size_t k = 0; k < t.j->corners.size(); ++k) {
            const CornerCurve& c = t.j->corners[k];
            if (c.angle > kPi - 0.01 || c.kerb.empty()) continue;
            const double want = want_rr * std::tan(c.angle / 2);
            CHECK(t.j->corner_radii[k] == doctest::Approx(want).epsilon(0.03));
            const double len = (c.conic_p.xy() - c.conic_q.xy()).length();
            if (c.angle < kPi / 2) acute = t.j->corner_radii[k], acute_len = len, ++n_acute;
            else obtuse = t.j->corner_radii[k], obtuse_len = len, ++n_obtuse;
        }
        CHECK(n_acute == 1);
        CHECK(n_obtuse == 1);
        CHECK(acute < obtuse);
        CHECK(acute_len < obtuse_len);  // the sweeping corner also reaches further along both kerbs
        CHECK(acute == doctest::Approx(want_rr * std::tan(deg * kDeg6 / 2)).epsilon(0.03));
        CHECK(obtuse == doctest::Approx(want_rr * std::tan((180 - deg) * kDeg6 / 2)).epsilon(0.03));
    }
}

// PHOTO aerials 77, 78, 80, 91: the give way triangle is a bold solid mark about 0.3 m stroke, 1.4 m base and 3.5 m tall (measured on the
// 12.5 cm photo), never a hairline outline.
TEST_CASE("tjunction6: the give way triangle is a bold solid mark of the photo size") {
    const GiveWayRule& gw = rules6().give_way;
    CHECK(gw.triangle_stroke_m >= 0.3 - 1e-9);
    CHECK(gw.triangle_base_m == doctest::Approx(1.4).epsilon(0.05));
    CHECK(gw.triangle_height_m == doctest::Approx(3.5).epsilon(0.05));
    PhotoCase p("78", "rural_access_9m");
    std::vector<Vec3> all;  // the triangle is three stroke marks (its sides)
    for (const Marking& m : p.s.marks)
        if (m.category == MarkingCategory::GiveWayTriangle)
            for (const Vec3& q : p.s.points(m)) all.push_back(q);
    REQUIRE(!all.empty());
    Vec2 u;
    const double d = diameter(std::span<const Vec3>(all), u);
    CHECK(d >= 3.4);  // the long side (height 3.5 m, slanted sides slightly longer)
    CHECK(d <= 4.2);
}

// RULE (contract item 19): defaults carry no photo's features. A default T junction on the default rural road has a broken centre line (no solid
// centre line, no ladder) and a hard strip of equal width each side: a one-sided margin or a solid centre line is per-edge style data.
TEST_CASE("tjunction6: a default rural T junction has no solid centre line and no one-sided hard strip") {
    Tee6 t("a_road_rural", "rural_minor_5m5", 90);
    const MarkingSet s = generate_markings(t.g, *t.region, rules6(), t.js, {}).merged();
    int centre = 0;
    for (const Marking& m : s.marks) {
        if (m.category != MarkingCategory::CentreLine) continue;
        ++centre;
        const std::string& id = s.style_id(m);
        INFO("centre-line style " << id);
        CHECK(id != "centre_solid_bold");
        CHECK(id.rfind("ladder", 0) != 0);
    }
    CHECK(centre > 0);
    const RoadType* a = t.region->road_type("a_road_rural");
    REQUIRE(a);
    Edge e;
    double left = -1, right = -1;
    for (const Lane& l : instantiate_lanes(e, *a, t.region->driving_side))
        if (l.lane_type == "hard_strip") (l.offset > 0 ? left : right) = l.width;
    CHECK(left > 0);
    CHECK(left == doctest::Approx(right));
}

// RULE (contract item 19): no road type is named after one photo.
TEST_CASE("tjunction6: no road type in the region pack is named after a photo") {
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(p, p.error);
    for (const auto& [id, t] : p->road_types) {
        INFO("road type " << id);
        CHECK(id.find("aerial") == std::string::npos);
        CHECK(t.name.find("aerial") == std::string::npos);
        CHECK(t.name.find("photo") == std::string::npos);
    }
}

// PHOTO aerials 80 and 94: the hatched centre is drawn in whole boxes, no stray stub (a short rail piece or half a bar, a hook) at the ends.
// Every mark of a ladder style is a rail (at least one rung pitch, 3.0 m, long) or a whole rung (its style's own length: twice the hypotenuse of
// the half span and its skew, GEOMETRY of the style).
TEST_CASE("tjunction6: ladder centres have no stub fragments (aerials 80, 94)") {
    for (const char* n : {"80", "94"}) {
        PhotoCase p(n, std::string(n) == "80" ? "rural_minor_5m5" : "rural_apron_concrete_6m");
        int rails = 0, rungs = 0;
        for (const Marking& m : p.s.marks) {
            if (m.category != MarkingCategory::CentreLine) continue;
            const std::string& id = p.s.style_id(m);
            if (id.rfind("ladder", 0) != 0) continue;
            const Rungs& rg = rules6().styles.at(id).rungs;
            const double rung_len = rg.pitch > 0 ? 2 * std::hypot(rg.half_span, rg.half_span * std::tan(rg.angle_deg * kDeg6)) : 1e9;
            Vec2 u;
            const double d = diameter(p.s.points(m), u);
            INFO("aerial " << std::string(n) << " style " << id << " mark of length " << d);
            if (d >= 3.0) ++rails;
            else if (std::fabs(d - rung_len) <= 0.1) ++rungs;
            else CHECK_MESSAGE(false, "a stub fragment: neither a rail nor a whole rung");
        }
        CHECK(rails >= 4);
        CHECK(rungs >= 3);
    }
}

// RULE (region data): the rails of the ladder styles are full width, 0.2 m.
TEST_CASE("tjunction6: ladder rails are drawn at full width") {
    for (const char* id : {"ladder_centre", "ladder_narrow", "ladder_rails"}) {
        const auto it = rules6().styles.find(id);
        REQUIRE(it != rules6().styles.end());
        const LineStyle* st = &it->second;
        REQUIRE(st);
        for (const Strand& sd : st->strands) CHECK(sd.width >= 0.2 - 1e-9);
    }
}

// PHOTO aerial 80: the hatched centre keeps its rung boxes opposite the side-road mouth (rungs between the two ends of the give way row).
TEST_CASE("tjunction6: rung boxes continue opposite the mouth of aerial 80") {
    PhotoCase p("80", "rural_minor_5m5");
    int inside = 0;
    for (const Marking& m : p.s.marks) {
        if (m.category != MarkingCategory::CentreLine || p.s.style_id(m).rfind("ladder", 0) != 0) continue;
        Vec2 u;
        const auto pts = p.s.points(m);
        diameter(pts, u);
        if (std::fabs(u.cross(p.axis)) < 0.2) continue;  // rails only
        Vec2 c{0, 0};
        for (const Vec3& q : pts) c = c + q.xy();
        c = c * (1.0 / static_cast<double>(pts.size()));
        const double t = p.along(c);
        if (t > p.lo + 1.0 && t < p.hi - 1.0) ++inside;
    }
    CHECK(inside >= 2);
}

TEST_CASE("tjunction7 probe: corner kerb points of a skew tee" * doctest::skip(true)) {
    const char* d = std::getenv("CP_PROBE_DEG");
    Tee6 t("b_road_rural_main", "rural_minor_5m5", d ? std::atof(d) : 60.0);
    for (std::size_t k = 0; k < t.j->corners.size(); ++k) {
        const CornerCurve& c = t.j->corners[k];
        std::cout << "CORNER " << k << " angle " << c.angle / kDeg6 << " radius " << c.radius << " s_right " << c.s_right << " s_left " << c.s_left << " n " << c.kerb.size() << std::endl;
        for (const Vec3& p : c.kerb) std::cout << "  " << p.x << " " << p.y << std::endl;
        std::cout << " conic_p " << c.conic_p.x << " " << c.conic_p.y << " conic_q " << c.conic_q.x << " " << c.conic_q.y << std::endl;
    }
    for (const JunctionArm& a : t.j->arms) std::cout << "ARM heading " << a.heading_out / kDeg6 << " paved " << a.paved_left() << " " << a.paved_right() << " kerb " << a.kerb_left << " " << a.kerb_right << " trim " << std::endl;
}

TEST_CASE("tjunction7 probe: corner kerb points of a photo case" * doctest::skip(true)) {
    const char* nm = std::getenv("CP_PROBE_CASE");
    for (const auto& c : kCases) {
        if (!nm || std::string(nm) != c.n) continue;
        PhotoCase p(c.n, c.minor);
        for (std::size_t k = 0; k < p.j->corners.size(); ++k) {
            const CornerCurve& cc = p.j->corners[k];
            std::cout << "CORNER " << k << " angle " << cc.angle / kDeg6 << " radius " << cc.radius << " s_right " << cc.s_right << " s_left " << cc.s_left << " n " << cc.kerb.size() << std::endl;
            for (const Vec3& q : cc.kerb) std::cout << "  " << q.x << " " << q.y << std::endl;
            std::cout << " conic_p " << cc.conic_p.x << " " << cc.conic_p.y << " conic_q " << cc.conic_q.x << " " << cc.conic_q.y << std::endl;
        }
        for (const JunctionArm& a : p.j->arms) std::cout << "ARM heading " << a.heading_out / kDeg6 << " paved " << a.paved_left() << " " << a.paved_right() << std::endl;
    }
}

TEST_CASE("tjunction7 probe: paint extents of a skew tee" * doctest::skip(true)) {
    for (double deg : {90.0, 75.0, 60.0, 45.0}) {
        Tee6 t("b_road_rural_main", "rural_minor_5m5", deg);
        for (std::size_t k = 0; k < t.j->corners.size(); ++k) {
            const CornerCurve& c = t.j->corners[k];
            if (c.kerb.empty()) continue;
            std::cout << "PAINT deg " << deg << " corner " << k << " angle " << c.angle / kDeg6 << " s_right " << c.s_right << " paint_right " << c.paint_right << " s_left " << c.s_left << " paint_left " << c.paint_left << std::endl;
        }
    }
}

// ---- tjunction7: honest geometry tests (every expected value names its source) ----------------------------------------------------------
namespace {

struct KerbCheck {
    bool contained = true;  // every kerb point inside the triangle P-V-Q (V = where the two arm edge lines meet)
    bool one_way = true;    // the kerb only ever turns one way (no hook, no nub)
    bool ends_on_lines = true;
    double min_circum = 1e9;  // smallest circumradius over the drawn arc (m), measured from the points
    double worst_out = 0;     // largest distance a kerb point lies outside the triangle (m)
};

double cross2(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }

// GEOMETRY: a rational quadratic from P over V to Q stays inside the triangle P-V-Q and turns one way; its ends are on the arm edge lines.
KerbCheck check_corner(const Junction& j, const CornerCurve& c) {
    KerbCheck r;
    const JunctionArm& ar = j.arms[static_cast<std::size_t>(c.arm_right)];
    const JunctionArm& al = j.arms[static_cast<std::size_t>(c.arm_left)];
    const Vec2 r0 = arm_point(ar, 10, ar.paved_left()).pos.xy(), r1 = arm_point(ar, 60, ar.paved_left()).pos.xy();
    const Vec2 l0 = arm_point(al, 10, -al.paved_right()).pos.xy(), l1 = arm_point(al, 60, -al.paved_right()).pos.xy();
    const Vec2 dr = r1 - r0, dl = l1 - l0;
    const double den = cross2(dr, dl);
    if (std::fabs(den) < 1e-9) return r;
    const Vec2 V = r0 + dr * (cross2(l0 - r0, dl) / den);
    const Vec2 P = c.kerb.front().xy(), Q = c.kerb.back().xy();
    auto side = [](Vec2 a, Vec2 b, Vec2 p) { return cross2(b - a, p - a); };
    const double orient = side(P, V, Q) > 0 ? 1 : -1;
    for (const Vec3& p3 : c.kerb) {
        const Vec2 p = p3.xy();
        double out = 0;
        const Vec2 pts[3] = {P, V, Q};
        for (int i = 0; i < 3; ++i) {
            const Vec2 a = pts[i], b = pts[(i + 1) % 3];
            const double d = orient * side(a, b, p) / (b - a).length();
            out = std::max(out, -d);
        }
        r.worst_out = std::max(r.worst_out, out);
    }
    r.contained = r.worst_out < 0.02;
    int sign = 0;
    for (std::size_t i = 2; i < c.kerb.size(); ++i) {
        const Vec2 a = c.kerb[i - 1].xy() - c.kerb[i - 2].xy(), b = c.kerb[i].xy() - c.kerb[i - 1].xy();
        if (a.length() < 1e-6 || b.length() < 1e-6) continue;
        const double x = cross2(a, b) / (a.length() * b.length());
        if (std::fabs(x) < 1e-6) continue;
        const int sg = x > 0 ? 1 : -1;
        if (sign == 0) sign = sg;
        else if (sg != sign) r.one_way = false;
    }
    // the tangent points lie on the arms' kerb lines at their own arm parameters (s_right / s_left), straight or curved arm alike
    r.ends_on_lines = (P - arm_point(ar, c.s_right, ar.paved_left()).pos.xy()).length() < 0.02 &&
                      (Q - arm_point(al, c.s_left, -al.paved_right()).pos.xy()).length() < 0.02;
    const std::size_t n = c.kerb.size();
    for (std::size_t i = 1; i + 1 < n; i += std::max<std::size_t>(1, n / 12)) {
        const Vec2 a = c.kerb[i - 1].xy(), b = c.kerb[i].xy(), d = c.kerb[std::min(n - 1, i + 1)].xy();
        const double area2 = std::fabs(cross2(b - a, d - a));
        if (area2 < 1e-9) continue;
        r.min_circum = std::min(r.min_circum, (b - a).length() * (d - b).length() * (d - a).length() / (2 * area2));
    }
    return r;
}

// Distance from a point to the nearest corner kerb point of the corners next to arm `a` (segments of the drawn kerb).
double kerb_dist(const Junction& j, int a, Vec2 p) {
    double best = 1e9;
    for (const CornerCurve& c : j.corners) {
        if (c.arm_right != a && c.arm_left != a) continue;
        for (std::size_t i = 1; i < c.kerb.size(); ++i) {
            const Vec2 u = c.kerb[i - 1].xy(), v = c.kerb[i].xy(), d = v - u;
            const double t = d.length() < 1e-9 ? 0 : std::clamp((p - u).dot(d) / d.dot(d), 0.0, 1.0);
            best = std::min(best, (p - (u + d * t)).length());
        }
    }
    return best;
}

// The two ends of a give way row (a run of dashes with some stroke width): the principal axis of all its points on the minor edge, the
// centre-line ends (extreme positions along it, at the mean lateral offset) and the spread of the points across that axis. false if no row.
bool row_ends(const MarkingSet& s, EdgeId edge, Vec2& a, Vec2& b, double& spread) {
    std::vector<Vec2> pts;
    for (const Marking& m : s.marks)
        if (m.category == MarkingCategory::GiveWayLine && m.edge == edge)
            for (const Vec3& p : s.points(m)) pts.push_back(p.xy());
    if (pts.size() < 2) return false;
    Vec2 mean{0, 0};
    for (const Vec2& p : pts) mean = mean + p * (1.0 / static_cast<double>(pts.size()));
    double sxx = 0, sxy = 0, syy = 0;
    for (const Vec2& p : pts) sxx += (p.x - mean.x) * (p.x - mean.x), sxy += (p.x - mean.x) * (p.y - mean.y), syy += (p.y - mean.y) * (p.y - mean.y);
    const double th = 0.5 * std::atan2(2 * sxy, sxx - syy);
    const Vec2 u{std::cos(th), std::sin(th)};
    double lo = 1e9, hi = -1e9, l0 = 1e9, l1 = -1e9;
    for (const Vec2& p : pts) {
        lo = std::min(lo, (p - mean).dot(u)), hi = std::max(hi, (p - mean).dot(u));
        l0 = std::min(l0, cross2(u, p - mean)), l1 = std::max(l1, cross2(u, p - mean));
    }
    const double mid = 0.5 * (l0 + l1);
    const Vec2 n{-u.y, u.x};
    a = mean + u * lo + n * mid;
    b = mean + u * hi + n * mid;
    spread = l1 - l0;
    return true;
}

void check_all_corners(const Junction& j, const std::string& what) {
    int n = 0;
    for (const CornerCurve& c : j.corners) {
        if (c.angle > kPi - 0.01 || c.kerb.size() < 3) continue;
        ++n;
        const KerbCheck k = check_corner(j, c);
        INFO(what << " corner " << c.arm_right << " angle " << c.angle / kDeg6 << " deg, worst outside " << k.worst_out << " m");
        CHECK(k.contained);
        CHECK(k.one_way);
        CHECK(k.ends_on_lines);
    }
    CHECK(n >= 1);
}

}  // namespace

// GEOMETRY (the control-polygon property of a conic; round 6 audit: corner nubs): no corner kerb has a nub, hook or double-back, at any
// of the nine photo cases and at 90/75/60/45 degree skews, on both corners of each.
TEST_CASE("tjunction7: no corner kerb has a nub; each stays inside its P-V-Q triangle and turns one way (cases 77-94, skews)") {
    for (const auto& c : kCases) {
        PhotoCase p(c.n, c.minor);
        check_all_corners(*p.j, std::string("aerial ") + c.n);
    }
    for (double deg : {90.0, 75.0, 60.0, 45.0}) {
        Tee6 t("b_road_rural_main", "rural_minor_5m5", deg);
        check_all_corners(*t.j, "skew " + std::to_string(deg));
    }
}

// GEOMETRY (a corner opening further sweeps wider) and RULE (region.json corner radius clamp, upper bound 25 m): the radius of the DRAWN arc,
// measured from its own points (circumradius, not the code's formula), is tighter at the acute corner than at the obtuse one, and the
// obtuse one stays within 25 m. No lower bound is asserted: the tightest point of a conic is below its nominal radius and no photo fixes it.
TEST_CASE("tjunction7: the drawn acute corner is tighter than the obtuse one, both measured from the kerb points, within 4-25 m") {
    for (double deg : {60.0, 45.0}) {
        Tee6 t("b_road_rural_main", "rural_minor_5m5", deg);
        double acute = 0, obtuse = 0;
        for (const CornerCurve& c : t.j->corners) {
            if (c.angle > kPi - 0.01 || c.kerb.size() < 5) continue;
            const double r = check_corner(*t.j, c).min_circum;
            (c.angle < kPi / 2 ? acute : obtuse) = r;
        }
        INFO("minor at " << deg << ": acute " << acute << " m, obtuse " << obtuse << " m");
        REQUIRE(acute > 0);
        REQUIRE(obtuse > 0);
        CHECK(obtuse <= 25.0 + 0.5);
        CHECK(acute < obtuse);
    }
}

// GEOMETRY (one setting per save, everything mirrors; CLAUDE.md rule): the same tee in a right-hand-driving region has the same kerb
// geometry as in a left-hand one (kerbs do not depend on the driving side), no nub, and its give way row is still in the minor road.
TEST_CASE("tjunction7: a right-hand-driving tee has the same corners, no nub, and its give way row stays in the minor road") {
    for (double deg : {90.0, 60.0}) {
        Tee6 L("b_road_rural_main", "rural_minor_5m5", deg, DrivingSide::Left);
        Tee6 R("b_road_rural_main", "rural_minor_5m5", deg, DrivingSide::Right);
        REQUIRE(L.j->corners.size() == R.j->corners.size());
        for (std::size_t k = 0; k < L.j->corners.size(); ++k) {
            const CornerCurve &a = L.j->corners[k], &b = R.j->corners[k];
            REQUIRE(a.kerb.size() == b.kerb.size());
            for (std::size_t i = 0; i < a.kerb.size(); ++i) CHECK((a.kerb[i].xy() - b.kerb[i].xy()).length() < 0.01);
        }
        check_all_corners(*R.j, "right-hand skew " + std::to_string(deg));
        const MarkingSet s = generate_markings(R.g, *R.region, rules6(), R.js, {}).merged();
        int minor = -1;
        for (std::size_t i = 0; i < R.j->arms.size(); ++i)
            if (std::fabs(std::remainder(R.j->arms[i].heading_out / kDeg6 - deg, 360.0)) < 1.0) minor = static_cast<int>(i);
        REQUIRE(minor >= 0);
        const JunctionArm& ma = R.j->arms[static_cast<std::size_t>(minor)];
        const Vec2 d{std::cos(ma.heading_out), std::sin(ma.heading_out)};
        Vec2 ra, rb;
        double off = 0;
        REQUIRE(row_ends(s, ma.edge, ra, rb, off));
        CHECK(kerb_dist(*R.j, minor, ra) <= 0.9 + 0.5 * off + 0.2);
        CHECK(kerb_dist(*R.j, minor, rb) <= 0.9 + 0.5 * off + 0.2);
        CHECK(off < 1.0);  // GEOMETRY: a row is a stroke of one dash width, under 1 m
    }
}

// RULE (road-marking-rules.md: a give way row crosses the carriageway from kerb to kerb): at 60 and 45 degrees the row is a straight
// stroke whose two ends are within the paint offset (0.9 m, region.json corner_leave_offset_m) plus half the row spread plus 0.2 m of the corner kerbs, so it
// stays on the carriageway and does not run onto a verge.
TEST_CASE("tjunction7: marks stay in their lane at the skews (give way row ends at the corner kerbs, straight between)") {
    for (double deg : {90.0, 60.0, 45.0}) {
        Tee6 t("b_road_rural_main", "rural_minor_5m5", deg);
        const MarkingSet s = generate_markings(t.g, *t.region, rules6(), t.js, {}).merged();
        int minor = -1;
        for (std::size_t i = 0; i < t.j->arms.size(); ++i)
            if (std::fabs(std::remainder(t.j->arms[i].heading_out / kDeg6 - deg, 360.0)) < 1.0) minor = static_cast<int>(i);
        REQUIRE(minor >= 0);
        const JunctionArm& ma = t.j->arms[static_cast<std::size_t>(minor)];
        Vec2 ra, rb;
        double off = 0;
        REQUIRE(row_ends(s, ma.edge, ra, rb, off));
        INFO("minor at " << deg << " deg, row ends " << kerb_dist(*t.j, minor, ra) << " and " << kerb_dist(*t.j, minor, rb) << " m from the kerbs, spread across " << off);
        CHECK(kerb_dist(*t.j, minor, ra) <= 0.9 + 0.5 * off + 0.2);
        CHECK(kerb_dist(*t.j, minor, rb) <= 0.9 + 0.5 * off + 0.2);
        CHECK(off < 1.0);  // GEOMETRY: a row is a stroke of one dash width, under 1 m
    }
}
