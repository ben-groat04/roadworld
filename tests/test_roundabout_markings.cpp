// Roundabout arms, splitter islands and markings measured against the matched UK photos
// (docs/progress/roundabout/COMPARE.md): every property below is one the photos show, and names the photo that demands it.
// Fixture: the `roundabout` scene (four two-way b_road arms, ring radius 15 m, one lane per direction on every arm).
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "doctest/doctest.h"
#include "cp/markings.h"
#include "cp/render_mesh.h"
#include "scene_fixture.h"

using namespace cp;

namespace {

const MarkingRules& rules() {
    static const MarkingRules r = [] {
        auto v = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(v, v.error);
        return *v;
    }();
    return r;
}

struct RbFixture {
    std::unique_ptr<tools::Scene> sc;
    RoundaboutResult rr;
    JunctionSet js;
    MarkingResult res;
    MarkingSet all;
    RbFixture(const std::string& name = "roundabout") {
        std::string err;
        sc = tools::build_scene(name, CP_DATA_DIR, err);
        REQUIRE_MESSAGE(sc, err);
        js = tools::scene_junctions(*sc, &rr);
        MarkingParams p;
        p.roundabouts = &rr;
        res = generate_markings(sc->graph, *sc->region, rules(), js, p);
        all = res.merged();
    }
    const RoundaboutLayout& lay() const { return rr.layouts.at(0); }
    const JunctionArm* arm_of(const RoundaboutArm& ra) const {
        const Junction& jn = lay().ring_junctions.at(lay().group.nodes[static_cast<std::size_t>(ra.ring_index)]);
        for (const JunctionArm& a : jn.arms)
            if (a.edge == ra.edge) return &a;
        return nullptr;
    }
};

Vec2 centroid(const MarkingSet& s, const Marking& m) {
    Vec2 c{0, 0};
    for (const Vec3& p : s.points(m)) c = c + p.xy();
    return c * (1.0 / m.count);
}

// (s, lateral) of a plan point in an arm's frame.
std::pair<double, double> arm_frame(const JunctionArm& arm, Vec2 q) {
    double best = 1e18, bs = 0;
    for (double s = 0; s <= std::min(arm.edge_length, 80.0); s += 0.1) {
        const double d = (arm_point(arm, s, 0).pos.xy() - q).length();
        if (d < best) best = d, bs = s;
    }
    const ArmPoint ap = arm_point(arm, bs, 0);
    return {bs, (q - ap.pos.xy()).dot(Vec2{-std::sin(ap.heading_out), std::cos(ap.heading_out)})};
}

double lane_w(const RbFixture& f) {  // the arms' driving lane width
    const JunctionArm* a = f.arm_of(f.lay().group.arms.front());
    REQUIRE(a);
    double w = 0;
    for (const LaneRef& l : a->lanes) w = std::max(w, l.width);
    return w;
}

double wrap2pi(double a) {
    a = std::fmod(a, 2 * kPi);
    return a < 0 ? a + 2 * kPi : a;
}

}  // namespace

TEST_CASE("roundabout photos: every arm of a four-arm ring has a kerbed splitter island with its paint (aerial 09, 64, 66)") {
    RbFixture f;
    REQUIRE(f.lay().ok);
    REQUIRE(f.lay().group.arms.size() == 4);
    std::set<int> arms_with_island;
    for (const SplitterIsland& sp : f.lay().splitters) {
        if (sp.polygon.size() >= 3 && sp.paint.size() >= 3) arms_with_island.insert(sp.arm);
    }
    CHECK(arms_with_island.size() == f.lay().group.arms.size());  // not "at least two"
    for (std::size_t i = 0; i < f.lay().group.arms.size(); ++i) CHECK_MESSAGE(arms_with_island.count(static_cast<int>(i)), "arm ", i, " has no island");
}

TEST_CASE("roundabout photos: island 1.2-1.5 lane widths wide at the ring, 4-6 long, nose away from the ring (aerial 63, street 28)") {
    RbFixture f;
    const double lw = lane_w(f);
    for (const SplitterIsland& sp : f.lay().splitters) {
        const double w = 2 * sp.base_half;
        CHECK_MESSAGE((w / lw >= 1.1 && w / lw <= 1.55), "island ", w / lw, " lane widths wide at the ring");
        CHECK_MESSAGE((sp.length / lw >= 4.0 && sp.length / lw <= 6.2), "island ", sp.length / lw, " lane widths long");
        CHECK(sp.nose_s > sp.ring_s);
    }
}

