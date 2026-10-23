// Priority T-junction, round 4 (docs/progress/tjunction4): road types measured from the Oxfordshire 12.5 cm orthophotos, lines the photos do
// not have, the arrows and centre strips they do have, and the wide-mouth default. Every expected value names its source:
//   photo measurements (8 px per metre, by eye +-15 %): aerial/77 main 6.7 m (edge lines, 3.3 m lanes) and minor about 5 m; aerial/80
//     minor 5.5 m; aerial/81 main about 9 m with a double broken centre strip about 1.7 m wide and lane arrows beside it, minor about 9.4 m;
//     aerial/89 main 7.2 m with no edge line, minor about 5.2 m with no give way line and no triangle; aerial/79 minor about 9 m
//     unmarked, no edge lines on the main road; aerial/90 main about 12 m with a solid centre line; aerial/94 concrete apron
//     with no paint at all; aerial/91 main about 5.2 m with no centre line.
//   docs/road-marking-rules.md: no centre line (and so no warning line replacing it) under 5.5 m.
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

constexpr double kDeg4 = kPi / 180;

struct Tee {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    EdgeId major_e, major_w, minor;
    Tee(const char* major_type, const char* minor_type, double minor_deg) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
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
        far.pos = {len * std::cos(deg * kDeg4), len * std::sin(deg * kDeg4), 0};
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

const MarkingRules& rules4() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct Built {
    Tee t;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    Built(const char* major, const char* minor, double deg = 90) : t(major, minor, deg) {
        js = build_junctions(t.g, *t.region, {});
        j = js.find(t.centre);
        REQUIRE(j);
        REQUIRE_MESSAGE(!j->degraded, j->degraded_reason);
        s = generate_markings(t.g, *t.region, rules4(), js, {}).merged();
    }
    int count(MarkingCategory c) const {
        int n = 0;
        for (const Marking& m : s.marks)
            if (m.category == c) ++n;
        return n;
    }
    int count_on(MarkingCategory c, EdgeId e) const {
        int n = 0;
        for (const Marking& m : s.marks)
            if (m.category == c && m.edge == e) ++n;
        return n;
    }
    double radius_of_corners_min() const {
        double r = 1e9;
        for (const CornerCurve& c : j->corners)
            if (c.angle < kPi - 0.01) r = std::min(r, c.requested_radius);
        return r;
    }
    double radius_of_corners_max() const {
        double r = 0;
        for (const CornerCurve& c : j->corners)
            if (c.angle < kPi - 0.01) r = std::max(r, c.requested_radius);
        return r;
    }
};

double asphalt_width(const RegionPack& r, const char* id, bool driving_only) {
    const RoadType* t = r.road_type(id);
    REQUIRE_MESSAGE(t, id);
    double w = 0;
    for (const CrossSectionSlot& s : t->half)
        if (s.lane_type == "driving" || (!driving_only && (s.lane_type == "hard_strip" || s.lane_type == "hard_shoulder"))) w += s.width;
    return 2 * w;
}

}  // namespace

TEST_CASE("tjunction4: road types carry the asphalt widths measured on the photos") {
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(p, p.error);
    const RegionPack& r = *p;
    // id, driving width, tolerance: the photo measurement (see the header) +-15 % by eye at 8 px per metre
    struct Row { const char* id; double driving; };
    for (const Row& w : {Row{"b_road_rural_main", 6.6},        // aerial/77: 6.5 to 6.75
                         Row{"rural_lane_5m", 5.2},            // aerial/91 main road: 5 to 5.6, no centre line
                         Row{"rural_minor_5m5", 5.5},          // aerial/77 and 80 minor roads: 4.8 to 5.6, with dashed centre line
                         Row{"rural_track_5m", 5.2},           // aerial/91 main and 90 minor: 5 to 5.6
                         Row{"rural_lane_5m_unmarked", 5.2},   // aerial/89 minor: 5 to 6.3
                         Row{"rural_b_main_noedge", 7.0},      // aerial/89 main 7.2, 79 main about 7
                         Row{"rural_apron_9m", 9.0},           // aerial/79 minor
                         Row{"rural_apron_concrete_6m", 6.0},  // aerial/94 minor lane (the mouth is flared by the corner radii)
                         Row{"rural_wide_minor_9m", 9.4},      // aerial/81 minor 8.8 to 10.6
                         Row{"a_road_rural_pocket", 9.1}}) {   // aerial/81 main 8.9
        CAPTURE(w.id);
        CHECK(asphalt_width(r, w.id, true) == doctest::Approx(w.driving).epsilon(0.001));
    }
    // aerial/90: about 12 m carriageway with a wide pale hard margin (3.65 m lanes + 2.4 m margins = 12.1 m of asphalt)
    CHECK(asphalt_width(r, "a_road_rural_wide", false) == doctest::Approx(12.1).epsilon(0.01));
    // the old rural widths are kept for every earlier case
    CHECK(asphalt_width(r, "a_road_rural", true) == doctest::Approx(7.3).epsilon(0.001));
    CHECK(asphalt_width(r, "b_road_rural", true) == doctest::Approx(6.4).epsilon(0.001));
}

