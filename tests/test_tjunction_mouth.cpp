// Priority T-junction mouth (rural, round 2: docs/progress/tjunction2). Every expected value below names the photo
// measurement it comes from (rectified 12.5 cm orthophotos, 24 px per metre after rotating the main road level; see
// docs/progress/tjunction2/STATUS.md "Measurements") or the written rule:
//   aerial/77: edge line to edge line 6.96 m; the give way line lies ON the edge line and runs the whole mouth from fillet tangent
//              point to fillet tangent point (22.9 m); two rows from the minor centre line to the inbound corner, one row beyond it;
//              the minor centre line stops 0.3 m short of the line; the far edge line is unbroken; the near edge line stops at the
//              mouth; the triangle base is 3.6 to 4.9 m back from the line (78: 2.5, 79: 3.5).
//   aerial/80: the same (23.5 m mouth, triangle base 3.6 m back).
//   docs/road-marking-rules.md "Priority junctions": a give way line on the minor road, warning lines on the major road.
// Parameterised over the T angle (90, 60, 45 degrees and their mirrors), the side the minor road leaves on and the driving side.
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <vector>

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
    // The major road runs along the x axis; the minor road leaves at heading minor_deg (90 = square T on the +y side, negative = the other side).
    TNet(const char* major_type, const char* minor_type, double minor_deg, DrivingSide side) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        p.value->driving_side = side;
        region = std::make_shared<const RegionPack>(*p);
        g.set_region(region);
        major_e = spoke(0, 150, major_type);
        major_w = spoke(180, 150, major_type);
        minor = spoke(minor_deg, 150, minor_type);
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

int arm_index(const Junction& j, EdgeId e) {
    for (std::size_t i = 0; i < j.arms.size(); ++i)
        if (j.arms[i].edge == e) return static_cast<int>(i);
    return -1;
}

struct Pts {
    double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    int n = 0;
    void add(Vec3 p) { x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y), ++n; }
};

struct Case {
    double deg;  // minor road heading
    DrivingSide side;
};

std::vector<Case> cases() {
    std::vector<Case> v;
    for (double d : {90.0, 60.0, 120.0, 45.0, 135.0, -90.0, -60.0, -45.0})
        for (DrivingSide s : {DrivingSide::Left, DrivingSide::Right}) v.push_back({d, s});
    return v;
}

// Everything the tests below need, measured once per case from the generated junction.
struct Mouth {
    TNet t;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    int minor_arm = -1;
    double side = 1;        // +1: the minor road is on the +y side of the major road
    double paved = 0;       // major road paved half width (junction outline)
    double edge = 0;        // major road edge-line lateral (mean |y| of its edge-line marks away from the junction)
    double xa = 0, xb = 0;  // fillet tangent points on the major road's near edge (x), xa < xb
    Mouth(const char* major, const char* minor, const Case& c, const MarkingRules* rules = nullptr) : t(major, minor, c.deg, c.side) {
        js = build_junctions(t.g, *t.region, {});
        j = js.find(t.centre);
        REQUIRE(j);
        REQUIRE_MESSAGE(!j->degraded, j->degraded_reason);
        s = generate_markings(t.g, *t.region, rules ? *rules : rules_uk(), js, {}).merged();
        minor_arm = arm_index(*j, t.minor);
        REQUIRE(minor_arm >= 0);
        side = c.deg > 0 ? 1 : -1;
        paved = j->arms[static_cast<std::size_t>(arm_index(*j, t.major_e))].paved_left();
        double sum = 0;
        int cnt = 0;
        for (const Marking& m : s.marks)
            if (m.category == MarkingCategory::EdgeLine && (m.edge == t.major_e || m.edge == t.major_w))
                for (const Vec3& p : s.points(m))
                    if (std::fabs(p.x) > 60 && p.y * side > 0) sum += std::fabs(p.y), ++cnt;
        REQUIRE(cnt > 0);
        edge = sum / cnt;
        std::vector<double> xs;
        // where the painted marks of each corner begin on the major road's near edge (CornerCurve::paint_right / paint_left; the kerb itself is
        // drawn whole and tangent, tjunction7)
        for (const CornerCurve& cc : j->corners)
            if (cc.kerb.size() >= 2) {
                const JunctionArm &ar = j->arms[static_cast<std::size_t>(cc.arm_right)], &al = j->arms[static_cast<std::size_t>(cc.arm_left)];
                const Vec3 pr = arm_point(ar, cc.paint_right > 0 ? cc.paint_right : cc.s_right, ar.paved_left()).pos;
                const Vec3 pl = arm_point(al, cc.paint_left > 0 ? cc.paint_left : cc.s_left, -al.paved_right()).pos;
                for (const Vec3& p : {pr, pl})
                    if (std::fabs(p.y * side - paved) < 0.02) xs.push_back(p.x);
            }
        REQUIRE(xs.size() == 2);
        xa = std::min(xs[0], xs[1]);
        xb = std::max(xs[0], xs[1]);
    }
    std::vector<const Marking*> of(MarkingCategory cat) const {
        std::vector<const Marking*> v;
        for (const Marking& m : s.marks)
            if (m.category == cat) v.push_back(&m);
        return v;
    }
    double lat(const Vec3& p) const { return p.y * side; }  // + = toward the minor road
};

