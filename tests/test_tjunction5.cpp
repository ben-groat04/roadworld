// Priority T-junction, round 5 (docs/progress/tjunction5). Every expected value names where it comes from:
//   * photo measurements on the Oxfordshire 12.5 cm orthophotos (8 px per metre), kerb traces in docs/progress/tjunction5/traces.json and the
//     fitted corner table in docs/progress/tjunction5/FIT.md (photo numbers; the photos themselves are private and not in the repository);
//   * docs/road-marking-rules.md (DfT TSM Ch5) where a mark has a written rule;
//   * the geometric definition of the thing tested (a reach ratio is a ratio of tangent lengths).
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/lanes.h"
#include "cp/markings.h"
#include "cp/road_commands.h"
#include "tjunction_styles.h"

using namespace cp;
using namespace cp::test_styles;

namespace {

constexpr double kD5 = kPi / 180;

struct Tee5 {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    EdgeId major_e, major_w, minor;
    // major_e / major_w along +x / -x, the minor road along minor_deg. `mut` may edit the region pack (driving side) before the graph sees it.
    Tee5(const Styled& east_type, const Styled& west_type, const Styled& minor_type, double minor_deg, bool right_hand = false) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        RegionPack copy = *p;
        if (right_hand) copy.driving_side = DrivingSide::Right;
        region = std::make_shared<const RegionPack>(std::move(copy));
        g.set_region(region);
        major_e = spoke(0, 150, east_type);
        major_w = spoke(180, 150, west_type);
        minor = spoke(minor_deg, 150, minor_type);
    }
    EdgeId spoke(double deg, double len, const Styled& styled) {
        DrawRoadSpec s;
        s.road_type = styled.type;
        RoadEnd c, far;
        far.pos = {len * std::cos(deg * kD5), len * std::sin(deg * kD5), 0};
        c.pos = {0, 0, 0};
        c.existing_node = centre;
        s.start = c;
        s.end = far;
        REQUIRE(st.execute(make_draw_road(s)));
        const Edge& e = g.edges().rbegin()->second;
        if (!centre.valid()) centre = e.a;
        const EdgeId id = e.id;
        const bool style_set = st.execute(make_set_edge_style(id, styled.style));
        REQUIRE(style_set == !styled.style.is_default());  // a default style is a no-op the stack refuses; any other must apply
        return id;
    }
};

const MarkingRules& rules5() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct Built5 {
    Tee5 t;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    Built5(const Styled& east, const Styled& west, const Styled& minor, double deg = 90, bool right_hand = false) : t(east, west, minor, deg, right_hand) {
        js = build_junctions(t.g, *t.region, {});
        j = js.find(t.centre);
        REQUIRE(j);
        REQUIRE_MESSAGE(!j->degraded, j->degraded_reason);
        s = generate_markings(t.g, *t.region, rules5(), js, {}).merged();
    }
    int count(MarkingCategory c) const {
        int n = 0;
        for (const Marking& m : s.marks)
            if (m.category == c) ++n;
        return n;
    }
    // bounding box of a mark
    static void bbox(const MarkingSet& ms, const Marking& m, double& x0, double& x1, double& y0, double& y1) {
        x0 = y0 = 1e9;
        x1 = y1 = -1e9;
        for (const Vec3& q : ms.points(m)) x0 = std::min(x0, q.x), x1 = std::max(x1, q.x), y0 = std::min(y0, q.y), y1 = std::max(y1, q.y);
    }
};

}  // namespace

TEST_CASE("tjunction5: an edge may carry a hard margin on one side only, as style data (aerial 90); the default rural A has none of it") {
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(p, p.error);
    const RoadType* t = p->road_type("a_road_rural");
    REQUIRE(t);
    Edge e;
    e.style = solid90();
    const std::vector<Lane> lanes = instantiate_lanes(e, *t, p->driving_side);
    int strips_left = 0, strips_right = 0;
    double margin = 0;
    for (const Lane& l : lanes)
        if (l.lane_type == "hard_strip") (l.offset > 0 ? strips_left : strips_right)++, margin = l.width;
    CHECK(strips_left == 1);  // one pale margin, on the village side only (aerial 90) ...
    CHECK(strips_right == 0);
    CHECK(margin == doctest::Approx(2.4));  // ... 2.4 m wide
    e.style = EdgeStyle{};  // the unstyled default (no photo's margin): the type's own 0.125 m strip each side
    // the mirrored types are unchanged: a_road_rural has a hard strip each side
    const RoadType* a = p->road_type("a_road_rural");
    REQUIRE(a);
    int both = 0;
    for (const Lane& l : instantiate_lanes(e, *a, p->driving_side)) both += l.lane_type == "hard_strip";
    CHECK(both == 2);
}

