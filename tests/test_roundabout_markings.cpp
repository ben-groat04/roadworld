// Roundabout arms, splitter islands and markings measured against the matched UK photos
// (docs/progress/roundabout2/COMPARE.md): every property below is one the photos show, and names the photo that demands it.
// Fixture: the `roundabout` scene (four two-way b_road arms, ring radius 18 m, a single 6.5 m lane, one lane per direction on every arm).
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "doctest/doctest.h"
#include "cp/geom.h"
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
        // The entry is two lanes wide at the ring: 7.2 m at the island base on aerial 64 north (24 px/m crop; 6.4 m 12 m back), 8-9 m
        // on aerial 68 by the audit's reading. The round-2 bound (1.5 lane widths = 4.9 m) was met by a one-lane entry of 3.2 m.
        CHECK_MESSAGE(mx - mn >= 6.0, "arm ", ai, ": line spans only ", mx - mn, " m, the photos show 6.4-9 m across the whole entry");
        CHECK_MESSAGE(mx - mn <= 12.0, "arm ", ai, ": line spans ", mx - mn, " m, wider than the photographed lines (aerial 64 north: dashes run about 10.7 m from the island base to the kerb)");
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

TEST_CASE("roundabout photos: a one-lane ring has no lane dashes and no painted line round the central island's kerb (aerial 64, 66)") {
    RbFixture f;
    const auto& L = f.lay();
    int lane_lines = 0, inner_lines = 0;
    for (const Marking& m : f.all.marks) {
        // by position (the ring's marks carry no edge id): anything within the ring's footprint
        if (m.category == MarkingCategory::LaneLine && (centroid(f.all, m) - L.group.centre).length() < L.group.radius + 3.0) ++lane_lines;
        if (m.category != MarkingCategory::EdgeLine) continue;
        // an edge line inside the ring's centreline circle would be beside the island kerb
        for (const Vec3& q : f.all.points(m))
            if ((q.xy() - L.group.centre).length() < L.group.radius - 0.5) {
                ++inner_lines;
                break;
            }
    }
    // Round 1 drew a dashed circle (2 m / 4 m) on this one-lane ring, which made it read as two lanes.
    CHECK_MESSAGE(lane_lines == 0, "a one-lane ring has ", lane_lines, " lane dashes");
    // Aerial 64's central island has only its pale kerb against the carriageway; round 2 drew a white circle there (audit item 13).
    CHECK_MESSAGE(inner_lines == 0, inner_lines, " edge lines run beside the central island kerb");
}