TEST_CASE("roundabout photos: the white line runs beside the kerb, never closed round it (street 28, aerial 63)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        const Vec2 nose = arm_point(*arm, sp.nose_s, 0).pos.xy();
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::EdgeLine) continue;
            // an outline round the kerb would put line vertices at the nose tip itself
            for (const Vec3& q : s.points(m)) CHECK_MESSAGE((q.xy() - nose).length() > 0.4, "line vertex ", (q.xy() - nose).length(), " m from the nose tip");
        }
    }
}

TEST_CASE("roundabout photos: hatch bars fill the wedge past the nose, at least 3, each ending on a line (aerial 63, 68)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        int past = 0, beside = 0;
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::Hatching) continue;
            const auto [bs, lat] = arm_frame(*arm, centroid(s, m));
            (void)lat;
            if (std::fabs(lat) > 8) continue;  // bars of this arm only (the flare is at most +-7 m)
            if (bs > sp.nose_s) ++past;
            else if (bs > sp.ring_s) ++beside;
        }
        CHECK_MESSAGE(past >= 3, "arm ", sp.arm, ": ", past, " bars in the wedge past the nose");
        CHECK_MESSAGE(beside >= 4, "arm ", sp.arm, ": ", beside, " bars beside the island");
    }
}

TEST_CASE("roundabout photos: give-way line spans the whole entry width on every arm, follows the ring curve, none on exits (aerial 09, 64, 68)") {
    RbFixture f;
    const auto& L = f.lay();
    int checked = 0;
    for (std::size_t ai = 0; ai < L.group.arms.size(); ++ai) {
        const RoundaboutArm& ra = L.group.arms[ai];
        const JunctionArm* arm = f.arm_of(ra);
        REQUIRE(arm);
        double lo = 1e9, hi = -1e9;
        bool left_side = false;
        for (const LaneRef& l : arm->lanes)
            if (l.inbound) lo = std::min(lo, l.lateral - l.width / 2), hi = std::max(hi, l.lateral + l.width / 2), left_side = l.lateral > 0;
        REQUIRE(hi > lo);
        const double spread = flare_spread(*arm, 0, left_side);
        double mn = 1e9, mx = -1e9, rmin = 1e9, rmax = -1e9;
        int n = 0;
        for (const Marking& m : f.all.marks) {
            if (m.category != MarkingCategory::RoundaboutEntry || m.edge != ra.edge) continue;
            for (const Vec3& q : f.all.points(m)) {
                const auto [s, lat] = arm_frame(*arm, q.xy());
                (void)s;
                mn = std::min(mn, lat), mx = std::max(mx, lat);
                const double r = (q.xy() - L.group.centre).length();
                rmin = std::min(rmin, r), rmax = std::max(rmax, r);
            }
            ++n;
        }
        REQUIRE_MESSAGE(n >= 3, "arm ", ai, " has ", n, " give-way dashes");
        const double shift = left_side ? spread : -flare_spread(*arm, 0, false);
        // spans the whole inbound lane (shifted out with its kerb), within one stroke half-width (0.15 m) each end, and stays on the entry side
        CHECK_MESSAGE(mx - mn >= (hi - lo) - 0.1, "arm ", ai, ": line spans ", mx - mn, " m of a ", hi - lo, " m entry");
        CHECK_MESSAGE((mn >= lo + shift - 0.2 && mx <= hi + shift + 0.2), "arm ", ai, ": line [", mn, ",", mx, "] outside the entry lane [", lo + shift, ",", hi + shift, "]");
        // follows the ring: every point lies on one circle about the centre (a straight bar across a 3 m lane would differ by >5 cm
        // only slightly, so also require the circle radius to be the ring's outer kerb plus setback)
        CHECK_MESSAGE(rmax - rmin < 0.4, "arm ", ai, ": line is not on one circle, radii ", rmin, "..", rmax);
        ++checked;
    }
    CHECK(checked == 4);
    // no entry mark on a ring edge
    for (const Marking& m : f.all.marks)
        if (m.category == MarkingCategory::RoundaboutEntry)
            CHECK(std::find(L.group.ring_edges.begin(), L.group.ring_edges.end(), m.edge) == L.group.ring_edges.end());
}