std::string label(const Case& c) {
    return "minor " + std::to_string(static_cast<int>(c.deg)) + " deg, " + (c.side == DrivingSide::Left ? "left" : "right") + "-hand";
}

}  // namespace

TEST_CASE("T junction mouth: junction surface is the carriageway plus the minor road plus two fillets (aerial 77, 80)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        // aerial/77, 80, 81: the far side of the main road is just the straight carriageway edge: no fill beyond it (round 1 had a
        // 2.4 m x 33 m slab there), and it does reach the paved edge (no notch)
        REQUIRE(m.j->carriageway.size() >= 1);
        double far_max = 0;
        for (const auto& ring : m.j->carriageway)
            for (const Vec2& p : ring) far_max = std::max(far_max, -m.side * p.y);
        CHECK(far_max <= m.paved + 1e-3);
        CHECK(far_max >= m.paved - 1e-3);
        // no step where the junction meets the minor road: its outline on the trim line is exactly the minor road's paved width
        const JunctionArm& arm = m.j->arms[static_cast<std::size_t>(m.minor_arm)];
        const double trim = m.j->trims[static_cast<std::size_t>(m.minor_arm)];
        const Vec2 dir{std::cos(arm.heading_out), std::sin(arm.heading_out)}, nl{-dir.y, dir.x};
        double lmax = -1e9, lmin = 1e9;
        for (const auto& ring : m.j->carriageway)
            for (const Vec2& p : ring) {
                const Vec2 r = p - m.j->pos.xy();
                if (std::fabs(r.dot(dir) - trim) < 1e-3) lmax = std::max(lmax, r.dot(nl)), lmin = std::min(lmin, r.dot(nl));
            }
        CHECK(std::fabs(lmax - arm.paved_left()) < 1e-3);  // within 1 mm: the window the outline points were selected in
        CHECK(std::fabs(lmin + arm.paved_right()) < 1e-3);
        // mouth width along the main edge, from where the drawn kerb leaves the edge on one side to where it rejoins it on the other: minor road +
        // two kerb returns, 22.9 m (77) and 23.5 m (80) painted runs for a 5.8 to 6.5 m minor road at 90 degrees (measured on the orthophotos)
        if (std::fabs(c.deg) == 90) {
            CHECK(m.xb - m.xa > 18.0);
            CHECK(m.xb - m.xa < 27.0);
        }
    }
}

TEST_CASE("T junction mouth: give-way line lies on the major edge line from tangent point to tangent point, at any angle (aerial 77, 80)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        Pts gw;
        for (const Marking* mk : m.of(MarkingCategory::GiveWayLine)) {
            CHECK(mk->edge == m.t.minor);
            for (const Vec3& p : m.s.points(*mk)) {
                gw.add(p);
                // on the edge line (envelope 0.9 m for the high-speed style): never inside a major lane or beyond the edge
                CHECK(m.lat(p) >= m.edge - 0.46);
                CHECK(m.lat(p) <= m.edge + 0.46);
            }
        }
        REQUIRE(gw.n > 0);
        // runs the whole mouth: within 0.6 m of each fillet tangent point (a line half a lane short fails this)
        CHECK(gw.x0 <= m.xa + 0.6);
        CHECK(gw.x0 >= m.xa - 0.6);
        CHECK(gw.x1 >= m.xb - 0.6);
        CHECK(gw.x1 <= m.xb + 0.6);
    }
}

