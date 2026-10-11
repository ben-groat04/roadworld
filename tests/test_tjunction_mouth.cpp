// Priority T-junction mouth markings (case B of docs/progress/tjunction): every property below is demanded by a photo,
// named beside the check: street/26, gsv 180653 (A803), gsv 180248 (A40 Brynich), aerial/77, aerial/81, aerial/15.
// Rural single carriageway (a_road_rural, 7.3 m) with a b_road_rural minor road (6.4 m) from the south; and a country
// lane (no centre line) variant.
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>

#include "doctest/doctest.h"
#include "cp/markings.h"
#include "cp/road_commands.h"

using namespace cp;

namespace {

constexpr double kDegT = kPi / 180;

struct TNet {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    EdgeId major_e, major_w, minor;
    TNet(const char* major_type, const char* minor_type, DrivingSide side = DrivingSide::Left, double mirror = 1.0) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        p.value->driving_side = side;
        region = std::make_shared<const RegionPack>(*p);
        g.set_region(region);
        major_e = spoke(0, 150, major_type);
        major_w = spoke(180, 150, major_type);
        minor = spoke(-90 * mirror, 150, minor_type);
    }
    EdgeId spoke(double deg, double len, const char* type) {
        DrawRoadSpec s;
        s.road_type = type;
        RoadEnd c, far;
        far.pos = {len * std::cos(deg * kDegT), len * std::sin(deg * kDegT), 0};
        c.pos = {0, 0, 0};
        c.existing_node = centre;
        s.start = c;
        s.end = far;
        REQUIRE(st.execute(make_draw_road(s)));
        const Edge& e = g.edges().rbegin()->second;
        if (!centre.valid()) centre = e.a;
        return e.id;
    }
};

const MarkingRules& rules_uk() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct Frame {  // the minor arm's outward frame: s away from the node, lateral + = left
    Vec2 o, d;
    Vec2 rel(Vec3 p) const {
        const Vec2 v = p.xy() - o;
        return {v.dot(d), v.dot(Vec2{-d.y, d.x})};
    }
};

struct Ext {
    double s0 = 1e9, s1 = -1e9, l0 = 1e9, l1 = -1e9;
    int n = 0;
    void add(const Vec2& r) { s0 = std::min(s0, r.x), s1 = std::max(s1, r.x), l0 = std::min(l0, r.y), l1 = std::max(l1, r.y); }
};

int arm_index(const Junction& j, EdgeId e) {
    for (std::size_t i = 0; i < j.arms.size(); ++i)
        if (j.arms[i].edge == e) return static_cast<int>(i);
    return -1;
}

}  // namespace