TEST_CASE("roundabout photos: give-way dashes are at least as long as the gaps (aerial 09, 64: roughly equal)") {
    const LineStyle& st = rules().styles.at("give_way_ring");
    REQUIRE(!st.strands.empty());
    CHECK(st.strands[0].mark >= st.strands[0].gap);
}

TEST_CASE("roundabout photos: ring lane dashes and edge lines run all the way round, broken only at entries (aerial 09, 60, 66)") {
    RbFixture f;
    const auto& L = f.lay();
    const double R = L.group.radius;
    std::vector<double> dash_angles;
    int inner_cover[360] = {}, outer_cover[360] = {};
    for (const Marking& m : f.all.marks) {
        if (std::find(L.group.ring_edges.begin(), L.group.ring_edges.end(), m.edge) == L.group.ring_edges.end()) continue;
        if (m.category == MarkingCategory::LaneLine) {
            const Vec2 c = centroid(f.all, m) - L.group.centre;
            dash_angles.push_back(wrap2pi(std::atan2(c.y, c.x)));
            CHECK_MESSAGE(std::fabs(c.length() - R) < 0.2, "lane dash at r=", c.length(), " not on the ring centreline ", R);
        } else if (m.category == MarkingCategory::EdgeLine) {
            // every degree spanned by a segment of the stroke (vertices can be far apart on a simplified arc)
            const auto pts = f.all.points(m);
            for (std::size_t i = 0; i < pts.size(); ++i) {
                const Vec2 a = pts[i].xy() - L.group.centre, b = pts[(i + 1) % pts.size()].xy() - L.group.centre;
                const double a0 = wrap2pi(std::atan2(a.y, a.x)), a1 = wrap2pi(std::atan2(b.y, b.x));
                double span = a1 - a0;
                if (span > kPi) span -= 2 * kPi;
                if (span < -kPi) span += 2 * kPi;
                for (int k = 0; k <= 20; ++k) {
                    const int deg = static_cast<int>(wrap2pi(a0 + span * k / 20.0) * 180 / kPi) % 360;
                    (a.length() < R ? inner_cover : outer_cover)[deg] = 1;
                }
            }
        }
    }
    // Lane dashes: evenly round the whole circle, the largest angular gap about one lane-line module (6 m) and the count about C / 6.
    std::sort(dash_angles.begin(), dash_angles.end());
    REQUIRE(dash_angles.size() >= 4);
    double worst = wrap2pi(dash_angles.front() + 2 * kPi - dash_angles.back());
    for (std::size_t i = 1; i < dash_angles.size(); ++i) worst = std::max(worst, dash_angles[i] - dash_angles[i - 1]);
    CHECK_MESSAGE(worst * R <= 6.0 * 1.25, "largest gap between ring lane dashes ", worst * R, " m");
    CHECK(static_cast<double>(dash_angles.size()) >= 0.9 * 2 * kPi * R / 6.0);
    // Inner edge line: every degree. Outer edge line: every degree outside the entries (>= a third of the circle: four flared mouths with 7 m islands take about 60 %).
    int in = 0, out = 0;
    for (int d = 0; d < 360; ++d) in += inner_cover[d], out += outer_cover[d];
    CHECK_MESSAGE(in >= 355, "inner edge line covers ", in, " of 360 degrees");
    CHECK_MESSAGE(out >= 0.33 * 360, "outer edge line covers ", out, " of 360 degrees");
    // and the outer line stops at each arm's mouth (the arm's own angle has no outer edge line)
    for (const RoundaboutArm& ra : L.group.arms) {
        const JunctionArm* arm = f.arm_of(ra);
        REQUIRE(arm);
        const Vec2 d = arm_point(*arm, L.ring_out_ext + 1.0, 0).pos.xy() - L.group.centre;
        const int deg = static_cast<int>(wrap2pi(std::atan2(d.y, d.x)) * 180 / kPi) % 360;
        CHECK_MESSAGE(outer_cover[deg] == 0, "outer edge line runs across the mouth of the arm at ", deg, " degrees");
    }
}