TEST_CASE("roundabout photos: a two-lane ring has lane dashes of about 1 m with 3 m gaps, not the road 2 m / 4 m (aerial 66, 72)") {
    RbFixture f("roundabout_2lane");
    const auto& L = f.lay();
    const double R = L.group.radius;
    const double Rm = R + 0.5 * (L.ring_out_ext - L.ring_in_ext);  // the middle of the carriageway, kerb face to kerb face
    std::vector<double> dash_angles;
    for (const Marking& m : f.all.marks) {
        if (std::find(L.group.ring_edges.begin(), L.group.ring_edges.end(), m.edge) == L.group.ring_edges.end()) continue;
        if (m.category != MarkingCategory::LaneLine) continue;
        const Vec2 c = centroid(f.all, m) - L.group.centre;
        dash_angles.push_back(wrap2pi(std::atan2(c.y, c.x)));
        CHECK_MESSAGE(std::fabs(c.length() - Rm) < 0.2, "lane dash at r=", c.length(), " not in the middle of the carriageway ", Rm);
        double ext = 0;
        const auto p = f.all.points(m);
        for (const Vec3& a : p)
            for (const Vec3& b : p) ext = std::max(ext, (a.xy() - b.xy()).length());
        CHECK_MESSAGE((ext >= 0.7 && ext <= 1.4), "ring lane dash is ", ext, " m long (photos: about 1 m)");
    }
    // evenly round the whole circle: count about C / 4 (1 m mark + 3 m gap); the road style 2 / 4 gives C / 6
    const double cycle = 4.0;
    REQUIRE(dash_angles.size() >= 4);
    CHECK_MESSAGE(std::fabs(static_cast<double>(dash_angles.size()) - 2 * kPi * Rm / cycle) <= 0.15 * 2 * kPi * Rm / cycle, dash_angles.size(), " dashes on a lane line of circumference ", 2 * kPi * Rm);
    std::sort(dash_angles.begin(), dash_angles.end());
    double worst = wrap2pi(dash_angles.front() + 2 * kPi - dash_angles.back());
    for (std::size_t i = 1; i < dash_angles.size(); ++i) worst = std::max(worst, dash_angles[i] - dash_angles[i - 1]);
    CHECK_MESSAGE(worst * Rm <= cycle * 1.25, "largest gap between ring lane dashes ", worst * R, " m");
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

// ============================================================ round 3: entry and exit widths, smooth outer kerb, kerb radii
// Fixture note: the default `roundabout` scene (ring radius 18 m, outer kerb 20.25 m) is a little smaller than aerial 64 (outer
// diameter about 44 m); the width and radius figures below hold on it because the corner solver may place the fillet tangent point
// behind the node plane (arm_point for a widening roundabout arm).

namespace {

// Island half width on one side at arm station s (lateral extent of the island polygon there).
double island_half(const JunctionArm& arm, const SplitterIsland& sp, double s, bool left) {
    double best = -1e9;
    std::vector<std::pair<double, double>> pf;
    for (const Vec2& q : sp.polygon) pf.push_back(arm_frame(arm, q));
    for (std::size_t k = 0; k < pf.size(); ++k) {
        const auto &a = pf[k], &b = pf[(k + 1) % pf.size()];
        if ((a.first - s) * (b.first - s) > 0 || std::fabs(b.first - a.first) < 1e-9) continue;
        const double t = (s - a.first) / (b.first - a.first), lat = a.second + (b.second - a.second) * t;
        best = std::max(best, left ? lat : -lat);
    }
    return best;
}

// Width of the lane band between the island's kerb and the outer kerb on one side at station s.
double beside_island_width(const JunctionArm& arm, const SplitterIsland& sp, double s, bool left) {
    const double kerb = (left ? arm.kerb_left : arm.kerb_right) + flare_kerb_spread(arm, s, left);
    return kerb - island_half(arm, sp, s, left);
}

bool entry_on_left(const JunctionArm& arm) {
    for (const LaneRef& l : arm.lanes)
        if (l.inbound) return l.lateral > 0;
    return false;
}

}  // namespace

TEST_CASE("roundabout photos: entry and exit beside the island are about two lanes wide and narrow smoothly along it (aerial 64, all four arms: about 7.8 m near the ring to 6.2 m at the nose)") {
    RbFixture f;
    REQUIRE(f.lay().splitters.size() == 4);
    CHECK(f.lay().mouth_scale == doctest::Approx(1.0));  // the full widths fit on the default ring
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        const bool el = entry_on_left(*arm);
        const double s_a = sp.ring_s + 0.5, s_b = sp.ring_s + 0.5 * sp.length, s_c = sp.nose_s - 1.0;
        for (const bool entry : {true, false}) {
            const bool left = entry ? el : !el;
            double lo = 1e9, hi = -1e9;
            for (double s : {s_a, s_b, s_c}) {
                const double w = beside_island_width(*arm, sp, s, left);
                lo = std::min(lo, w), hi = std::max(hi, w);
            }
            const double w0 = beside_island_width(*arm, sp, s_a, left);
            // Widths at the island base, measured on all four arms of aerial 64 at a tenth of the island's length (roundabout4 trace):
            // entry 6.7-8.9 m (mean 7.9), exit 7.1-8.1 (mean 7.6); at nine tenths 4.6-7.1 (mean 6.3) and 5.0-7.0 (mean 6.2).
            if (entry) CHECK_MESSAGE((w0 >= 6.4 && w0 <= 8.4), "arm ", sp.arm, ": entry ", w0, " m wide at the island base");
            else CHECK_MESSAGE((w0 >= 6.4 && w0 <= 8.6), "arm ", sp.arm, ": exit ", w0, " m wide at the island base");
            // Owner, 22 Oct: "real roundabouts have similar lane width around the island", the kerb smooth, not a wiggle of sudden lane
            // widening: the photo's lane narrows by 1.5 m over the island (mean of four arms; single arms up to 4 m); here it only ever
            // narrows from the ring to the nose (no widening again) and by no more than 2 m.
            CHECK_MESSAGE(hi - lo <= 0.8, "arm ", sp.arm, std::string(entry ? " entry" : " exit"), " lane band varies ", hi - lo, " m beside the island");
            double prev = 1e9;
            for (double s : {s_a, s_b, s_c}) {
                const double w = beside_island_width(*arm, sp, s, left);
                CHECK_MESSAGE(w <= prev + 0.15, "arm ", sp.arm, std::string(entry ? " entry" : " exit"), " lane widens again at s=", s, ": ", w, " m after ", prev, " m");
                prev = w;
            }
        }
    }
}