TEST_CASE("T junction mouth: give-way line, triangle, centre stub, edge break, no ticks") {
    struct Case { DrivingSide side; double mirror; };
    for (const Case c : {Case{DrivingSide::Left, 1.0}, Case{DrivingSide::Left, -1.0}, Case{DrivingSide::Right, 1.0}, Case{DrivingSide::Right, -1.0}}) {
        TNet t("a_road_rural", "b_road_rural", c.side, c.mirror);
        const JunctionSet js = build_junctions(t.g, *t.region, {});
        const Junction* j = js.find(t.centre);
        REQUIRE(j);
        const MarkingSet s = generate_markings(t.g, *t.region, rules_uk(), js, {}).merged();
        const int ai = arm_index(*j, t.minor);
        REQUIRE(ai >= 0);
        const JunctionArm& arm = j->arms[static_cast<std::size_t>(ai)];
        const Frame fr{j->pos.xy(), {std::cos(arm.heading_out), std::sin(arm.heading_out)}};
        const double trim = j->trims[static_cast<std::size_t>(ai)];
        double lane_w = 0, lo = 1e9, hi = -1e9;
        for (const LaneRef& l : arm.lanes)
            if (l.inbound) lane_w = l.width, lo = std::min(lo, l.lateral - l.width / 2), hi = std::max(hi, l.lateral + l.width / 2);
        REQUIRE(lane_w > 0);
        const double major_half = 3.65;  // a_road_rural driving lane

        Ext gw, tri, cl;
        for (const Marking& m : s.marks) {
            Ext* e = nullptr;
            if (m.category == MarkingCategory::GiveWayLine) e = &gw;
            else if (m.category == MarkingCategory::GiveWayTriangle) e = &tri;
            else if (m.category == MarkingCategory::CentreLine && m.edge == t.minor) e = &cl;
            if (!e) continue;
            if (e != &cl) CHECK(m.edge == t.minor);
            for (const Vec3& p : s.points(m)) e->add(fr.rel(p));
            ++e->n;
        }
        REQUIRE(gw.n > 0);
        REQUIRE(tri.n == 3);

        // street/26, gsv 180653, aerial/77, aerial/81: the line is at the major road's edge, not at the trim
        CHECK(gw.s0 == doctest::Approx(major_half + 0.3).epsilon(0.02));
        CHECK(gw.s0 < trim - 5.0);
        // street/26, gsv 180653: two aligned rows of dashes (0.3 m deep, 0.3 m apart)
        CHECK(gw.s1 - gw.s0 == doctest::Approx(0.9).epsilon(0.02));
        // gsv 180653, gsv 180248: spans the whole inbound lane and runs on out to the bellmouth kerb (well beyond one lane)
        const double near_sgn = (lo + hi) > 0 ? 1.0 : -1.0;
        CHECK(gw.l1 - gw.l0 > 1.8 * lane_w);
        // this arm has a centre line, so the line stops at it (never over the exit lane)
        CHECK((near_sgn > 0 ? gw.l0 : -gw.l1) >= -0.5);

        // aerial/15, aerial/77, aerial/81: the triangle is two lane widths (1.5 to 2.5) behind the line
        const double gap = tri.s0 - gw.s1;
        CHECK(gap >= 1.5 * lane_w);
        CHECK(gap <= 2.5 * lane_w);

        // aerial/15, gsv 180248: the minor road's centre line carries on from the trim to within about 2 m of the triangle apex
        REQUIRE(cl.n > 0);
        CHECK(cl.s0 < tri.s1 + 2.5);
        CHECK(cl.s0 > tri.s1);

        // no tick marks: a longitudinal marking on the minor arm is never longer across the road than along it
        for (const Marking& m : s.marks) {
            if (m.edge != t.minor) continue;
            if (m.category != MarkingCategory::EdgeLine && m.category != MarkingCategory::CentreLine && m.category != MarkingCategory::LaneLine) continue;
            Ext e;
            for (const Vec3& p : s.points(m)) e.add(fr.rel(p));
            CHECK((e.l1 - e.l0) <= (e.s1 - e.s0) + 1e-6);
        }

        // aerial/77, gsv 180248, street/26: the major road's edge line facing the side road is broken across the mouth
        int mouth_dashes = 0, solid_in_mouth = 0;
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::EdgeLine) continue;
            Vec2 ctr{0, 0};
            for (const Vec3& p : s.points(m)) ctr = ctr + p.xy();
            ctr = ctr * (1.0 / m.count);
            const Vec2 r = fr.rel({ctr.x, ctr.y, 0});
            if (r.x < 0 || r.x > 6.0 || std::fabs(r.y) > 14.0) continue;
            if (s.style_id(m).rfind("edge_mouth", 0) == 0) ++mouth_dashes;
            else ++solid_in_mouth;
        }
        CHECK(mouth_dashes >= 6);
        CHECK(solid_in_mouth == 0);
    }
}

TEST_CASE("T junction mouth: a minor road with no centre line has the line across its whole width (street/26, aerial/77)") {
    TNet t("a_road_rural", "country_lane");
    const JunctionSet js = build_junctions(t.g, *t.region, {});
    const Junction* j = js.find(t.centre);
    REQUIRE(j);
    const MarkingSet s = generate_markings(t.g, *t.region, rules_uk(), js, {}).merged();
    const int ai = arm_index(*j, t.minor);
    REQUIRE(ai >= 0);
    const JunctionArm& arm = j->arms[static_cast<std::size_t>(ai)];
    const Frame fr{j->pos.xy(), {std::cos(arm.heading_out), std::sin(arm.heading_out)}};
    Ext gw;
    for (const Marking& m : s.marks)
        if (m.category == MarkingCategory::GiveWayLine)
            for (const Vec3& p : s.points(m)) gw.add(fr.rel(p)), ++gw.n;
    REQUIRE(gw.n > 0);
    CHECK(gw.l0 < -1.0);  // both sides of the road's axis
    CHECK(gw.l1 > 1.0);
}