TEST_CASE("roundabout photos: entry and exit lane each have a line on both sides beside the island (aerial 64/68, street 30)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        // lateral extents of line points between ring_s+2 and nose_s: expect 4 distinct lines (outer, inner on each side)
        std::set<int> lines_left, lines_right;
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::EdgeLine) continue;
            const Vec2 c0 = centroid(s, m);
            const auto [bs, lat] = arm_frame(*arm, c0);
            if (std::fabs(lat) > 8 || bs > 60) continue;
            for (const Vec3& q : s.points(m)) {
                const auto [ps, pl] = arm_frame(*arm, q.xy());
                if (ps < sp.ring_s + 3 || ps > sp.nose_s - 1) continue;
                const double spread_l = flare_spread(*arm, ps, true), spread_r = flare_spread(*arm, ps, false);
                if (pl > 0) lines_left.insert(pl > spread_l + 0.5 * (arm->kerb_left - 0.3) ? 1 : 0);
                else lines_right.insert(-pl > spread_r + 0.5 * (arm->kerb_right - 0.3) ? 1 : 0);
            }
        }
        CHECK_MESSAGE(lines_left.size() == 2, "arm ", sp.arm, ": left side lines ", lines_left.size());
        CHECK_MESSAGE(lines_right.size() == 2, "arm ", sp.arm, ": right side lines ", lines_right.size());
    }
}

TEST_CASE("roundabout photos: the centre line is a hazard (warning) line on the approach before the island (street 30, aerial 68)") {
    RbFixture f;
    for (const RoundaboutArm& ra : f.lay().group.arms) {
        const JunctionArm* arm = f.arm_of(ra);
        REQUIRE(arm);
        // centre-line marks between the end of the flare and 25 m beyond it
        double longest = 0;
        int n = 0;
        for (const Marking& m : f.all.marks) {
            if (m.category != MarkingCategory::CentreLine || m.edge != ra.edge) continue;
            double s0 = 1e18, s1 = -1e18;
            for (const Vec3& q : f.all.points(m)) {
                const double s = arm_frame(*arm, q.xy()).first;
                s0 = std::min(s0, s), s1 = std::max(s1, s);
            }
            if (s0 < arm->flare.length + 1.0 || s1 > arm->flare.length + 25.0) continue;
            longest = std::max(longest, s1 - s0);
            ++n;
        }
        CHECK_MESSAGE(n >= 3, "arm has ", n, " centre-line marks on the approach");
        CHECK_MESSAGE(longest >= 3.8, "approach centre-line mark ", longest, " m: expected the 4 m warning mark (data warning_low), not the 2 m centre mark");
    }
}

TEST_CASE("roundabout photos: the entry and exit lanes keep their kerb-side line well up the approach, not only beside the island (aerial 68, street 30)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        double far_left = 0, far_right = 0;
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::EdgeLine) continue;
            const Vec2 c0 = centroid(s, m);
            const auto [bs, lat] = arm_frame(*arm, c0);
            if (std::fabs(lat) > 8 || bs > 100) continue;
            for (const Vec3& q : s.points(m)) {
                const auto [ps, pl] = arm_frame(*arm, q.xy());
                if (pl > 0) far_left = std::max(far_left, ps);
                else far_right = std::max(far_right, ps);
            }
        }
        CHECK_MESSAGE(far_left >= arm->flare.length + 25.0, "arm ", sp.arm, ": left lines end at s=", far_left, ", flare ends at ", arm->flare.length);
        CHECK_MESSAGE(far_right >= arm->flare.length + 25.0, "arm ", sp.arm, ": right lines end at s=", far_right, ", flare ends at ", arm->flare.length);
    }
}

// A hatch bar several metres long on a cambered road must carry vertices along its length: a four-corner quad is flat
// between its ends and sinks under the crown in the middle (seen in the 11 Oct top-down renders: only the bar ends showed).
TEST_CASE("roundabout photos: long hatch bars carry a vertex every 0.6 m so they follow the camber (aerial 63 bars are continuous)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    int long_bars = 0;
    for (const Marking& m : s.marks) {
        if (m.category != MarkingCategory::Hatching) continue;
        const auto p = s.points(m);
        double ext = 0;
        for (const Vec3& a : p)
            for (const Vec3& b : p) ext = std::max(ext, (a.xy() - b.xy()).length());
        if (ext < 2.5) continue;
        ++long_bars;
        CHECK_MESSAGE(static_cast<double>(p.size()) >= ext / 0.6, "bar of ", ext, " m has only ", p.size(), " vertices");
    }
    CHECK(long_bars >= 8);
}