TEST_CASE("T junction mouth: two rows over the inbound half, one row over the other half (aerial 77, 80)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        const JunctionArm& arm = m.j->arms[static_cast<std::size_t>(m.minor_arm)];
        const Vec2 dir{std::cos(arm.heading_out), std::sin(arm.heading_out)}, nl{-dir.y, dir.x};
        const double x_c = dir.x * (m.side * m.edge / dir.y);  // x where the minor road's axis crosses the edge line
        double lo = 1e9, hi = -1e9;
        for (const LaneRef& l : arm.lanes)
            if (l.inbound) lo = std::min(lo, l.lateral - l.width / 2), hi = std::max(hi, l.lateral + l.width / 2);
        const double lane_x = nl.x * ((lo + hi) / 2);  // the inbound lane's offset in x from the axis (the sign says which half)
        std::set<int> rows_in, rows_out;
        for (const Marking* mk : m.of(MarkingCategory::GiveWayLine)) {
            Vec2 ctr{0, 0};
            for (const Vec3& p : m.s.points(*mk)) ctr = ctr + p.xy();
            ctr = ctr * (1.0 / mk->count);
            if (std::fabs(ctr.x - x_c) < 1.5) continue;
            const bool inbound = (ctr.x - x_c) * lane_x > 0;
            (inbound ? rows_in : rows_out).insert(static_cast<int>(std::lround((ctr.y * m.side) / 0.21)));  // 0.21 m = the strand offset
        }
        CHECK(rows_in.size() == 2);
        CHECK(rows_out.size() == 1);
    }
}

TEST_CASE("T junction mouth: far edge line unbroken, near edge line replaced by the give-way line (aerial 77, 80, 81)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        std::vector<std::pair<double, double>> far;
        for (const Marking* mk : m.of(MarkingCategory::EdgeLine)) {
            Pts p;
            for (const Vec3& q : m.s.points(*mk)) p.add(q);
            if (p.n == 0) continue;
            const double ymid = (p.y0 + p.y1) / 2 * m.side;
            if (std::fabs(ymid + m.edge) < 0.5) {  // far side
                CHECK(m.s.style_id(*mk).rfind("edge_mouth", 0) != 0);
                far.push_back({p.x0, p.x1});
            } else if (std::fabs(ymid - m.edge) < 0.5) {  // near side: nothing between the tangent points
                CHECK_MESSAGE(!(p.x0 > m.xa + 0.3 && p.x1 < m.xb - 0.3), "near edge line dash inside the mouth");
            }
        }
        std::sort(far.begin(), far.end());
        double reach = -20;
        for (const auto& [a, b] : far) {
            if (b < -20) continue;
            CHECK(a <= reach + 0.05);
            reach = std::max(reach, b);
        }
        CHECK(reach >= 20);
    }
}

TEST_CASE("T junction mouth: centre stub stops 0.3 m short of the line, triangle 2 to 5 m behind it (aerial 77, 80)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        const JunctionArm& arm = m.j->arms[static_cast<std::size_t>(m.minor_arm)];
        const Vec2 dir{std::cos(arm.heading_out), std::sin(arm.heading_out)}, nl{-dir.y, dir.x};
        const double sin_a = std::fabs(dir.y);
        // the minor road's centre line (a warning line near the junction) ends 0.3 m short of the line's far strand edge, along the axis
        double s_min = 1e9;
        for (const Marking* mk : m.of(MarkingCategory::CentreLine))
            if (mk->edge == m.t.minor)
                for (const Vec3& p : m.s.points(*mk)) s_min = std::min(s_min, (p.xy() - m.j->pos.xy()).dot(dir));
        REQUIRE(s_min < 1e8);
        const double s_axis = m.side * m.edge / dir.y;
        const double stub_gap = s_min - (s_axis + 0.45 / sin_a);
        CHECK(stub_gap >= 0.3 - 0.15);
        CHECK(stub_gap <= 0.3 + 0.25);
        // triangle base: along the axis from the line's far edge at the inbound lane centre
        double lo = 1e9, hi = -1e9;
        for (const LaneRef& l : arm.lanes)
            if (l.inbound) lo = std::min(lo, l.lateral - l.width / 2), hi = std::max(hi, l.lateral + l.width / 2);
        const double c_in = (lo + hi) / 2;
        const double s_lane = (m.side * m.edge - nl.y * c_in) / dir.y;
        double tri_min = 1e9;
        int tri_n = 0;
        for (const Marking* mk : m.of(MarkingCategory::GiveWayTriangle))
            for (const Vec3& p : m.s.points(*mk)) tri_min = std::min(tri_min, (p.xy() - m.j->pos.xy()).dot(dir)), ++tri_n;
        REQUIRE(tri_n > 0);
        const double back = tri_min - (s_lane + 0.45 / sin_a);
        CHECK(back >= 2.0);  // from the far edge of the line: aerial 77 4.5 m, 78 2.1 m, 79 3.0 m, 80 3.15 m
        CHECK(back <= 5.0);
    }
}

