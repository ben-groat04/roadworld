// Priority T-junction, round 6 (docs/progress/tjunction6). The nine photo cases are laid out in data/layouts/photo_cases/ (written by
// docs/progress/tjunction6/makelayouts.mjs from spec.json: the registration of each Oxfordshire 12.5 cm orthophoto, 8 px per metre).
// Every expected value names its source: PHOTO (measured on that orthophoto, the photo itself is private) or RULE (a written rule:
// docs/road-marking-rules.md, DfT TSM Ch5) or GEOMETRY (the definition of the thing).
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/junction.h"
#include "cp/layout_io.h"
#include "cp/markings.h"

using namespace cp;

namespace {

const MarkingRules& rules6() {
    static const MarkingRules r = [] {
        auto x = load_marking_rules_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(x, x.error);
        return *x;
    }();
    return r;
}

struct PhotoCase {
    std::unique_ptr<LoadedLayout> lay;
    JunctionSet js;
    const Junction* j = nullptr;
    MarkingSet s;
    int minor_arm = -1, pa = -1, pb = -1;  // minor arm and the two through arms
    EdgeId minor_edge;
    explicit PhotoCase(const char* n, const char* minor_type) {
        std::string err;
        lay = load_layout_file(std::filesystem::path(CP_DATA_DIR) / "layouts" / "photo_cases" / (std::string("aerial_") + n + ".layout.json"), CP_DATA_DIR, err);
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
        s = generate_markings(lay->graph, *lay->region, rules6(), js, {}).merged();
    }
    // length (m) of the stretch of the main road's edge covered by the give way row: projection of its points on the chord between the through arms
    double gw_run() const {
        const Vec2 a = arm_point(j->arms[static_cast<std::size_t>(pa)], 40, 0).pos.xy(), b = arm_point(j->arms[static_cast<std::size_t>(pb)], 40, 0).pos.xy();
        Vec2 d = b - a;
        d = d * (1.0 / d.length());
        double lo = 1e9, hi = -1e9;
        for (const Marking& m : s.marks)
            if (m.category == MarkingCategory::GiveWayLine && m.edge == minor_edge)
                for (const Vec3& p : s.points(m)) {
                    const double t = (p.xy() - a).dot(d);
                    lo = std::min(lo, t), hi = std::max(hi, t);
                }
        return hi > lo ? hi - lo : 0.0;
    }
};

}  // namespace

TEST_CASE("tjunction6 probe: give way run per photo case" ) {
    const struct { const char* n; const char* minor; } cs[] = {{"77", "rural_minor_5m5"}, {"78", "rural_access_9m"}, {"79", "rural_apron_9m"}, {"80", "rural_minor_5m5"},
                                                               {"81", "rural_minor_5m5"}, {"89", "rural_track_5m"}, {"90", "rural_track_5m"},
                                                               {"91", "rural_track_5m"}, {"94", "rural_apron_concrete_6m"}};
    for (const auto& c : cs) {
        PhotoCase p(c.n, c.minor);
        std::cout << "PROBE " << c.n << " run " << p.gw_run() << std::endl;
    }
}

TEST_CASE("tjunction6 probe: corners 78") {
    PhotoCase p("78", "rural_access_9m");
    for (std::size_t i = 0; i < p.j->arms.size(); ++i) std::cout << "ARM " << i << " heading " << p.j->arms[i].heading_out * 57.29578 << " trim " << p.j->trims[i] << " cls " << p.j->arms[i].road_class << std::endl;
    for (const CornerCurve& c : p.j->corners)
        std::cout << "CORNER " << c.arm_right << "-" << c.arm_left << " ang " << c.angle * 57.29578 << " R " << c.radius << " sR " << c.s_right << " sL " << c.s_left << " kerb " << c.kerb.size() << std::endl;
    for (const Marking& m : p.s.marks) if (m.edge == p.minor_edge) std::cout << "MARK cat " << static_cast<int>(m.category) << " style " << p.s.style_id(m) << std::endl;
}