TEST_CASE("tjunction4: a lane of the unmarked set carries no give way line and no triangle (aerial 89, 94)") {
    for (const char* minor : {"rural_lane_5m_unmarked", "rural_apron_concrete_6m"}) {
        INFO(minor);
        Built b("rural_b_main_noedge", minor);
        CHECK(b.count(MarkingCategory::GiveWayLine) == 0);
        CHECK(b.count(MarkingCategory::GiveWayTriangle) == 0);
        // and no centre line on the minor road at all
        CHECK(b.count_on(MarkingCategory::CentreLine, b.t.minor) == 0);
    }
    // controls: aerial/90, 91 and 79 lanes DO carry the line and the triangle
    for (const char* minor : {"rural_track_5m", "rural_apron_9m", "rural_minor_5m5"}) {
        INFO(minor);
        Built b("b_road_rural_main", minor);
        CHECK(b.count(MarkingCategory::GiveWayLine) > 0);
        CHECK(b.count(MarkingCategory::GiveWayTriangle) > 0);
    }
}

TEST_CASE("tjunction4: no centre line, and no warning line in its place, on a road under 5.5 m (aerial 91; rules doc)") {
    Built b("rural_lane_5m", "rural_track_5m");
    CHECK(b.count_on(MarkingCategory::CentreLine, b.t.major_e) == 0);
    CHECK(b.count_on(MarkingCategory::CentreLine, b.t.major_w) == 0);
    // control: a 6.6 m road keeps its centre line (and the warning pattern near the mouth)
    Built c("b_road_rural_main", "rural_lane_5m");
    CHECK(c.count_on(MarkingCategory::CentreLine, c.t.major_e) > 0);
    // aerial/77 and 80: the 5.5 m minor road carries centre dashes (the rule threshold is 5.5 m)
    CHECK(c.count_on(MarkingCategory::CentreLine, c.t.minor) == 0);
    Built d("b_road_rural_main", "rural_minor_5m5");
    CHECK(d.count_on(MarkingCategory::CentreLine, d.t.minor) > 0);
}

TEST_CASE("tjunction4: plain lane arrows on the main road of the aerial 81 type, none on the plain rural A") {
    Built with("a_road_rural_pocket", "rural_wide_minor_9m");
    CHECK(with.count_on(MarkingCategory::Arrow, with.t.major_e) > 0);
    CHECK(with.count_on(MarkingCategory::Arrow, with.t.major_w) > 0);
    Built without("a_road_rural", "rural_wide_minor_9m");
    CHECK(without.count(MarkingCategory::Arrow) == 0);
    // the centre strip is two broken lines about 1.7 m apart (aerial/81)
    std::vector<double> rows;
    for (const Marking& m : with.s.marks)
        if (m.category == MarkingCategory::CentreLine && m.edge == with.t.major_e) {
            double sy = 0;
            int n = 0;
            for (const Vec3& q : with.s.points(m))
                if (std::fabs(q.x) > 40) sy += q.y, ++n;
            if (n) rows.push_back(sy / n);
        }
    REQUIRE(!rows.empty());
    double lo = 1e9, hi = -1e9;
    for (double y : rows) lo = std::min(lo, y), hi = std::max(hi, y);
    CHECK(std::fabs((hi - lo) - 1.7) < 0.15);
}