TEST_CASE("roundabout photos: the outer kerb is one smooth curve from the approach into the ring, no bell and no curvature reversal (owner 22 Oct; aerial 64, 68)") {
    RbFixture f;
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        REQUIRE(arm->flare.kerb_independent());
        for (const bool left : {true, false}) {
            // Offset profile of the kerb: convex (the widening only ever slows as it runs out along the approach), never negative
            // and never growing outward.
            double prev2 = 0, prev1 = 0;
            int n = 0;
            for (double s = sp.ring_s; s <= arm->flare.kerb_length + 2.0; s += 0.5, ++n) {
                const double k = flare_kerb_spread(*arm, s, left);
                CHECK(k >= -1e-9);
                if (n >= 2) CHECK_MESSAGE(k - 2 * prev1 + prev2 >= -1e-6, "kerb offset curvature reverses at s=", s);
                if (n >= 1) CHECK_MESSAGE(k <= prev1 + 1e-9, "the kerb widens again further out at s=", s);
                prev2 = prev1, prev1 = k;
            }
            CHECK(flare_kerb_spread(*arm, arm->flare.kerb_length + 1.0, left) == doctest::Approx(0.0));
        }
        // The drawn kerb: vertices of the carriageway outline beyond the baseline kerb on each side turn one way only.
        const Junction& jn = f.lay().ring_junctions.at(f.lay().group.nodes[static_cast<std::size_t>(f.lay().group.arms[static_cast<std::size_t>(sp.arm)].ring_index)]);
        REQUIRE(!jn.carriageway.empty());
        const std::vector<Vec2>& poly = jn.carriageway.front();
        for (const bool left : {true, false}) {
            const double base = left ? arm->kerb_left : arm->kerb_right;
            std::vector<Vec2> run;
            for (const Vec2& q : poly) {
                const auto [s, lat] = arm_frame(*arm, q);
                const double side_lat = left ? lat : -lat;
                if (side_lat > base + 0.3 && s > sp.ring_s + 3.0 && s < arm->flare.kerb_length - 0.5) run.push_back(q);
            }
            REQUIRE(run.size() >= 6);
            int pos = 0, neg = 0;
            for (std::size_t k = 1; k + 1 < run.size(); ++k) {
                const Vec2 d0 = run[k] - run[k - 1], d1 = run[k + 1] - run[k];
                const double c = d0.cross(d1) / std::max(d0.length() * d1.length(), 1e-9);
                if (c > 0.01) ++pos;
                if (c < -0.01) ++neg;  // 0.01 rad: below that is outline noise (Clipper rounding at the station vertices)
            }
            CHECK_MESSAGE((pos == 0 || neg == 0), "arm ", sp.arm, (left ? " left" : " right"), " kerb turns both ways: ", pos, " left turns, ", neg, " right turns");
        }
    }
}