TEST_CASE("tjunction5: a corner's reach ratio is the ratio of its two tangent lengths and the curve stays tangent to both kerbs") {
    Tee5 t("b_road_rural_main", "b_road_rural_main", "rural_minor_5m5", 90);
    for (double reach : {1.0, 2.0, 0.5}) {
        INFO("reach " << reach);
        JunctionOverrides ov;
        // corner between the minor arm (north) and the east arm: key {node, arm j's edge, arm k's edge}
        const double r = 10.0;
        for (const auto& [id, e] : t.g.edges()) (void)id, (void)e;
        ov.corner_radius[CornerKey{t.centre, t.minor, t.major_e}] = r;
        ov.corner_taper[CornerKey{t.centre, t.minor, t.major_e}] = reach;  // tau = (length along arm k) / (along arm j); arm k = east
        JunctionSet js = build_junctions(t.g, *t.region, ov);
        const Junction* j = js.find(t.centre);
        REQUIRE(j);
        const CornerCurve* cc = nullptr;
        for (const CornerCurve& c : j->corners)
            if (c.angle < kPi - 0.01 && std::fabs(c.kerb.front().y) < std::fabs(c.kerb.back().y) && c.kerb.back().x > 0) cc = &c;
        REQUIRE(cc);
        REQUIRE(cc->kerb.size() >= 3);
        const Vec3 p = cc->conic_p, q = cc->conic_q;  // the conic's own tangent points: p on the east arm's kerb line (y = const), q on the minor arm's (x = const); the drawn kerb is cut short of them
        const double lk = std::fabs(q.x - p.x), lj = std::fabs(p.y - q.y);  // tangent lengths from the kerb-line vertex (q.x, p.y)
        CHECK(lk / lj == doctest::Approx(reach).epsilon(1e-6));
        CHECK(lk * lj == doctest::Approx(r * r).epsilon(1e-6));  // a circle (reach 1) has both lengths r at a square corner; the product stays r^2
        // tangent at both ends: the first / last kerb segments run along the arm kerb lines
        // the cut is a taper tangent to the curve: no kink where it joins (first / last segment directions agree with the next to within 12 degrees: a leave nearer the vertex than the curve's tangent allows joins by a short chord, rule: no corner reads as a polygon, source: round-6 design bound, kinks measured 5-10 degrees)
        const auto ang = [](Vec3 a, Vec3 b, Vec3 c2) { const Vec2 u = b.xy() - a.xy(), v = c2.xy() - b.xy(); return std::fabs(std::atan2(u.cross(v), u.dot(v))); };
        CHECK(ang(cc->kerb[0], cc->kerb[1], cc->kerb[2]) < 12.0 * kPi / 180);
        const std::size_t nk = cc->kerb.size();
        CHECK(ang(cc->kerb[nk - 3], cc->kerb[nk - 2], cc->kerb[nk - 1]) < 12.0 * kPi / 180);
        // the carriageway fills the corner: the vertex is inside the junction surface, the curve's mid point is not outside the kerb-line vertex
        const Vec3 mid = cc->kerb[cc->kerb.size() / 2];
        CHECK(mid.x >= q.x - 1e-6);  // inside the rectangle spanned by the kerb-line vertex and the two tangent points ...
        CHECK(mid.y >= p.y - 1e-6);
        CHECK((mid.x - q.x) + (mid.y - p.y) <= 0.5 * (lk + lj) + 1e-6);  // ... and nearer the vertex than the chord's middle: the corner is filled, not cut off
    }
}

TEST_CASE("tjunction5: the pavement strip of a kerbed side road dies away on the kerb return beside a kerbless main road (no square end)") {
    Tee5 t("a_road_rural", "a_road_rural", "residential", 90);
    JunctionSet js = build_junctions(t.g, *t.region, {});
    const Junction* j = js.find(t.centre);
    REQUIRE(j);
    REQUIRE(!j->pavements.empty());
    for (const std::vector<Vec2>& ring : j->pavements) {
        // the end of the strip beside the main road (largest |x|: the kerb return runs out along the main road): a tip, not a block as wide as
        // the footway (2 m). Within 1 m of the tip the strip is under 0.35 m across.
        double xtip = 0;
        for (const Vec2& v : ring) xtip = std::max(xtip, std::fabs(v.x));
        double ylo = 1e9, yhi = -1e9;
        for (const Vec2& v : ring)
            if (std::fabs(v.x) > xtip - 1.0) ylo = std::min(ylo, v.y), yhi = std::max(yhi, v.y);
        CHECK(yhi - ylo < 0.35);
    }
}

