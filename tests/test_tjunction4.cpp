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
#include "cp/lanes.h"
#include "cp/road_commands.h"
#include "tjunction_styles.h"

using namespace cp;
using namespace cp::test_styles;

namespace {

constexpr double kDeg4 = kPi / 180;

struct Tee {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    EdgeId major_e, major_w, minor;
    Tee(const Styled& major_type, const Styled& minor_type, double minor_deg) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        region = std::make_shared<const RegionPack>(*p);
        g.set_region(region);
        major_e = spoke(0, 150, major_type);
        major_w = spoke(180, 150, major_type);
        minor = spoke(minor_deg, 150, minor_type);
    }
    EdgeId spoke(double deg, double len, const Styled& styled) {
        DrawRoadSpec s;
        s.road_type = styled.type;
        RoadEnd c, far;
        far.pos = {len * std::cos(deg * kDeg4), len * std::sin(deg * kDeg4), 0};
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
    Built(const Styled& major, const Styled& minor, double deg = 90) : t(major, minor, deg) {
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

// Asphalt width of a road type with an edge's own style applied (the lanes the edge instantiates).
double asphalt_width(const RegionPack& r, const Styled& styled, bool driving_only) {
    const RoadType* t = r.road_type(styled.type);
    REQUIRE_MESSAGE(t, styled.type);
    Edge e;
    e.style = styled.style;
    double w = 0;
    for (const Lane& l : instantiate_lanes(e, *t, r.driving_side))
        if (l.lane_type == "driving" || (!driving_only && (l.lane_type == "hard_strip" || l.lane_type == "hard_shoulder"))) w += l.width;
    return w;
}

}  // namespace

TEST_CASE("tjunction4: road types carry the asphalt widths measured on the photos") {
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(p, p.error);
    const RegionPack& r = *p;
    // id, driving width, tolerance: the photo measurement (see the header) +-15 % by eye at 8 px per metre
    struct Row { Styled id; double driving; };
    for (const Row& w : {Row{"b_road_rural_main", 6.6},        // aerial/77: 6.5 to 6.75
                         Row{"rural_lane_5m", 5.2},            // aerial/91 main road: 5 to 5.6, no centre line
                         Row{"rural_minor_5m5", 5.5},          // aerial/77 and 80 minor roads: 4.8 to 5.6, with dashed centre line
                         Row{"rural_track_5m", 5.2},           // aerial/91 main and 90 minor: 5 to 5.6
                         Row{{"rural_track_5m", unmarked89()}, 5.2},   // aerial/89 minor: 5 to 6.3
                         Row{{"b_road_rural_main", noedge()}, 7.0},      // aerial/89 main 7.2, 79 main about 7
                         Row{"rural_apron_9m", 9.0},           // aerial/79 minor
                         Row{"rural_apron_concrete_6m", 6.0},  // aerial/94 minor lane (the mouth is flared by the corner radii)
                         Row{{"rural_minor_5m5", wide_minor81()}, 9.4},      // aerial/81 minor 8.8 to 10.6
                         Row{{"a_road_rural", pocket81()}, 9.1}}) {   // aerial/81 main 8.9
        CAPTURE(w.id.type);
        CHECK(asphalt_width(r, w.id, true) == doctest::Approx(w.driving));
    }
    // aerial/90: two 3.65 m lanes and ONE pale hard margin of 2.4 m (village side only) = 9.7 m of asphalt; measured 10.1 m between the pale margin's outer
    // edge and the east asphalt edge on the 12.5 cm photo (+-15 % by eye); round 4 had a margin each side (12.1 m), which the photo does not show
    CHECK(asphalt_width(r, Styled("a_road_rural", solid90()), false) == doctest::Approx(9.7).epsilon(0.01));
    // the old rural widths are kept for every earlier case
    CHECK(asphalt_width(r, "a_road_rural", true) == doctest::Approx(7.3));
    CHECK(asphalt_width(r, "b_road_rural", true) == doctest::Approx(6.4));
}

TEST_CASE("tjunction4: a lane of the unmarked set carries the worn give way row but no triangle and no centre line (aerial 89, 94)") {
    // aerial 89 (zoomed 7x: a worn broken row of 0.7 m marks at about 0.85 m pitch along the main edge across the mouth) and aerial 94 (the same row
    // along the A41's edge across the apron): the row is painted; neither photo shows a triangle or a minor-road centre line (round 4 had no row: pinned a fault)
    for (const Styled& minor : {Styled("rural_track_5m", unmarked89()), Styled("rural_apron_concrete_6m")}) {
        INFO(minor.type);
        Built b(Styled("b_road_rural_main", noedge()), minor);
        CHECK(b.count(MarkingCategory::GiveWayLine) > 0);
        CHECK(b.count(MarkingCategory::GiveWayTriangle) == 0);
        CHECK(b.count_on(MarkingCategory::CentreLine, b.t.minor) == 0);
    }
    // controls: aerial/90, 91 and 79 lanes carry the line and the triangle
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
    Built with(Styled("a_road_rural", pocket81()), Styled("rural_minor_5m5", wide_minor81()));
    CHECK(with.count_on(MarkingCategory::Arrow, with.t.major_e) > 0);
    CHECK(with.count_on(MarkingCategory::Arrow, with.t.major_w) > 0);
    Built without(Styled("a_road_rural"), Styled("rural_minor_5m5", wide_minor81()));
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

TEST_CASE("tjunction4: the urban default has no parking bay lines or dividers (no photo shows them: aerial 86, 87)") {
    Built b("residential", "residential");
    CHECK(b.count(MarkingCategory::ParkingBay) == 0);
    Built m("main_street", "residential", 90);
    CHECK(m.count(MarkingCategory::ParkingBay) == 0);
}

TEST_CASE("tjunction4: bellmouths of rural minor roads and aprons are given by tangent lengths measured on aerial 77, 78, 79, 80") {
    // region.json corner_radius_by_class: run-out 14.5 m along the major road's kerb, set-back 11 m up the minor road's (mean of eight corners, FIT.md:
    // run-outs 10.4 to 19.9 m, set-backs 6.9 to 14.6 m). At a right angle the circle-equivalent radius is sqrt(14.5 * 11) = 12.63 m on both corners.
    for (const Styled& minor : {Styled("rural_apron_9m"), Styled("rural_minor_5m5"), Styled("rural_minor_5m5", wide_minor81())}) {
        INFO(minor.type);
        const double want = minor.type == "rural_apron_9m" ? std::sqrt(12.65 * 11.0) : std::sqrt(14.5 * 11.0);  // apron row: run-out 12.65 m from the photo mouth chords
        Built b(Styled("b_road_rural_main"), minor);
        CHECK(b.radius_of_corners_min() == doctest::Approx(want));
        CHECK(b.radius_of_corners_max() == doctest::Approx(want));
    }
    // the mouth along the main edge: 2 x 14.5 m of run-out plus the minor road's asphalt; the photos' mouths (tangent point to tangent point,
    // from the fitted corners) are 32.4 m (aerial 78) and 37.6 m (aerial 79) for the 9 m apron, 33 m on aerial 94: mean 34.3 m, the default 38 m is within 15 %
    auto chord = [](const Built& b) {
        double x0 = 1e9, x1 = -1e9;
        for (const CornerCurve& c : b.j->corners)
            for (const Vec3& p : {c.conic_p, c.conic_q}) x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
        return x1 - x0;
    };
    Built apron("b_road_rural_main", "rural_apron_9m");
    // photo anchored: inside the measured range (32.4 to 37.6 m, aerial 78, 79, 94; 94 is 33 m) and on the mean of 34.3 m within half a pixel row of rounding (0.5 m)
    CHECK(chord(apron) >= 32.4 - 0.5);
    CHECK(chord(apron) <= 37.6 + 0.5);
    CHECK(chord(apron) == doctest::Approx(34.3).margin(0.5));
}
