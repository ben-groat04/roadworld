#pragma once
// Photo-case fixtures for the tjunction8 tests: the nine Oxfordshire aerial layouts (data/layouts/photo_cases/, written by
// docs/progress/tjunction8/makelayouts.mjs from spec.json), junctions built, markings generated, minor arm found.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/junction.h"
#include "cp/layout_io.h"
#include "cp/markings.h"

namespace tj8 {
using namespace cp;

inline const MarkingRules& rules() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct Photo {
    std::unique_ptr<LoadedLayout> lay;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    int minor_arm = -1, pa = -1, pb = -1;
    EdgeId minor_edge;
    Vec2 axis{1, 0}, origin;  // main road direction (arm pa to arm pb), and the point on arm pa 40 m out
    Photo(const char* n, const char* minor_type) {
        std::string err;
        const auto f = std::filesystem::path(CP_DATA_DIR) / "layouts" / "photo_cases" / (std::string("aerial_") + n + ".layout.json");
        lay = load_layout_file(f, CP_DATA_DIR, err);
        REQUIRE_MESSAGE(lay, err);
        js = build_junctions(lay->graph, *lay->region, lay->overrides);
        REQUIRE(!js.junctions.empty());
        for (const auto& [id, jj] : js.junctions)
            if (jj.arms.size() == 3) j = &jj;
        REQUIRE(j);
        for (std::size_t i = 0; i < j->arms.size(); ++i) {
            const Edge* e = lay->graph.edge(j->arms[i].edge);
            if (e && e->road_type == minor_type) minor_arm = static_cast<int>(i), minor_edge = j->arms[i].edge;
        }
        REQUIRE(minor_arm >= 0);
        for (int i = 0; i < 3; ++i)
            if (i != minor_arm) (pa < 0 ? pa : pb) = i;
        s = generate_markings(lay->graph, *lay->region, rules(), js, {}).merged();
        const Vec2 a = arm_point(j->arms[static_cast<std::size_t>(pa)], 40, 0).pos.xy(), b = arm_point(j->arms[static_cast<std::size_t>(pb)], 40, 0).pos.xy();
        axis = (b - a) * (1.0 / (b - a).length());
        origin = a;
    }
    const JunctionArm& minor() const { return j->arms[static_cast<std::size_t>(minor_arm)]; }
    // Extent (m from the node along the minor arm's axis) of the marks of one category on the minor edge: {s_min, s_max, count}.
    struct Run { double lo = 1e9, hi = -1e9; int n = 0; };
    std::vector<Run> runs(MarkingCategory c) const {  // one entry per mark
        std::vector<Run> out;
        for (const Marking& m : s.marks) {
            if (m.category != c || m.edge != minor_edge) continue;
            Run r;
            for (const Vec3& p : s.points(m)) {
                const double t = (p.xy() - j->pos.xy()).dot(minor_out());
                r.lo = std::min(r.lo, t), r.hi = std::max(r.hi, t);
            }
            r.n = static_cast<int>(m.count);
            out.push_back(r);
        }
        std::sort(out.begin(), out.end(), [](const Run& a, const Run& b) { return a.lo < b.lo; });
        return out;
    }
    Vec2 minor_out() const { return {std::cos(minor().heading_out), std::sin(minor().heading_out)}; }
};

}  // namespace tj8

#include "cp/road_commands.h"
namespace tj8 {
// Tee of two main arms and a minor at minor_deg (region rows, no per-junction override), both driving sides.
struct Tee {
    std::shared_ptr<const RegionPack> region;
    RoadGraph g;
    CommandStack<RoadGraph> st{g};
    NodeId centre;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    int minor_arm = -1;
    Tee(const char* main_type, const char* minor_type, double minor_deg, DrivingSide side = DrivingSide::Left) {
        auto p = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(p, p.error);
        RegionPack rp = *p;
        rp.driving_side = side;
        region = std::make_shared<const RegionPack>(rp);
        g.set_region(region);
        spoke(0, main_type);
        spoke(180, main_type);
        spoke(minor_deg, minor_type);
        js = build_junctions(g, *region, {});
        j = js.find(centre);
        REQUIRE(j);
        for (std::size_t i = 0; i < j->arms.size(); ++i) {
            const Edge* e = g.edge(j->arms[i].edge);
            if (e && e->road_type == minor_type) minor_arm = static_cast<int>(i);
        }
        REQUIRE(minor_arm >= 0);
        s = generate_markings(g, *region, rules(), js, {}).merged();
    }
    void spoke(double deg, const char* type) {
        constexpr double d2r = kPi / 180;
        DrawRoadSpec sp;
        sp.road_type = type;
        RoadEnd c, far;
        far.pos = {150 * std::cos(deg * d2r), 150 * std::sin(deg * d2r), 0};
        c.pos = {0, 0, 0};
        c.existing_node = centre;
        sp.start = c;
        sp.end = far;
        REQUIRE(st.execute(make_draw_road(sp)));
        if (!centre.valid()) centre = g.edges().rbegin()->second.a;
    }
    // Extent along the main road (x axis) of the give way row (all GiveWayLine marks of the minor edge).
    bool row(double& lo, double& hi) const {
        lo = 1e9, hi = -1e9;
        for (const Marking& m : s.marks)
            if (m.category == MarkingCategory::GiveWayLine && m.edge == j->arms[static_cast<std::size_t>(minor_arm)].edge)
                for (const Vec3& q : s.points(m)) lo = std::min(lo, q.x), hi = std::max(hi, q.x);
        return hi > lo;
    }
    // x of the two corner tangent points on the main road's kerb line (the corners that touch the minor arm).
    void tangents(double& xa, double& xb) const {
        std::vector<double> xs;
        for (const CornerCurve& c : j->corners) {
            if (c.kerb.empty()) continue;
            if (c.arm_right == minor_arm) xs.push_back(c.conic_q.x);
            else if (c.arm_left == minor_arm) xs.push_back(c.conic_p.x);
        }
        REQUIRE(xs.size() == 2);
        xa = std::min(xs[0], xs[1]), xb = std::max(xs[0], xs[1]);
    }
};
}  // namespace tj8