TEST_CASE("tjunction5: the centre ladder of an A road runs on through a side-road mouth (aerial 94); a B road keeps its rung boxes opposite the mouth too (aerial 80, round 6)") {
    for (bool a_road : {true, false}) {
        INFO(std::string(a_road ? "a_road_rural + rural_hatched_through" : "b_road_rural_main + rural_hatched"));
        const Styled main_t = a_road ? Styled("a_road_rural", hatched_a()) : Styled("b_road_rural_main", hatched_b());
        Built5 b(main_t, main_t, "rural_apron_concrete_6m", 90);
        int rungs = 0, rails = 0;
        for (const Marking& m : b.s.marks) {
            if (m.category != MarkingCategory::CentreLine || m.edge.valid()) continue;  // the junction-interior (through) line only
            double x0, x1, y0, y1;
            Built5::bbox(b.s, m, x0, x1, y0, y1);
            if (y1 - y0 > 0.5) ++rungs;  // a rung spans the rails (0.8 m for aerial 94, 1.5 m for aerial 80), a rail is 0.2 m across
            else ++rails;
        }
        CHECK(rails >= 2);  // both rails cross the mouth in either case
        CHECK(rungs > 0);  // PHOTO aerial 80 (round 6): rung boxes stand opposite the mouth as well, so both ladders carry their rungs across
    }
}

TEST_CASE("tjunction5: aerial 90: the bold solid centre line runs through the mouth, the far carriageway has warning dashes, no arrows on the solid approach") {
    // east arm: the dashed half (set rural_warning_centre), west arm: the solid half (set rural_solid_centre)
    Built5 b(Styled("a_road_rural", warning90()), Styled("a_road_rural", solid90()), Styled("rural_track_5m", dashed90()), 90);
    int solid_west = 0, solid_east = 0, dashes_east = 0, solid_through = 0, dashes_west = 0;
    for (const Marking& m : b.s.marks) {
        if (m.category != MarkingCategory::CentreLine) continue;
        const std::string& st = b.s.style_id(m);
        if (m.edge == b.t.major_w) (st == "centre_solid_bold" ? solid_west : dashes_west)++;
        if (m.edge == b.t.major_e) (st == "centre_solid_bold" ? solid_east : dashes_east)++;
        if (!m.edge.valid() && st == "centre_solid_bold") ++solid_through;
    }
    CHECK(solid_west > 0);       // aerial 90: the bold line along the north-west approach ...
    CHECK(dashes_west == 0);     // ... right up to the trim
    CHECK(solid_through > 0);    // ... and through the mouth (aerial 90: it ends 1.7 m beyond the minor road's centre line)
    CHECK(solid_east == 0);      // the south-east carriageway has dashes (aerial 90)
    CHECK(dashes_east > 0);
    int arrows_west = 0;
    for (const Marking& m : b.s.marks)
        if (m.category == MarkingCategory::Arrow && m.edge == b.t.major_w) ++arrows_west;
    CHECK(arrows_west == 0);
}

TEST_CASE("tjunction5: the minor lanes of aerial 89, 94 carry the give way row but no triangle; aerial 91 carries a triangle under a lane-width main road; 78, 90 minors have centre dashes") {
    {  // aerial 89 and 94: worn / broken row along the main edge, no triangle, no centre line on the minor
        for (const Styled& minor : {Styled("rural_track_5m", unmarked89()), Styled("rural_apron_concrete_6m")}) {
            INFO(minor.type);
            Built5 b(Styled("b_road_rural_main", noedge()), Styled("b_road_rural_main", noedge()), minor, 90);
            CHECK(b.count(MarkingCategory::GiveWayLine) > 0);
            CHECK(b.count(MarkingCategory::GiveWayTriangle) == 0);
            int minor_centre = 0;
            for (const Marking& m : b.s.marks)
                if (m.category == MarkingCategory::CentreLine && m.edge == b.t.minor) ++minor_centre;
            CHECK(minor_centre == 0);
        }
    }
    {  // aerial 91: the main road is a 5.2 m lane (road class 58, below the class-60 triangle rule) and the faint triangle is still there
        Built5 b("rural_lane_5m", "rural_lane_5m", "rural_track_5m", 90);
        CHECK(b.count(MarkingCategory::GiveWayLine) > 0);
        CHECK(b.count(MarkingCategory::GiveWayTriangle) > 0);
    }
    {  // aerial 78 (9 m access road) and 90 (5.2 m lane): a centre dash (the warning pattern) on the minor road
        for (const Styled& minor : {Styled("rural_access_9m"), Styled("rural_track_5m", dashed90())}) {
            INFO(minor.type);
            Built5 b("b_road_rural_main", "b_road_rural_main", minor, 90);
            int minor_centre = 0;
            for (const Marking& m : b.s.marks)
                if (m.category == MarkingCategory::CentreLine && m.edge == b.t.minor) ++minor_centre;
            CHECK(minor_centre > 0);
        }
    }
}