TEST_CASE("roundabout photos: corner fillets between an approach and the ring have the photo radii (aerial 64 north: entry kerb about 15-18 m, exit about 25 m)") {
    RbFixture f("roundabout_r20");  // outer kerb diameter 44.5 m like aerial 64; the default R 18 ring is too small to hold them
    std::vector<double> radii;
    const auto& g = f.lay().group;
    for (NodeId nd : g.nodes) {
        const auto it = f.lay().ring_junctions.find(nd);
        if (it == f.lay().ring_junctions.end()) continue;
        for (const CornerCurve& cc : it->second.corners) {
            const bool rr = std::find(g.ring_edges.begin(), g.ring_edges.end(), cc.edge_r) != g.ring_edges.end();
            const bool rl = std::find(g.ring_edges.begin(), g.ring_edges.end(), cc.edge_l) != g.ring_edges.end();
            if (rr == rl) continue;
            radii.push_back(cc.radius);
            CHECK_MESSAGE(cc.radius >= 0.9 * cc.requested_radius, "fillet ", cc.radius, " m was squeezed from ", cc.requested_radius, " m");
        }
    }
    REQUIRE(radii.size() == 8);  // an entry and an exit corner on each of the four arms
    std::sort(radii.begin(), radii.end());
    for (std::size_t k = 0; k < 4; ++k) CHECK_MESSAGE((radii[k] >= 14.0 && radii[k] <= 19.0), "entry fillet ", radii[k], " m");
    for (std::size_t k = 4; k < 8; ++k) CHECK_MESSAGE((radii[k] >= 22.0 && radii[k] <= 28.0), "exit fillet ", radii[k], " m");
}

TEST_CASE("roundabout: the central island kerb is a clean circle with no slivers or teeth, on the three-arm ring too (round-2 audit item 4, X2)") {
    for (const char* scene : {"roundabout3", "roundabout", "roundabout5", "roundabout_small"}) {
        RbFixture f(scene);
        const RoundaboutLayout& L = f.lay();
        REQUIRE(L.ok);
        const WorldMeshSet ms = build_roundabout_mesh(f.sc->graph, *f.sc->region, L);
        REQUIRE(ms.count("kerb"));
        double ar = 0;
        for (const auto& r : L.island) ar += std::fabs(signed_area(r));
        const double r_isl = std::sqrt(ar / kPi);
        const WorldMesh& k = ms.at("kerb");
        int near = 0;
        double worst = 0;
        for (const Vec3& p : k.positions) {
            const double d = (p.xy() - L.group.centre).length();
            if (std::fabs(d - r_isl) > 0.4) continue;
            ++near;
            worst = std::max(worst, std::fabs(d - r_isl));
        }
        CHECK_MESSAGE(near > 20, scene, ": ", near, " kerb vertices at the island");
        // the outline is a chord polygon of the circle (render chord tolerance 2 cm); teeth would be centimetres off it, the pale top strip 15 cm inside
        CHECK_MESSAGE(worst < 0.2, scene, ": kerb vertex ", worst, " m off the island circle");
        int slivers = 0;
        for (std::size_t i = 0; i + 2 < k.indices.size(); i += 3) {
            const Vec3 a = k.positions[k.indices[i]], b = k.positions[k.indices[i + 1]], c = k.positions[k.indices[i + 2]];
            const Vec3 n{(b.y - a.y) * (c.z - a.z) - (b.z - a.z) * (c.y - a.y), (b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z),
                         (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)};
            const double area = 0.5 * std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
            const double e = std::max({(b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z),
                                       (c.x - b.x) * (c.x - b.x) + (c.y - b.y) * (c.y - b.y) + (c.z - b.z) * (c.z - b.z),
                                       (a.x - c.x) * (a.x - c.x) + (a.y - c.y) * (a.y - c.y) + (a.z - c.z) * (a.z - c.z)});
            if (area < 1e-6 * std::max(e, 1e-9)) ++slivers;
        }
        CHECK_MESSAGE(slivers == 0, scene, ": ", slivers, " sliver triangles in the kerb mesh");
    }
}

