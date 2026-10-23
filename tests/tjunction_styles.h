#pragma once
// Per-edge styles of the single-photo road stretches the T-junction tests build (docs/progress/tjunction6, contract item 19): a stretch of road that differs
// from its road type carries the difference as EdgeStyle data, not as a road type of its own. Each value names its photo (Oxfordshire 12.5 cm orthophotos,
// 8 px per metre, measured by eye +-15 %).
#include <string>
#include <utility>

#include "cp/road_graph.h"

namespace cp::test_styles {

// A road type id with the style of the edge drawn with it.
struct Styled {
    std::string type;
    EdgeStyle style;
    Styled(const char* t) : type(t) {}
    Styled(const char* t, EdgeStyle s) : type(t), style(std::move(s)) {}
};

// aerial 79 and 89 main roads: 3.5 m lanes, no edge line, no hard strips (7.0 m between the verges), centre warning line
inline EdgeStyle noedge() {
    EdgeStyle s;
    s.markings = "rural_minor";
    s.lane_width_m = 3.5;
    s.margin_left_m = 0;
    s.margin_right_m = 0;
    return s;
}
// aerial 80 main road (B4100): 3.95 m lanes, hatched centre with rails across the side roads
inline EdgeStyle hatched_b() {
    EdgeStyle s;
    s.markings = "rural_hatched";
    s.lane_width_m = 3.95;
    return s;
}
// aerial 94 main road (A41): ladder centre strip that runs on through the side road
inline EdgeStyle hatched_a() {
    EdgeStyle s;
    s.markings = "rural_hatched_through";
    return s;
}
// aerial 81 main road: two 4.55 m lanes (9.1 m), plain centre strip of two broken lines with lane arrows
inline EdgeStyle pocket81() {
    EdgeStyle s;
    s.markings = "rural_plain_centre";
    s.lane_width_m = 4.55;
    return s;
}
// aerial 81 minor road: 9.4 m between the edges
inline EdgeStyle wide_minor81() {
    EdgeStyle s;
    s.lane_width_m = 4.7;
    return s;
}
// aerial 89 minor lane: no paint but the worn give way row across the side road's own carriageway
inline EdgeStyle unmarked89() {
    EdgeStyle s;
    s.markings = "lane_unmarked_narrow";
    return s;
}
// aerial 90 minor lane: centre dashes and stub
inline EdgeStyle dashed90() {
    EdgeStyle s;
    s.markings = "rural_lane_dashed";
    return s;
}
// aerial 90 main road: one pale hard margin of 2.4 m on the village (left) side, none on the other; bold solid centre line at the mouth, warning dashes beyond
inline EdgeStyle solid90() {
    EdgeStyle s;
    s.markings = "rural_solid_centre";
    s.margin_left_m = 2.4;
    s.margin_right_m = 0;
    return s;
}
inline EdgeStyle warning90() {
    EdgeStyle s = solid90();
    s.markings = "rural_warning_centre";
    return s;
}

}  // namespace cp::test_styles