TEST_CASE("tjunction5: a centre line carried across the mouth keeps the arms' rhythm: a full gap at each trim line (aerial 89, centre warning line 6 m marks and 3 m gaps)") {
    Built5 b(Styled("b_road_rural_main", noedge()), Styled("b_road_rural_main", noedge()), Styled("rural_track_5m", unmarked89()), 90);
    double trim_e = 0, trim_w = 0;
    for (std::size_t i = 0; i < b.j->arms.size(); ++i) {
        if (b.j->arms[i].edge == b.t.major_e) trim_e = b.j->trims[i];
        if (b.j->arms[i].edge == b.t.major_w) trim_w = b.j->trims[i];
    }
    double first = 1e9, last = -1e9;
    int n = 0;
    for (const Marking& m : b.s.marks) {
        if (m.category != MarkingCategory::CentreLine || m.edge.valid() || b.s.style_id(m) != "warning_high") continue;
        double x0, x1, y0, y1;
        Built5::bbox(b.s, m, x0, x1, y0, y1);
        first = std::min(first, x0);
        last = std::max(last, x1);
        ++n;
    }
    REQUIRE(n >= 1);
    CHECK(first == doctest::Approx(-trim_w + 3.0).epsilon(0.01));  // aerial 89: gaps about 2.9 m between marks of about 6.2 m
    CHECK(last == doctest::Approx(trim_e - 3.0).epsilon(0.01));
}

TEST_CASE("tjunction5: the single-track lane row sweeps the turn-in corner and mirrors with the driving side (aerials 90, 91, 94, FIT.md)") {
    // Rule from region.json corner_radius_by_class (lane row): turn-in 21 m / 21 m, the other corner 11 m / 12 m (photo fits).
    // radius = sqrt(run_out * set_back) * tan(theta / 2): 21 m and 11.49 m at a right angle.
    for (bool right : {false, true}) {
        INFO("right-hand " << right);
        Built5 b("b_road_rural_main", "b_road_rural_main", "rural_track_5m", 90, right);
        REQUIRE(b.j->corner_radii.size() == b.j->corners.size());
        double big = 0, small = 1e9, big_x = 0;
        for (size_t k = 0; k < b.j->corners.size(); ++k) {
            const CornerCurve& c = b.j->corners[k];
            if (c.angle > kPi - 0.01 || c.kerb.empty()) continue;  // the straight-through side has no bellmouth
            const double r = b.j->corner_radii[k];
            double mx = 0;
            for (const Vec3& q : c.kerb) mx += q.x;
            mx /= double(c.kerb.size());
            if (r > big) big = r, big_x = mx;
            small = std::min(small, r);
        }
        CHECK(big == doctest::Approx(21.0).epsilon(1e-3));
        CHECK(small == doctest::Approx(std::sqrt(11.0 * 12.0)).epsilon(1e-3));
        // turn-in corner: left-hand traffic turns left off the major road, so the minor road's corner on the side the traffic comes from
        // (west, x < 0, for a road heading east); mirrored with right-hand traffic.
        CHECK((right ? big_x > 0 : big_x < 0));
    }
}

TEST_CASE("tjunction5: rural minors and aprons keep one row for both corners (no turn-in difference on aerials 77-80)") {
    Built5 b("b_road_rural_main", "b_road_rural_main", "rural_minor_5m5", 90);
    double rmin = 1e9, rmax = 0;
    for (size_t k = 0; k < b.j->corners.size(); ++k) {
        if (b.j->corners[k].angle > kPi - 0.01) continue;
        rmin = std::min(rmin, b.j->corner_radii[k]);
        rmax = std::max(rmax, b.j->corner_radii[k]);
    }
    CHECK(rmax - rmin < 1e-6);
    CHECK(rmax == doctest::Approx(std::sqrt(14.5 * 11.0)).epsilon(0.02));  // mean fitted run-out 14.5 m, set-back 11.0 m over 8 corners
}
