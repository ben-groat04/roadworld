// tjunction8: probes and tests of the priority T (docs/progress/tjunction8). Every expected value names its source.
#include "tjunction_photo.h"
using namespace tj8;

TEST_CASE("tjunction8 probe: minor centre line") {
    const char* only = std::getenv("CP_PROBE_CASE");
    struct C { const char* n; const char* minor; };
    for (const C& c : {C{"77", "rural_minor_5m5"}, C{"81", "rural_minor_5m5"}, C{"78", "rural_access_9m"}}) {
        if (only && *only && std::string(only) != c.n) continue;
        Photo p(c.n, c.minor);
        std::cout << "PROBE " << c.n << " trim " << p.j->trims[static_cast<std::size_t>(p.minor_arm)] << " centre line marks:";
        for (const auto& r : p.runs(MarkingCategory::CentreLine)) std::cout << " [" << r.lo << "," << r.hi << "]";
        std::cout << "\n  give-way line:";
        for (const auto& r : p.runs(MarkingCategory::GiveWayLine)) std::cout << " [" << r.lo << "," << r.hi << "]";
        std::cout << "\n  triangle:";
        for (const auto& r : p.runs(MarkingCategory::GiveWayTriangle)) std::cout << " [" << r.lo << "," << r.hi << "]";
        std::cout << std::endl;
    }
}

// RULE (region.json junction.corner_leave_offset_m 0.9, measured on aerials 77, 80, 81: the dotted give way row starts where the corner kerb has
// moved 0.9 m off the main road's edge line) and GEOMETRY (the kerb polyline of each corner). Independent of the generator's own walk: the leave
// point is found here from the drawn kerb polyline. Row ends within 0.6 m of it on BOTH sides, at 90, 60 and 45 degrees, both driving sides.
namespace {
// x where the kerb polyline (run from the main road's kerb line towards the minor road) first lies 'off' m from the line y = y_edge.
double leave_x(const std::vector<Vec3>& kerb, bool from_front, double y_edge, double off) {
    const std::size_t n = kerb.size();
    double px = 0, pd = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const Vec3& q = kerb[from_front ? i : n - 1 - i];
        const double d = std::fabs(q.y - y_edge);
        if (d >= off) {
            const double u = d > pd + 1e-9 ? (off - pd) / (d - pd) : 1.0;
            return px + (q.x - px) * u;
        }
        px = q.x, pd = d;
    }
    return px;
}
}  // namespace

TEST_CASE("tjunction8: the give way row runs from kerb leave point to kerb leave point at 90, 60 and 45 degrees, both driving sides") {
    for (DrivingSide side : {DrivingSide::Left, DrivingSide::Right})
        for (double deg : {90.0, 60.0, 45.0}) {
            INFO("minor at " << deg << " degrees, driving " << (side == DrivingSide::Left ? "left" : "right"));
            Tee t("b_road_rural_main", "rural_minor_5m5", deg, side);
            double lo, hi;
            REQUIRE(t.row(lo, hi));
            double y_edge = 0;
            for (const JunctionArm& a : t.j->arms)
                if (std::fabs(std::sin(a.heading_out)) < 1e-6) y_edge = a.paved_left();  // both main arms have the same width; the minor is on their +y side
            REQUIRE(y_edge > 3.0);
            std::vector<double> leaves;
            for (const CornerCurve& c : t.j->corners) {
                if (c.kerb.empty()) continue;
                if (c.arm_right == t.minor_arm) leaves.push_back(leave_x(c.kerb, false, y_edge, 0.9));      // kerb runs from the minor arm to the main arm
                else if (c.arm_left == t.minor_arm) leaves.push_back(leave_x(c.kerb, true, y_edge, 0.9));  // kerb runs from the main arm to the minor arm
            }
            REQUIRE(leaves.size() == 2);
            const double want_lo = std::min(leaves[0], leaves[1]), want_hi = std::max(leaves[0], leaves[1]);
            CHECK(std::fabs(lo - want_lo) <= 0.6);
            CHECK(std::fabs(hi - want_hi) <= 0.6);
            // never longer than the mouth between the tangent points (GEOMETRY), never shorter than the minor road's own width
            double xa, xb;
            t.tangents(xa, xb);
            CHECK(lo >= xa - 0.1);
            CHECK(hi <= xb + 0.1);
            CHECK(hi - lo > 5.5 / std::sin(deg * kPi / 180));
        }
}
