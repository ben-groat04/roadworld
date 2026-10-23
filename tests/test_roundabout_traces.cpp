// Photo traces of real roundabouts against the generated kerb outline (round roundabout4; the main session's ruling after the
// round-3 audit: settle the arm shape by measurement, not by eye).
// Traces: data/regions/uk/roundabout_traces/*.json, hand-traced on gridded crops of the Oxfordshire 12.5 cm aerials.
#include <algorithm>
#include <cstdio>
#include <string>

#include "doctest/doctest.h"
#include "roundabout_trace_util.h"

using namespace cp;
using cptest::Vec2;

TEST_CASE("trace report: Bloxham A361 (aerial 64)") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    for (const auto& [name, pl] : ts.trace.kerbs) {
        double worst = 0, sum = 0;
        int n = 0;
        Vec2 wp{};
        for (Vec2 p : cptest::stations(pl)) {
            if (p.length() > 62) continue;
            const double d = ts.dist_to_outline(p);
            if (d > worst) worst = d, wp = p;
            sum += d;
            ++n;
        }
        std::printf("KERB %s worst %.2f at (%.1f, %.1f) mean %.2f over %d stations\n", name.c_str(), worst, wp.x, wp.y, sum / n, n);
    }
    for (const auto& a : ts.trace.arms) {
        std::vector<Vec2> ring = a.island;
        ring.push_back(ring.front());
        double worst = 0;
        Vec2 wp{};
        for (Vec2 p : cptest::stations(ring)) {
            const double d = ts.dist_to_outline(p);
            if (d > worst) worst = d, wp = p;
        }
        std::printf("ISLAND %s worst %.2f at (%.1f, %.1f)\n", a.name.c_str(), worst, wp.x, wp.y);
    }
}

TEST_CASE("trace report: corners") {
    cptest::TraceScene ts;
    std::string err;
    REQUIRE_MESSAGE(ts.build("photo_bloxham_a361", CP_DATA_DIR, err), err);
    for (const auto& [nd, j] : ts.rr.layouts.at(0).ring_junctions)
        for (const CornerCurve& cc : j.corners)
            std::printf("CORNER node %d radius %.1f requested %.1f angle %.0f arm_r(edge %d len %.1f trim %.1f) arm_l(edge %d len %.1f trim %.1f)\n", static_cast<int>(nd.value), cc.radius,
                        cc.requested_radius, cc.angle * 57.2958, static_cast<int>(cc.edge_r.value), j.arms[static_cast<std::size_t>(cc.arm_right)].edge_length,
                        j.trims[static_cast<std::size_t>(cc.arm_right)], static_cast<int>(cc.edge_l.value), j.arms[static_cast<std::size_t>(cc.arm_left)].edge_length,
                        j.trims[static_cast<std::size_t>(cc.arm_left)]);
}