TEST_CASE("roundabout photos: an entering lane is deflected round the splitter island, not a straight radial run (street 90-92, aerial 64; round-2 audit item 3)") {
    RbFixture f;
    for (const RoundaboutArm& ra : f.lay().group.arms) {
        const Junction& jn = f.lay().ring_junctions.at(f.lay().group.nodes[static_cast<std::size_t>(ra.ring_index)]);
        const JunctionArm* arm = f.arm_of(ra);
        REQUIRE(arm);
        const int ai = static_cast<int>(arm - &jn.arms[0]);
        const bool el = entry_on_left(*arm);
        double lane_lat = 0;
        for (const LaneRef& l : arm->lanes)
            if (l.inbound) lane_lat = l.lateral;
        double dev = 0;
        int paths = 0;
        for (const LaneConnector& c : jn.connectors) {
            if (c.arm_from != ai) continue;
            ++paths;
            for (const Vec3& q : c.path) {
                const auto [s, lat] = arm_frame(*arm, q.xy());
                if (s < 3.0) continue;  // the part still on the approach
                dev = std::max(dev, el ? lat - lane_lat : lane_lat - lat);
            }
        }
        REQUIRE(paths >= 1);
        // The lane swings out by the island's half width (3.75 m) over twice the island's length and back into the ring: 7 m between the
        // lane and the exit lane's kerb on aerial 64 north means the entering path sits 3-4 m off the approach lane beside the island.
        CHECK_MESSAGE(dev >= 2.5, "arm ", ra.edge.value, ": the entry lane path deviates only ", dev, " m from the approach lane");
    }
}

TEST_CASE("roundabout photos: the two-lane entry has a dashed lane line down its middle, 4 m marks with 2 m gaps at 40 mph (aerial 64 north: dashes of about 4 m, gaps of 2 m, about 15 m long)") {
    RbFixture f;
    const MarkingSet& s = f.res.splitters.at(f.lay().group.nodes.front());
    for (const SplitterIsland& sp : f.lay().splitters) {
        const JunctionArm* arm = f.arm_of(f.lay().group.arms[static_cast<std::size_t>(sp.arm)]);
        REQUIRE(arm);
        const bool el = entry_on_left(*arm);
        std::vector<std::pair<double, double>> spans;  // (s0, s1) of each dash on the entry side, between the island kerb and the outer kerb
        for (const Marking& m : s.marks) {
            if (m.category != MarkingCategory::LaneLine) continue;
            double s0 = 1e9, s1 = -1e9, lat_sum = 0;
            for (const Vec3& q : s.points(m)) {
                const auto [ps, pl] = arm_frame(*arm, q.xy());
                s0 = std::min(s0, ps), s1 = std::max(s1, ps), lat_sum += pl;
            }
            const double lat = lat_sum / m.count;
            if ((el ? lat : -lat) < 3.0 || std::fabs(lat) > 12.0 || s1 > 40.0) continue;
            spans.push_back({s0, s1});
        }
        std::sort(spans.begin(), spans.end());
        REQUIRE_MESSAGE(spans.size() >= 3, "arm ", sp.arm, ": ", spans.size(), " entry lane dashes");
        for (const auto& [a, b] : spans) CHECK_MESSAGE((b - a >= 3.3 && b - a <= 4.8), "dash ", b - a, " m long (aerial 64 north: about 4 m)");
        for (std::size_t k = 1; k < spans.size(); ++k) CHECK_MESSAGE((spans[k].first - spans[k - 1].second >= 1.3 && spans[k].first - spans[k - 1].second <= 3.2), "gap ", spans[k].first - spans[k - 1].second, " m (about 2 m)");
        CHECK_MESSAGE((spans.back().second - spans.front().first >= 10.0 && spans.back().second - spans.front().first <= 24.0), "the entry lane line is ", spans.back().second - spans.front().first, " m long");
    }
}

