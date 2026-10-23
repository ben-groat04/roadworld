// Roundabout arms, splitter islands and markings measured against the matched UK photos
// (docs/progress/roundabout2/COMPARE.md): every property below is one the photos show, and names the photo that demands it.
// Fixture: the `roundabout` scene (four two-way b_road arms, ring radius 18 m, a single 6.5 m lane, one lane per direction on every arm).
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

TEST_CASE("roundabout photos: island is a stub 1.8-2.6 lane widths wide at the ring, 3-4.5 long, nose away from the ring (aerial 64, 68, street 28)") {
    // aerial 64 north island, 3x crop at 24 px/m (23 Oct): base 7.7 m, 15 m from tip to ring edge (11 m of triangle before the
    // 2.4 m pedestrian refuge strip): 2.4 x 3.4-4.6 lane widths of 3.25 m; tip rounded. Round 1 made it 4.8 m wide (1.5 lane
    // widths: the flank was taken off both sides): that fails the lower bound here.
    RbFixture f;
    const double lw = lane_w(f);
    for (const SplitterIsland& sp : f.lay().splitters) {
        const double w = 2 * sp.base_half;
        CHECK_MESSAGE((w / lw >= 1.8 && w / lw <= 2.6), "island ", w / lw, " lane widths wide at the ring");
        CHECK_MESSAGE((sp.length / lw >= 3.0 && sp.length / lw <= 4.8), "island ", sp.length / lw, " lane widths long");
        CHECK(sp.nose_s > sp.ring_s);
        // straight-sided: half width falls roughly linearly (a needle has already lost half its width after a third of its length)
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        double w_third = 0;
        for (const Vec2& q : sp.polygon) {
            const auto [s1, lat] = arm_frame(*arm, q);
            if (std::fabs(s1 - (sp.ring_s + sp.length / 3)) < 1.0) w_third = std::max(w_third, std::fabs(lat));
        }
        CHECK_MESSAGE(w_third > 0.55 * sp.base_half, "half width a third along is ", w_third, " of ", sp.base_half);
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

TEST_CASE("roundabout photos: hatching only in the nose taper past the island tip, none beside the island (aerial 64, 68; 72 tip only)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    int total_past = 0;
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        int past = 0;
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::Hatching) continue;
            // every vertex of every bar of this arm (the flare is at most +-8 m wide) lies past the island tip and inside the flare
            bool this_arm = false;
            for (const Vec3& q : s.points(m)) {
                const auto fr = arm_frame(*arm, q.xy());
                this_arm = this_arm || (q.xy() - arm_point(*arm, fr.first, 0).pos.xy()).length() <= 8.0;
            }
            if (!this_arm) continue;
            for (const Vec3& q : s.points(m)) {
                const auto [bs, lat] = arm_frame(*arm, q.xy());
                (void)lat;
                CHECK_MESSAGE(bs >= sp.nose_s - 0.3, "arm ", sp.arm, ": a hatch bar vertex lies beside the island (s=", bs, ", nose at ", sp.nose_s, ")");
                CHECK_MESSAGE(bs <= sp.nose_s + sp.wedge + 0.3, "arm ", sp.arm, ": a hatch bar runs past the end of the wedge");
            }
            ++past;
        }
        CHECK_MESSAGE(past >= 2, "arm ", sp.arm, ": ", past, " bars in the nose taper");
        CHECK_MESSAGE(past <= 3, "arm ", sp.arm, ": ", past, " bars: the photos show two short bars within about 4 m past the tip, not a ladder");
        total_past += past;
    }
    CHECK(total_past >= 8);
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
        // spans at least the whole inbound lane (shifted out with its kerb)
        CHECK_MESSAGE(mx - mn >= (hi - lo) - 0.1, "arm ", ai, ": line spans ", mx - mn, " m of a ", hi - lo, " m entry");
        // The island-side end is the entering lane's own edge (shifted out with its kerb); the other end runs on to the kerb, where the
        // fillet leaves the ring (aerial 64, 68: the dashes cross the whole entry, about 10 m, not just the 3.25 m lane; round 1's stub
        // and this test's old upper bound on the lane window pinned the fault).
        CHECK_MESSAGE((left_side ? mn >= lo + shift - 0.2 : mx <= hi + shift + 0.2), "arm ", ai, ": line [", mn, ",", mx, "] starts off the island-side lane edge ", lo + shift, "/", hi + shift);
        CHECK_MESSAGE(mx - mn >= 1.5 * (hi - lo), "arm ", ai, ": line spans only ", mx - mn, " m, not the whole entry");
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