TEST_CASE("tjunction4: the 12 m road of aerial 90 has a solid (double white) centre line, dashed in the last 40 m before the mouth") {
    Built b("a_road_rural_wide", "rural_track_5m");
    int solid_far = 0, solid_near = 0, dashed_near = 0;
    for (const Marking& m : b.s.marks) {
        if (m.category != MarkingCategory::CentreLine || m.edge != b.t.major_e) continue;
        const std::string& style = b.s.styles[m.style];
        double xmin = 1e9;
        for (const Vec3& q : b.s.points(m)) xmin = std::min(xmin, q.x);
        if (style == "double_white") (xmin > 35 ? solid_far : solid_near)++;
        else if (xmin < 40) ++dashed_near;
    }
    CHECK(solid_far > 0);   // aerial/90: solid line along the road
    CHECK(solid_near == 0); // ... and none within about 40 m of the mouth
    CHECK(dashed_near > 0); // the warning pattern there
}

TEST_CASE("tjunction4: the urban default has no parking bay lines or dividers (no photo shows them: aerial 86, 87)") {
    Built b("residential", "residential");
    CHECK(b.count(MarkingCategory::ParkingBay) == 0);
    Built m("main_street", "residential", 90);
    CHECK(m.count(MarkingCategory::ParkingBay) == 0);
}

TEST_CASE("tjunction4: the wide mouth is a default of the minor road type (aerial 79, 94 aprons 16 m; every other rural minor 10 m)") {
    // minor class 36 to 39 onto a road above class 55: 16 m on both corners of a square T
    for (const char* apron : {"rural_apron_9m", "rural_apron_concrete_6m"}) {
        INFO(apron);
        Built b("b_road_rural_main", apron);
        CHECK(b.radius_of_corners_min() == doctest::Approx(16.0).epsilon(1e-6));
        CHECK(b.radius_of_corners_max() == doctest::Approx(16.0).epsilon(1e-6));
    }
    for (const char* minor : {"rural_minor_5m5", "b_road_rural", "rural_wide_minor_9m"}) {
        INFO(minor);
        Built b("a_road_rural", minor);
        CHECK(b.radius_of_corners_min() == doctest::Approx(10.0).epsilon(1e-6));
        CHECK(b.radius_of_corners_max() == doctest::Approx(10.0).epsilon(1e-6));
    }
    // the wide default really is wider: mouth chord along the main edge of the apron T against the 5 m lane T
    auto chord = [](const Built& b) {
        double x0 = 1e9, x1 = -1e9;
        for (const CornerCurve& c : b.j->corners)
            for (const Vec3& p : c.kerb) x0 = std::min(x0, std::fabs(p.x)), x1 = std::max(x1, std::fabs(p.x));
        return x1;
    };
    Built wide("b_road_rural_main", "rural_apron_9m"), narrow("b_road_rural_main", "rural_lane_5m");
    CHECK(chord(wide) > chord(narrow) + 4.0);
}

TEST_CASE("tjunction4: a corner-radius table row may carry its own skew rule (region data, optional)") {
    JunctionRules r;
    CornerRadiusRule row;
    row.radius = 10;
    row.has_skew = true;
    row.skew_exponent = -1.8;
    row.skew_min = 0.45;
    row.skew_max = 2.2;
    r.corner_radius.push_back(row);
    r.skew_min = 0.6;
    r.skew_max = 1.5;
    // with the row's rule: acute corners larger, obtuse smaller, clamped
    CHECK(r.corner_skew_for(50, 90, 64 * kDeg4) == doctest::Approx(std::pow(64.0 / 90.0, -1.8)).epsilon(1e-9));
    CHECK(r.corner_skew_for(50, 90, 116 * kDeg4) == doctest::Approx(std::pow(116.0 / 90.0, -1.8)).epsilon(1e-9));
    CHECK(r.corner_skew_for(50, 90, 20 * kDeg4) == doctest::Approx(2.2));
    // a pair no row matches falls back to the junction-wide skew (angle / 90 degrees, clamped to 0.6 .. 1.5)
    JunctionRules q;
    q.skew_min = 0.6;
    q.skew_max = 1.5;
    CHECK(q.corner_skew_for(50, 90, 45 * kDeg4) == doctest::Approx(0.6));
    CHECK(q.corner_skew_for(50, 90, 120 * kDeg4) == doctest::Approx(120.0 / 90.0));
}