TEST_CASE("T junction mouth: with give_way.skip_unmarked on, a single-track lane is left unmarked and the through road's broken edge line crosses its mouth (aerial 89 reading)") {
    MarkingRules r = rules_uk();
    r.give_way.skip_unmarked = true;
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "country_lane", c, &r);
        // aerial/89 (4.4 m lane): only a thin broken row along the main edge, the broken edge line (edge_mouth style) across the mouth, no give way
        // line and no triangle; this is the opt-in reading (the default paints the lane: aerial/90 and 91 carry the line)
        CHECK(m.of(MarkingCategory::GiveWayLine).empty());
        CHECK(m.of(MarkingCategory::GiveWayTriangle).empty());
        Pts mouth;
        for (const Marking* mk : m.of(MarkingCategory::EdgeLine))
            if (m.s.style_id(*mk).rfind("edge_mouth", 0) == 0)
                for (const Vec3& p : m.s.points(*mk)) mouth.add(p);
        REQUIRE(mouth.n > 0);
        CHECK(mouth.x0 <= m.xa + 1.2);
        CHECK(mouth.x0 >= m.xa - 0.2);
        CHECK(mouth.x1 >= m.xb - 1.2);
        CHECK(mouth.x1 <= m.xb + 0.2);
    }
}

TEST_CASE("T junction mouth: a single-track lane has the give-way line by default, as long as its mouth, plus a triangle on the lane (aerial 90, 91)") {
    const MarkingRules r = rules_uk();
    CHECK_FALSE(r.give_way.skip_unmarked);
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "country_lane", c, &r);
        Pts gw;
        for (const Marking* mk : m.of(MarkingCategory::GiveWayLine))
            for (const Vec3& p : m.s.points(*mk)) gw.add(p);
        REQUIRE(gw.n > 0);
        // aerial/90: the double dotted line runs the whole mouth of a lane at a skew (about 31 m); aerial/89: 18.7 m at a square T. Never the 29 m
        // apron of round 1 across a 3.5 m lane at a square T.
        CHECK(gw.x1 - gw.x0 >= m.xb - m.xa - 1.2);
        CHECK(gw.x1 - gw.x0 <= m.xb + 0.0 - m.xa + 1.2);
        CHECK(gw.x1 - gw.x0 < (std::fabs(c.deg) >= 80 ? 27.0 : 40.0));  // photos: 18.7 (89), 22 (91), 31 m (90 at a skew)
        CHECK(gw.x1 - gw.x0 > 3.5);
        // the worn triangle on the lane (aerial 90, 91): on the minor axis side, behind the line
        CHECK_FALSE(m.of(MarkingCategory::GiveWayTriangle).empty());
    }
}

TEST_CASE("T junction mouth: asphalt beyond the main road's edge line is 0.35 m, the rural minor road has no edge lines (aerial 77, 80, 81)") {
    for (const Case& c : cases()) {
        INFO(label(c));
        Mouth m("a_road_rural", "b_road_rural", c);
        // asphalt beyond the edge line centre: median 0.40 m of aerials 77, 78, 79, 80, 81, 94 (docs/progress/tjunction8/hardstrip.mjs; hand reads 0.48, 0.40, 0.15); round 1 had 1.2 m
        const double beyond = m.paved - m.edge;
        CHECK(beyond >= 0.15);
        CHECK(beyond <= 0.50);
        CHECK(beyond == doctest::Approx(0.40));
        // the minor roads of 77, 80, 81, 78, 79 carry a centre line and no edge lines
        for (const Marking* mk : m.of(MarkingCategory::EdgeLine)) CHECK(mk->edge != m.t.minor);
        bool centre = false;
        for (const Marking* mk : m.of(MarkingCategory::CentreLine)) centre = centre || mk->edge == m.t.minor;
        CHECK(centre);
    }
}
