#include "cp/lanes.h"

#include <algorithm>

namespace cp {

namespace {

TravelDir flip(TravelDir d) {
    if (d == TravelDir::Forward) return TravelDir::Backward;
    if (d == TravelDir::Backward) return TravelDir::Forward;
    return d;
}

Lane make_lane(const CrossSectionSlot& s, int source, double offset, TravelDir dir) {
    Lane l;
    l.source_slot = source;
    l.lane_type = s.lane_type;
    l.offset = offset;
    l.width = s.width;
    l.dir = dir;
    return l;
}

// +1 when the nearside of travel a -> b is on the left.
double nearside_sign(DrivingSide side) { return side == DrivingSide::Left ? 1.0 : -1.0; }

// Whole cross-section listed offside -> nearside, centred on the centreline.
std::vector<Lane> centred(const std::vector<CrossSectionSlot>& slots, DrivingSide side) {
    double total = 0;
    for (const auto& s : slots) total += s.width;
    std::vector<Lane> out;
    double u = 0;  // distance from the offside edge
    for (std::size_t i = 0; i < slots.size(); ++i) {
        const double centre = u + slots[i].width / 2 - total / 2;  // toward nearside
        out.push_back(make_lane(slots[i], static_cast<int>(i), nearside_sign(side) * centre, slots[i].dir));
        u += slots[i].width;
    }
    return out;
}

// Half cross-section (centre -> nearside) for forward travel, mirrored for backward.
std::vector<Lane> two_way(const std::vector<CrossSectionSlot>& half, const std::vector<CrossSectionSlot>& backward, DrivingSide side) {
    std::vector<Lane> out;
    const double sgn = nearside_sign(side);
    double d = 0;
    for (std::size_t i = 0; i < half.size(); ++i) {
        const double centre = d + half[i].width / 2;
        out.push_back(make_lane(half[i], static_cast<int>(i), sgn * centre, half[i].dir));
        if (backward.empty()) out.push_back(make_lane(half[i], static_cast<int>(i), -sgn * centre, flip(half[i].dir)));
        d += half[i].width;
    }
    d = 0;
    for (std::size_t i = 0; i < backward.size(); ++i) {  // an unmirrored second half (aerial 90: one-sided hard margin)
        const double centre = d + backward[i].width / 2;
        out.push_back(make_lane(backward[i], static_cast<int>(i), -sgn * centre, flip(backward[i].dir)));
        d += backward[i].width;
    }
    return out;
}

// The edge's own deviations (EdgeStyle) applied to one half cross-section: driving slots take lane_width, the hard strip takes margin
// (inserted before the verge when the half has none, removed for 0; margin < 0 keeps the type's).
std::vector<CrossSectionSlot> styled(std::vector<CrossSectionSlot> half, double lane_width, double margin) {
    if (lane_width > 0)
        for (CrossSectionSlot& s : half)
            if (s.lane_type == "driving") s.width = lane_width;
    if (margin >= 0) {
        auto hs = std::find_if(half.begin(), half.end(), [](const CrossSectionSlot& s) { return s.lane_type == "hard_strip"; });
        if (hs != half.end()) {
            hs->width = margin;
            hs->new_build_width = 0;
            if (margin <= 0) half.erase(hs);
        } else if (margin > 0) {
            CrossSectionSlot s;
            s.lane_type = "hard_strip";
            s.width = margin;
            auto at = std::find_if(half.begin(), half.end(), [](const CrossSectionSlot& v) { return v.lane_type == "verge"; });
            half.insert(at, s);
        }
    }
    return half;
}

}  // namespace

std::vector<Lane> instantiate_lanes(const Edge& e, const RoadType& type, DrivingSide side) {
    std::vector<Lane> lanes;
    const EdgeStyle& st = e.style;
    if (type.dual) lanes = centred(type.carriageway, side);
    else if (type.two_way && !e.one_way) {
        if (st.lane_width_m > 0 || st.margin_left_m >= 0 || st.margin_right_m >= 0) {
            // the half given in the type lies on the nearside of a -> b (the left with driving on the left); the other half mirrors it unless the type lists its own
            const double m_near = side == DrivingSide::Left ? st.margin_left_m : st.margin_right_m, m_off = side == DrivingSide::Left ? st.margin_right_m : st.margin_left_m;
            lanes = two_way(styled(type.half, st.lane_width_m, m_near), styled(type.half_backward.empty() ? type.half : type.half_backward, st.lane_width_m, m_off), side);
        } else {
            lanes = two_way(type.half, type.half_backward, side);
        }
    } else if (st.lane_width_m > 0) lanes = centred(styled(type.one_way_variant, st.lane_width_m, -1), side);
    else lanes = centred(type.one_way_variant, side);
    std::stable_sort(lanes.begin(), lanes.end(),
                     [](const Lane& a, const Lane& b) { return a.offset > b.offset; });
    for (std::size_t i = 0; i < lanes.size(); ++i) lanes[i].slot = static_cast<int>(i);
    return lanes;
}

double cross_section_width(const std::vector<Lane>& lanes) {
    double w = 0;
    for (const Lane& l : lanes) w += l.width;
    return w;
}

}  // namespace cp