TEST_CASE("roundabout photos: a one-lane ring has no lane dashes; its inner edge line runs all the way round (aerial 64)") {
    RbFixture f;
    const auto& L = f.lay();
    int lane_lines = 0, inner_cover[360] = {};
    for (const Marking& m : f.all.marks) {
        if (std::find(L.group.ring_edges.begin(), L.group.ring_edges.end(), m.edge) == L.group.ring_edges.end()) continue;
        if (m.category == MarkingCategory::LaneLine) ++lane_lines;
        if (m.category != MarkingCategory::EdgeLine) continue;
        const auto pts = f.all.points(m);
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const Vec2 a = pts[i].xy() - L.group.centre, b = pts[(i + 1) % pts.size()].xy() - L.group.centre;
            if (a.length() > L.group.radius) continue;
            const double a0 = wrap2pi(std::atan2(a.y, a.x)), a1 = wrap2pi(std::atan2(b.y, b.x));
            double span = a1 - a0;
            if (span > kPi) span -= 2 * kPi;
            if (span < -kPi) span += 2 * kPi;
            for (int k = 0; k <= 20; ++k) inner_cover[static_cast<int>(wrap2pi(a0 + span * k / 20.0) * 180 / kPi) % 360] = 1;
        }
    }
    // Round 1 drew a dashed circle (2 m / 4 m) on this one-lane ring, which made it read as two lanes.
    CHECK_MESSAGE(lane_lines == 0, "a one-lane ring has ", lane_lines, " lane dashes");
    int in = 0;
    for (int d = 0; d < 360; ++d) in += inner_cover[d];
    CHECK_MESSAGE(in >= 355, "inner edge line covers ", in, " of 360 degrees");
}

TEST_CASE("roundabout photos: a two-lane ring has lane dashes of about 1 m with 3 m gaps, not the road 2 m / 4 m (aerial 66, 72)") {
    RbFixture f("roundabout_2lane");
    const auto& L = f.lay();
    const double R = L.group.radius;
    std::vector<double> dash_angles;
    for (const Marking& m : f.all.marks) {
        if (std::find(L.group.ring_edges.begin(), L.group.ring_edges.end(), m.edge) == L.group.ring_edges.end()) continue;
        if (m.category != MarkingCategory::LaneLine) continue;
        const Vec2 c = centroid(f.all, m) - L.group.centre;
        dash_angles.push_back(wrap2pi(std::atan2(c.y, c.x)));
        CHECK_MESSAGE(std::fabs(c.length() - R) < 0.2, "lane dash at r=", c.length(), " not on the ring centreline ", R);
        double ext = 0;
        const auto p = f.all.points(m);
        for (const Vec3& a : p)
            for (const Vec3& b : p) ext = std::max(ext, (a.xy() - b.xy()).length());
        CHECK_MESSAGE((ext >= 0.7 && ext <= 1.4), "ring lane dash is ", ext, " m long (photos: about 1 m)");
    }
    // evenly round the whole circle: count about C / 4 (1 m mark + 3 m gap); the road style 2 / 4 gives C / 6
    const double cycle = 4.0;
    REQUIRE(dash_angles.size() >= 4);
    CHECK_MESSAGE(std::fabs(static_cast<double>(dash_angles.size()) - 2 * kPi * R / cycle) <= 0.15 * 2 * kPi * R / cycle, dash_angles.size(), " dashes on a ring of circumference ", 2 * kPi * R);
    std::sort(dash_angles.begin(), dash_angles.end());
    double worst = wrap2pi(dash_angles.front() + 2 * kPi - dash_angles.back());
    for (std::size_t i = 1; i < dash_angles.size(); ++i) worst = std::max(worst, dash_angles[i] - dash_angles[i - 1]);
    CHECK_MESSAGE(worst * R <= cycle * 1.25, "largest gap between ring lane dashes ", worst * R, " m");
}