TEST_CASE("roundabout: a two-lane ring has no footway or apron round the central island, only its kerb (aerial 65, 66; round-2 audit item 5, X3)") {
    RbFixture f("roundabout_2lane");
    const RoundaboutLayout& L = f.lay();
    CHECK(L.apron.empty());
    // kerb face to kerb face across the ring: aerial 66 8.4 m (two 4.2 m lanes); a 2 m footway or apron on the island side made it 10 m
    CHECK_MESSAGE(L.ring_in_ext + L.ring_out_ext <= 8.6, "carriageway ", L.ring_in_ext + L.ring_out_ext, " m kerb to kerb");
    double island_r = 0;
    for (const auto& r : L.island) island_r += std::sqrt(std::fabs(signed_area(r)) / kPi);
    CHECK_MESSAGE(std::fabs(island_r - (L.group.radius - L.ring_in_ext)) < 0.3, "central island radius ", island_r, " m on a ring of ", L.group.radius, " m");
}

TEST_CASE("roundabout: the default ring type follows the radius, and the Brynich reference layout uses the two-lane ring (round-2 audit item 9)") {
    auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(p, p.error);
    const RegionPack& region = *p.value;
    CHECK(default_ring_road_type(region, 16.0) == "roundabout_ring");
    CHECK(default_ring_road_type(region, 22.0) == "roundabout_ring");  // aerial 64: one lane at R 22
    CHECK(default_ring_road_type(region, 30.0) == "roundabout_ring_2lane");
    CHECK(default_ring_road_type(region, 44.0) == "roundabout_ring_2lane");  // Brynich A40, R 44
    CHECK(default_ring_road_type(region) == "roundabout_ring");               // no radius known: the first ring type by id... of the pack
    std::ifstream in(std::string(CP_DATA_DIR) + "/layouts/ref/brynich_roundabout.json");
    REQUIRE(in);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(text.find("\"radius\": 44, \"type\": \"roundabout_ring_2lane\"") != std::string::npos);
}

TEST_CASE("roundabout photos: every splitter island has a tactile refuge crossing, two slabs across it (aerial 64 N, E, S, W; 73)") {
    for (const char* scene : {"roundabout_r20", "roundabout_r14"}) {
        RbFixture f(scene);
        for (const SplitterIsland& sp : f.lay().splitters) {
            CHECK_MESSAGE(sp.tactile.size() == 2, scene, " arm ", sp.arm, ": ", sp.tactile.size(), " slabs");
            for (const auto& slab : sp.tactile) {
                CHECK(slab.size() >= 3);
                // each slab lies inside the island polygon (a strip across the island, inset from its kerb)
                for (const Vec2& p : slab) {
                    bool in = false;
                    for (std::size_t i = 0, j = sp.polygon.size() - 1; i < sp.polygon.size(); j = i++)
                        if ((sp.polygon[i].y > p.y) != (sp.polygon[j].y > p.y) &&
                            p.x < (sp.polygon[j].x - sp.polygon[i].x) * (p.y - sp.polygon[i].y) / (sp.polygon[j].y - sp.polygon[i].y) + sp.polygon[i].x)
                            in = !in;
                    CHECK_MESSAGE(in, scene, " tactile slab corner outside the island");
                }
            }
        }
    }
}

TEST_CASE("roundabout photos: the small-ring class has slanted wedge bars and arrows on a two-lane entry; the large class has square bars and no arrows (aerial 70-72 vs 64)") {
    RbFixture small("roundabout_r14");
    RbFixture big("roundabout_r20");
    for (const SplitterIsland& sp : small.lay().splitters) {
        CHECK(sp.entry_arrows);
        CHECK(sp.bar_angle_deg < 60.0);
        CHECK(sp.wedge >= 6.0);
    }
    for (const SplitterIsland& sp : big.lay().splitters) {
        CHECK(!sp.entry_arrows);
        CHECK(sp.bar_angle_deg == doctest::Approx(90.0));
    }
    int arrows_small = 0, arrows_big = 0;
    for (const Marking& m : small.all.marks) arrows_small += m.category == MarkingCategory::Arrow;
    for (const Marking& m : big.all.marks) arrows_big += m.category == MarkingCategory::Arrow;
    CHECK_MESSAGE(arrows_small >= 8, arrows_small, " arrow polygons on the small ring (2 lanes x 2 distances x 4 arms, some glyphs have two parts)");
    CHECK(arrows_big == 0);
}