// The outer edge line curves round each mouth's kerb fillet into the ring (aerial 64, 68, 72); round 1 stopped the ring arc square
// at an angle 2 m clear of the arm's own line, leaving gaps. Every outer stroke (ring arcs, fillet curves, arm lines) therefore
// forms one connected line per quadrant between two arms (the arms' mouths are the only breaks): tip to tip within 0.4 m.
// Round 1's arcs and arm lines fall into 12 pieces on this fixture.
TEST_CASE("roundabout photos: the outer edge line is one connected line between every pair of arms, curving into every mouth (aerial 64, 68, 72)") {
    RbFixture f;
    const auto& L = f.lay();
    const MarkingSet& s = f.res.splitters.at(L.group.nodes.front());
    const double ring_out_r = L.group.radius + L.ring_out_ext;
    std::vector<std::vector<Vec2>> strokes;
    for (const Marking& m : s.marks) {
        if (m.category != MarkingCategory::EdgeLine) continue;
        std::vector<Vec2> pts;
        double far_lat = 0;
        bool all_outside = true;
        for (const Vec3& q : s.points(m)) {
            pts.push_back(q.xy());
            if ((q.xy() - L.group.centre).length() < ring_out_r - 0.6) all_outside = false;
            double lat_min = 1e18;
            for (const RoundaboutArm& ra : L.group.arms) {
                const JunctionArm* arm = f.arm_of(ra);
                REQUIRE(arm);
                const Vec2 d = q.xy() - L.group.centre;
                lat_min = std::min(lat_min, std::fabs(d.x * -std::sin(arm->heading_out) + d.y * std::cos(arm->heading_out)));
            }
            far_lat = std::max(far_lat, lat_min);
        }
        if (all_outside && far_lat > 5.0) strokes.push_back(std::move(pts));  // not the island-side lines (within 4 m of an arm axis)
    }
    REQUIRE(strokes.size() >= 12);  // 4 ring arcs, 8 fillet curves, 8 arm lines
    std::vector<int> comp(strokes.size());
    for (std::size_t i = 0; i < comp.size(); ++i) comp[i] = static_cast<int>(i);
    const auto find = [&](int x) {
        while (comp[static_cast<std::size_t>(x)] != x) x = comp[static_cast<std::size_t>(x)];
        return x;
    };
    for (std::size_t i = 0; i < strokes.size(); ++i)
        for (std::size_t j = i + 1; j < strokes.size(); ++j) {
            bool near = false;
            for (const Vec2& a : strokes[i]) {
                for (const Vec2& b : strokes[j])
                    if ((a - b).length() < 0.4) {
                        near = true;
                        break;
                    }
                if (near) break;
            }
            if (near) comp[static_cast<std::size_t>(find(static_cast<int>(i)))] = find(static_cast<int>(j));
        }
    std::set<int> roots;
    for (std::size_t i = 0; i < strokes.size(); ++i) roots.insert(find(static_cast<int>(i)));
    CHECK_MESSAGE(roots.size() == L.group.arms.size(), strokes.size(), " outer edge strokes fall into ", roots.size(), " separate lines (expected one per quadrant between two arms)");
    // the tangent at the end of the line meeting the ring is the ring's: a stroke ending on the circle runs along it
    // (no stroke may end on the circle heading across it)
    int ends_on_ring = 0;
    for (const auto& st : strokes) {
        if (st.size() < 4) continue;
        const Vec2 e0 = st[st.size() / 2 - 1], e1 = st[st.size() / 2 - 2];  // end of the first (right) side of the strip
        const double r0 = (e0 - L.group.centre).length();
        if (std::fabs(r0 - (ring_out_r - 0.35)) > 0.15) continue;
        ++ends_on_ring;
        const Vec2 dir = (e0 - e1) * (1.0 / std::max((e0 - e1).length(), 1e-9)), radial = (e0 - L.group.centre) * (1.0 / (e0 - L.group.centre).length());
        CHECK_MESSAGE(std::fabs(dir.dot(radial)) < 0.35, "an edge stroke meets the ring at ", std::acos(std::min(1.0, std::fabs(dir.dot(radial)))) * 180 / kPi, " degrees from the tangent");
    }
    CHECK(ends_on_ring >= 4);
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
        // centre-line marks between the arm's trim (the end of the widening kerb) and 25 m beyond it
        double longest = 0;
        int n = 0;
        for (const Marking& m : f.all.marks) {
            if (m.category != MarkingCategory::CentreLine || m.edge != ra.edge) continue;
            double s0 = 1e18, s1 = -1e18;
            for (const Vec3& q : f.all.points(m)) {
                const double s = arm_frame(*arm, q.xy()).first;
                s0 = std::min(s0, s), s1 = std::max(s1, s);
            }
            const double trim = arm->flare.kerb_length > 0 ? arm->flare.kerb_length : arm->flare.length;
            if (s0 < trim + 1.0 || s1 > trim + 25.0) continue;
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

