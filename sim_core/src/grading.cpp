// Ground grading, round 10: the plan-first rewrite (docs/research/earthworks-method-review.md, sections B and C; grading.h).
//
// Order of work (one idea per step, nothing re-derived downstream):
//   1. read the natural ground along the normal of every station and side (Probe);
//   2. decide the section type per station and side from that profile and the limits only: Slope, WallSlope (one wall),
//      RockFace, Structure (no slope, wall or rock face can daylight), or Refuse (not even a structure fits);
//   3. regularise along the road on plan values (a Viterbi pass over the types, a rate-limited envelope of the wall height);
//   4. resolve between roads in plan space (dual medians, one shared wall owned by the lower road, contact limits);
//   5. give a free end a designed run-out (virtual stations that narrow the platform and ease the formation into the ground);
//   6. emit ONE section polyline per station and side (the ribbon) and stitch consecutive stations into strips;
//   7. build everything from the ribbons: the ground raster (grade_tile_into), the wall meshes (wall_runs), the rock flags
//      (surface_runs) and the structure proposals (required_structures).
// Deleted on purpose: tiers, the needs / kind-2 output, run_treatment, has_alt / alt / sw, wing blends, per-texel mixing of nine
// weights, apply_bound, relax_tile as plan repair, end_ceil / cap_f / end_w / bw. Every texel of the raster is a pure function of
// its own position and its natural height, so the ground is identical for any tile size.
#include "cp/grading.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <unordered_map>
#include <utility>

#include "cp/lanes.h"

namespace cp {

GradingParams GradingParams::from_rules(const GradingRules& r) {
    GradingParams p;
    p.formation_drop = r.formation_drop;
    p.batter = r.batter;
    p.wall_batter = r.wall_batter;
    p.verge = r.verge;
    p.wall_thickness = r.wall_thickness;
    p.round_daylight = r.round_daylight;
    p.toe_ditch_depth = r.toe_ditch_depth;
    p.toe_ditch_width = r.toe_ditch_width;
    p.wall_start = r.wall_start;
    p.wall_max_height = r.wall_max_height;
    p.wall_min_height = r.wall_min_height;
    p.wall_end_rate = r.wall_end_rate;
    p.wall_parapet = r.wall_parapet;
    p.drop_barrier_h = r.drop_barrier_h;
    p.wall_cap = r.wall_cap;
    p.slope_max_ratio = r.slope_max_ratio;
    p.rock_cut_batter = r.rock_cut_batter;
    p.rock_face_max = r.rock_face_max;
    p.corridor_max = r.corridor_max;
    p.tunnel.clear_height = r.tunnel_clear_height;
    return p;
}

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kInf = 1e18;
// Round 13: five tunables became constants (they were never region data and nothing varied them): slope run slack, portal plane margin and overshoot, auto-structure gap fill and minimum tunnel run.
constexpr double kSlopeRunSlack = 2.0;  // m, a slope may run this much farther than slope_max_ratio times the flat-ground run
constexpr double kPlaneMargin = 4.0;    // m, a portal's plane test covers segments within (road reach + this) of path length
constexpr double kPlaneOver = 0.75;     // m, grading stops this far past a portal plane
constexpr int kStructureGap = 8;        // auto bridge / tunnel: gaps shorter than this many stations are filled
constexpr int kStructureMinRun = 8;     // auto tunnel: runs shorter than this many stations are dropped
constexpr double kRes = 0.5;              // m, the raster texel (the solid wall band keeps its last texel as the ramp inside the wall)
constexpr double kWallVisible = 0.35;     // m: the wall mesh starts at this retained height (photo 46: one gabion course steps the wall down); a run closes with a zero-height point one station on
constexpr double kWallPlan = 0.05;        // m: the plan carries a wall (a 1.5 m solid band and a foot) from this height; below it the section is a plain slope
constexpr double kShareGap = 15.0;        // m between the facing footprints of two roads up to which they share ONE wall / flat ground (photo 50)
constexpr double kEqualLevel = 0.5;       // m: two facing roads closer in level than this are joined by flat ground, not a wall
constexpr double kParallel = 0.9;         // |cos| of the heading difference of "roughly parallel" roads (a crossing road is a junction)

using Flags = std::vector<char>;

// Fill false runs shorter than max_gap that sit between true samples.
void close_gaps(Flags& a, int max_gap) {
    const int n = static_cast<int>(a.size());
    int i = 0;
    while (i < n) {
        if (a[static_cast<std::size_t>(i)]) { ++i; continue; }
        int j = i;
        while (j < n && !a[static_cast<std::size_t>(j)]) ++j;
        if (i > 0 && j < n && j - i < max_gap)
            for (int k = i; k < j; ++k) a[static_cast<std::size_t>(k)] = 1;
        i = j;
    }
}

void drop_short(Flags& a, int min_run) {
    const int n = static_cast<int>(a.size());
    int i = 0;
    while (i < n) {
        if (!a[static_cast<std::size_t>(i)]) { ++i; continue; }
        int j = i;
        while (j < n && a[static_cast<std::size_t>(j)]) ++j;
        if (j - i < min_run)
            for (int k = i; k < j; ++k) a[static_cast<std::size_t>(k)] = 0;
        i = j;
    }
}

// ---------------------------------------------------------------------------------------------
// Profiles and section geometry
// ---------------------------------------------------------------------------------------------

// Natural ground along the normal of one side of one station, at lateral e = kRes * i beyond the footprint edge, plus the first
// contact with another road's footprint (plan-space resolution between roads).
struct Probe {
    double zf = 0;      // formation level at the station
    bool cut = false;   // natural ground at the edge is higher than the formation
    std::vector<float> N;
    double ce = kInf, cz = 0;  // first contact with another road's footprint: lateral e, its formation level there
    int cB = -1;
    bool cpar = false;     // roughly parallel
    bool canti = false;    // anti-parallel and the same dual type: a median
    double cgap = 0;       // the other road's median gap
    double emax() const { return (static_cast<double>(N.size()) - 1) * kRes; }
    double at(double e) const {
        const double f = std::clamp(e / kRes, 0.0, static_cast<double>(N.size() - 1));
        const std::size_t i = static_cast<std::size_t>(f);
        if (i + 1 >= N.size()) return N.back();
        const double u = f - static_cast<double>(i);
        return N[i] * (1 - u) + N[i + 1] * u;
    }
};

double hinge(double u, double hb) {
    if (u <= 0) return 0.0;
    return hb > 0 ? (u < hb ? u * u / (2 * hb) : u - hb / 2) : u;
}

// weight of the cut design at a free end where the ground is `dz` above the formation (the fill design takes the rest): smooth, no kink where it reaches 0 or 1 (a kink is a crease)
double cut_weight(double dz) {
    const double t = std::clamp(0.5 + dz / 2.0, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
constexpr double kCreaseK = 1.4;  // roll-over height window per unit of squared slope break (see apply_end)
double smax(double d, double k) { return k <= 0 ? std::max(d, 0.0) : d >= k ? d : d <= -k ? 0.0 : (d + k) * (d + k) / (4 * k); }

// The section a free end continues a cut (fill) with: the plan of the end station's side that is cut (fill). A median / shared / supported side has no
// end section (the end uses the plain verge-and-batter design there).
const SidePlan* end_section(const SidePlan& l, const SidePlan& r, bool cut) {
    for (const SidePlan* s : {&l, &r})
        if (s->n >= 2 && s->cut == cut && !s->shared && (s->type == SectionType::Slope || s->type == SectionType::WallSlope || s->type == SectionType::RockFace)) return s;
    return nullptr;
}

// ---- the section polyline ----
void sp_add(SidePlan& s, double e, double z, int cls) {
    if (s.n >= kMaxSectionPoints) return;
    if (s.n > 0 && e <= static_cast<double>(s.e[s.n - 1]) + 1e-6) {  // coincident / backwards: keep the later height, the segment class of the earlier one
        s.z[s.n - 1] = static_cast<float>(z);
        return;
    }
    s.e[s.n] = static_cast<float>(e);
    s.z[s.n] = static_cast<float>(z);
    s.seg[s.n] = static_cast<std::uint8_t>(s.n == 0 ? 0 : cls);
    ++s.n;
}

// Height of the polyline at lateral e (the last segment's slope carries on beyond the end) and the class of the segment there.
inline double sp_eval(const SidePlan& s, double e, int* cls = nullptr) {
    if (s.n == 0) { if (cls) *cls = 0; return 0.0; }
    if (s.n == 1 || e <= static_cast<double>(s.e[0])) { if (cls) *cls = s.n > 1 ? s.seg[1] : 0; return s.z[0]; }
    int i = 1;
    while (i < s.n - 1 && static_cast<double>(s.e[i]) < e) ++i;
    const double e0 = s.e[i - 1], e1 = s.e[i], z0 = s.z[i - 1], z1 = s.z[i];
    if (cls) *cls = s.seg[i];
    return z0 + (z1 - z0) * (e - e0) / (e1 - e0);
}

struct Built {
    SidePlan sp;
    bool ok = false;     // daylights (or lands on a neighbouring road) within the limits
    bool eff = false;    // and does so without chasing the hillside
};

// Smooth roll-over half-height (vertical): the slope's top / toe is rounded over round_daylight metres of its run.
double roll_k(const GradingParams& p) { return p.round_daylight / (2 * p.batter); }
// the same horizontal roll-over on the slope above a wall (steeper batter: the vertical half-height shrinks with it)
// the same horizontal roll-over on the steep rock face: its crest is rounded over round_daylight metres too, not over a quarter of that
double roll_k_rock(const GradingParams& p) { return p.round_daylight / (2 * p.rock_cut_batter); }

// Soil section: verge + batter (h == 0), or one wall of height h at the footprint edge with the batter above (cut) / below (fill)
// it; nat: the wall reaches the natural ground (nothing is regraded beyond it).
// The slope above a wall steepens from the free batter to wall_batter as the wall grows to wall_min_height (a wall that is dying into the bank carries the free batter, so the two sections match where a wall run ends)
double batter_above_wall(const GradingParams& p, double h) {
    const double f = p.wall_min_height > 1e-9 ? std::clamp(h / (2 * p.wall_min_height), 0.0, 1.0) : (h > 0 ? 1.0 : 0.0);
    return p.batter + (p.wall_batter - p.batter) * f;
}

Built build_soil_impl(const Probe& P, const GradingParams& p, double h, bool nat, double hbe, double rke) {
    Built b;
    SidePlan& sp = b.sp;
    const bool cut = P.cut, wall = h > 0;
    const double sg = cut ? 1.0 : -1.0, zf = P.zf, T = p.wall_thickness, bt = batter_above_wall(p, h), verge = p.verge;  // above a wall the soil / vegetated slope is steeper (photos 46, 05, 53: a 1 : 1 to 1 : 1.5 bank over a 2 m wall)
    const double e0 = wall ? T : verge, L = zf + sg * h, rk = rke;
    const double dw = p.toe_ditch_width;
    const double dd = (!wall && cut && p.toe_ditch_depth > 0 && dw > 0) ? p.toe_ditch_depth * std::min(1.0, std::max(0.0, P.at(verge + dw / 2) - zf)) : 0.0;
    auto des = [&](double e) {
        double v = e <= e0 ? L : L + sg * hinge(e - e0, hbe) / bt;
        if (dd > 0 && e > verge && e < verge + dw) v -= dd * std::pow(std::sin(kPi * (e - verge) / dw), 2);
        return v;
    };
    sp.cut = cut;
    sp.wall_h = static_cast<float>(h);
    sp.wall_top = static_cast<float>(cut ? zf + h : zf);
    sp.wall_foot = static_cast<float>(cut ? zf : zf - h);
    sp.wall_nat = wall && nat;
    sp.type = wall ? SectionType::WallSlope : SectionType::Slope;
    double e_d = 0, e_end = 0;
    if (wall && nat) {
        e_d = e_end = T;
    } else {
        const double Em = P.emax();
        bool found = false, landed = false;
        for (double e = e0; e <= Em + 1e-9; e += kRes) {
            const double v = des(e);
            if (P.ce < kInf && e >= P.ce) {  // lands on a neighbouring road's footprint: fits only if it arrives on the right side of its formation
                const double vc = des(P.ce);
                if (cut ? vc >= P.cz - 0.05 : vc <= P.cz + 0.05) { found = landed = true; e_d = e_end = P.ce; }
                break;
            }
            const double n = P.at(e);
            if (cut ? v >= n : v <= n) { found = true; e_d = e; break; }
        }
        if (!found) return b;
        if (!landed) {
            e_end = Em;
            for (double e = e_d; e <= Em + 1e-9; e += kRes) {
                const double v = des(e), n = P.at(e);
                if ((cut ? v - n : n - v) >= 1.5 * rk) { e_end = e; break; }
            }
        }
        if ((e_d - e0) / bt > p.wall_start + 1e-9) return b;
        const double H0 = std::max(0.0, sg * (P.at(e0) - L));
        b.eff = landed || (e_d - e0) <= p.slope_max_ratio * H0 * bt + kSlopeRunSlack;
    }
    b.ok = true;
    sp.daylight_e = static_cast<float>(e_d);
    sp.e_end = static_cast<float>(e_end);
    sp.height = static_cast<float>(std::abs(des(e_d) - zf));
    // the polyline
    sp_add(sp, 0, zf, 0);
    if (wall) {
        sp_add(sp, T - kRes, zf, 1);
        sp_add(sp, T, L, 1);
        if (nat) {  // design extension past the last point (the raster stops at e_end): the slope the wall would carry on with, so neighbouring sections blend into it
            sp_add(sp, T + 10.0, L + sg * 10.0 / bt, 0);
        } else {
            for (int k = 1; k <= 4; ++k) {
                const double e = T + hbe * k / 4;
                if (e < e_end) sp_add(sp, e, des(e), 0);
            }
            sp_add(sp, e_end, des(e_end), 0);
        }
    } else {
        sp_add(sp, verge, zf, 0);
        std::vector<double> bp;
        for (int k = 1; k <= 4; ++k) {
            if (dd > 0) bp.push_back(verge + dw * k / 4);
            bp.push_back(verge + hbe * k / 4);
        }
        std::sort(bp.begin(), bp.end());
        for (const double e : bp)
            if (e < e_end - 1e-6) sp_add(sp, e, des(e), 0);
        sp_add(sp, e_end, des(e_end), 0);
    }
    return b;
}

// The hinge (1 m) and the toe roll-over (round_daylight) are fixed lengths: a shorter rounding than about 0.85 m puts a crease above 0.3 into 0.5 m texels.
Built build_soil(const Probe& P, const GradingParams& p, double h, bool nat) { return build_soil_impl(P, p, h, nat, p.round_hinge * p.batter / batter_above_wall(p, h), p.round_daylight / (2 * batter_above_wall(p, h))); }

// Engineered rock-cut face (cut side only), built to photos 04, 98, 100 and TDOT drawing 05: verge, rock-trap ditch, then ONE continuous face at rock_cut_batter
// that springs from the roadside strip (photos 04, 98, 100 show a gravel strip and a ditch, no catchment shelf) up to the ground; its crest is rolled over by the
// raster. The tallest face is rock_face_max = 120 ft, the last row of drawing 05's table (it runs to 200 ft; photos 04, 98, 100 show faces of 9 to 12 m, none
// taller); a taller cut is a tunnel. No overburden bench: photos 04, 98 and 38 show none (round 13; only TDOT drawing 05 draws one, and photos outrank drawings).
Built build_rock(const Probe& P, const GradingParams& p) {
    Built b;
    if (!P.cut) return b;
    const double zf = P.zf, verge = p.verge, dw = p.toe_ditch_width, rb = p.rock_cut_batter, Em = P.emax();
    const double eC = verge + dw;
    auto des = [&](double e) {
        if (e <= verge) return zf;
        if (e < eC) {
            const double u = std::sin(kPi * (e - verge) / dw);
            return zf - 1.5 * p.toe_ditch_depth * u * u;
        }
        return zf + (e - eC) / rb;
    };
    double e_d = -1;
    bool landed = false;
    for (double e = eC; e <= Em + 1e-9; e += kRes) {
        if (P.ce < kInf && e >= P.ce) {
            if (des(P.ce) >= P.cz - 0.05) { e_d = P.ce; landed = true; }
            break;
        }
        if (des(e) >= P.at(e)) { e_d = e; break; }
    }
    if (e_d < 0) return b;
    double e_end = landed ? P.ce : Em;
    if (!landed)
        for (double e = e_d; e <= Em + 1e-9; e += kRes)
            if (des(e) - P.at(e) >= 1.5 * roll_k_rock(p)) { e_end = e; break; }
    SidePlan& sp = b.sp;
    b.ok = b.eff = true;
    sp.type = SectionType::RockFace;
    sp.cut = true;
    sp.daylight_e = static_cast<float>(e_d);
    sp.e_end = static_cast<float>(e_end);
    sp.height = static_cast<float>(des(e_d) - zf);
    sp_add(sp, 0, zf, 0);
    sp_add(sp, verge, zf, 0);
    for (int k = 1; k <= 4; ++k) sp_add(sp, verge + dw * k / 4, des(verge + dw * k / 4), 0);
    sp_add(sp, std::min(e_end, eC + 1.0), des(std::min(e_end, eC + 1.0)), 2);
    sp_add(sp, e_end, des(e_end), 2);
    if (b.sp.height > p.rock_face_max + 1e-9) return Built{};
    return b;
}

// A retained bench: a wall of height h at the footprint edge holding a flat plateau at the wall top that is HIGHER than the natural ground behind it
// (the shared wall between two roads, tapering out beyond the end of the shared run). The plateau ends where the natural ground rises to meet it.
Built build_bench(const Probe& P, const GradingParams& p, double h) {
    Built b;
    SidePlan& sp = b.sp;
    const double zf = P.zf, T = p.wall_thickness, top = zf + h, rk = roll_k(p);
    const double Em = P.emax();
    double e_end = Em;
    for (double e = T; e <= Em + 1e-9; e += kRes)
        if (P.at(e) - top >= 1.5 * rk) { e_end = e; break; }
    if (P.ce < kInf) e_end = std::min(e_end, P.ce + 0.75);
    e_end = std::max(e_end, T + kRes);
    b.ok = b.eff = true;
    sp.type = SectionType::WallSlope;
    sp.cut = true;
    sp.wall_h = static_cast<float>(h);
    sp.wall_top = static_cast<float>(top);
    sp.wall_foot = static_cast<float>(zf);
    sp.wall_nat = true;
    sp.shared = true;
    sp.daylight_e = static_cast<float>(e_end);
    sp.e_end = static_cast<float>(e_end);
    sp.height = static_cast<float>(h);
    sp_add(sp, 0, zf, 0);
    sp_add(sp, T - kRes, zf, 1);
    sp_add(sp, T, top, 1);
    sp_add(sp, e_end, top, 4);
    return b;
}

// Everything the plan needs to know about one side of one station before choosing.
struct Cand {
    bool cut = false;
    double HT = 0;                 // natural height at the wall's back face, in the side's direction (>= 0)
    bool s_ok = false, s_eff = false;
    bool w_ok = false, w_nat = false;
    double w_h = 0;
    bool r_ok = false;
    double r_h = 0;                // height of the rock face at its daylight (the size of the step if the type changes here)
};

void make_cand(const Probe& P, const GradingParams& p, Cand& c) {
    c = Cand{};
    c.cut = P.cut;
    const double sg = P.cut ? 1.0 : -1.0;
    c.HT = std::max(0.0, sg * (P.at(p.wall_thickness) - P.zf));
    const Built S = build_soil(P, p, 0, false);
    c.s_ok = S.ok;
    c.s_eff = S.eff;
    if (c.HT >= kWallVisible) {
        if (c.HT <= p.wall_max_height) {
            c.w_ok = c.w_nat = true;
            c.w_h = c.HT;
        } else {
            const Built W = build_soil(P, p, p.wall_max_height, false);
            if (W.ok && (P.cut || W.eff)) { c.w_ok = true; c.w_h = p.wall_max_height; }  // cut: a low wall with a soil slope above that daylights within wall_start always beats a rock face; fill: only where the slope below is not a long chase of the hillside
        }
    }
    if (P.cut) {
        const Built R = build_rock(P, p);
        c.r_ok = R.ok;
        c.r_h = R.ok ? R.sp.height : 0.0;
    }
}

enum Pick { PSlope = 0, PWall = 1, PRock = 2, PStruct = 3 };

double pick_cost(const Cand& c, int pk) {
    switch (pk) {
        case PSlope: return c.s_ok ? (c.s_eff ? 0.0 : 3.0) : kInf;
        case PWall: return c.w_ok ? (c.w_nat ? 1.0 : 2.0) : kInf;
        case PRock: return c.r_ok ? 3.5 : kInf;  // a rock face only where no soil slope and no wall with a soil slope above it can daylight (photos 46, 05, 53: a low wall under a vegetated bank; rock faces: 04, 98, 100)
        default: return c.cut && (c.s_ok || c.w_ok || c.r_ok) ? kInf : 20.0;  // the open side of a structure is never a cut that something else can hold (a cliff beside the deck)
    }
}

// Regularise the type along the road: a Viterbi pass per chain of consecutive stations whose switch penalty removes one-station flicker
// where the ground sits on a threshold. Skipped stations (structure, fixed by a neighbouring road) end a chain.
void choose_types(const std::vector<Cand>& C, const Flags& skip, std::vector<int>& pick) {
    const int n = static_cast<int>(C.size());
    pick.assign(static_cast<std::size_t>(n), PStruct);
    constexpr double kRockEdge = 40.0;  // extra cost per metre of rock face height above kRockFree at a change to or from a rock face: a rock face ends where it has faded to a low cut, never as a cliff
    constexpr double kRockFree = 1.5;
    constexpr double kSwitch = 10.0;  // a change of type (wall <-> rock face <-> slope) costs more than a stretch of the dearer type: no flicker where the ground sits on a threshold
    int i = 0;
    while (i < n) {
        if (skip[static_cast<std::size_t>(i)]) { ++i; continue; }
        int j = i;
        while (j < n && !skip[static_cast<std::size_t>(j)]) ++j;  // chain [i, j)
        const int m = j - i;
        std::vector<std::array<double, 4>> cost(static_cast<std::size_t>(m));
        std::vector<std::array<int, 4>> from(static_cast<std::size_t>(m));
        for (int q = 0; q < m; ++q)
            for (int k = 0; k < 4; ++k) {
                double best = 0;
                int bf = -1;
                if (q > 0) {
                    best = kInf * 4;
                    for (int f = 0; f < 4; ++f) {
                        double sw = f == k ? 0.0 : kSwitch;
                        if (f != k && (f == PRock || k == PRock))
                            sw += kRockEdge * std::max(0.0, std::max(C[static_cast<std::size_t>(i + q - 1)].r_h, C[static_cast<std::size_t>(i + q)].r_h) - kRockFree);
                        const double v = cost[static_cast<std::size_t>(q - 1)][static_cast<std::size_t>(f)] + sw;
                        if (v < best) { best = v; bf = f; }
                    }
                }
                cost[static_cast<std::size_t>(q)][static_cast<std::size_t>(k)] = best + pick_cost(C[static_cast<std::size_t>(i + q)], k);
                from[static_cast<std::size_t>(q)][static_cast<std::size_t>(k)] = bf;
            }
        int k = 0;
        double bv = kInf * 8;
        for (int f = 0; f < 4; ++f)
            if (cost[static_cast<std::size_t>(m - 1)][static_cast<std::size_t>(f)] < bv) { bv = cost[static_cast<std::size_t>(m - 1)][static_cast<std::size_t>(f)]; k = f; }
        for (int q = m - 1; q >= 0; --q) {
            pick[static_cast<std::size_t>(i + q)] = k;
            k = from[static_cast<std::size_t>(q)][static_cast<std::size_t>(k)];
            if (k < 0) break;
        }
        i = j;
    }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Plan stage: stations, neighbours, the plan per side (a free end gets a decay window in the raster: grade_tile_into)
// ---------------------------------------------------------------------------------------------
namespace {

// Real road segments of every road (structure-to-structure segments left out: a road under a bridge has no footprint there), indexed
// in a coarse grid so a probe point finds the nearby footprints without scanning every road.
struct SegIndex {
    struct Seg {
        double ax, ay, bx, by, za, zb, h;
        int road;
        double hw;
        bool bored_a = false, bored_b = false;  // the segment starts / ends at a tunnel portal: its footprint stops at the portal plane (the bore under the hill carries no tarmac)
    };
    std::vector<Seg> segs;
    std::unordered_map<long long, std::vector<int>> cells;
    static constexpr double kCell = 16.0;
    static long long key(long long i, long long j) { return i * 1000003LL + j; }
    void add(const Seg& s) {
        const int id = static_cast<int>(segs.size());
        segs.push_back(s);
        const long long i0 = static_cast<long long>(std::floor((std::min(s.ax, s.bx) - s.hw) / kCell)), i1 = static_cast<long long>(std::floor((std::max(s.ax, s.bx) + s.hw) / kCell));
        const long long j0 = static_cast<long long>(std::floor((std::min(s.ay, s.by) - s.hw) / kCell)), j1 = static_cast<long long>(std::floor((std::max(s.ay, s.by) + s.hw) / kCell));
        for (long long i = i0; i <= i1; ++i)
            for (long long j = j0; j <= j1; ++j) cells[key(i, j)].push_back(id);
    }
    // nearest footprint (distance to the centreline <= hw - margin) of a road other than `self` containing (x, y)
    bool hit(double x, double y, int self, double margin, const Seg*& out, double& tt) const {
        const auto it = cells.find(key(static_cast<long long>(std::floor(x / kCell)), static_cast<long long>(std::floor(y / kCell))));
        if (it == cells.end()) return false;
        double best = kInf;
        for (const int id : it->second) {
            const Seg& s = segs[static_cast<std::size_t>(id)];
            if (s.road == self) continue;
            const double dx = s.bx - s.ax, dy = s.by - s.ay, L2 = dx * dx + dy * dy;
            double u = L2 > 1e-12 ? ((x - s.ax) * dx + (y - s.ay) * dy) / L2 : 0.0;
            if ((u < 0 && s.bored_a) || (u > 1 && s.bored_b)) continue;
            u = u < 0 ? 0 : u > 1 ? 1 : u;
            const double ex = x - s.ax - u * dx, ey = y - s.ay - u * dy, d = std::hypot(ex, ey);
            if (d <= s.hw - margin && d < best) { best = d; out = &s; tt = u; }
        }
        return best < kInf;
    }
};

struct Stn {
    RoadSample* rs = nullptr;
    double s = 0, x = 0, y = 0, zf = 0, h = 0, hw = 0;
    bool br = false, tu = false;
    Probe P[2];
    Cand C[2];
    int pick[2] = {PStruct, PStruct};
    int mode[2] = {0, 0};  // 0 normal, 1 flat ground to the facing road (median / same level), 2 the one shared wall (this road is the lower), 3 supported by the other road's wall
    double mz[2] = {0, 0}, mec[2] = {0, 0};
    double henv[2] = {0, 0};
    bool wing[2] = {false, false};
    double wing_h[2] = {0, 0};
};

double formation_at(const RoadSample& s, const GradingParams& p) { return s.z - p.formation_drop; }

// The natural ground along the normal of a side, the first contact with another road's footprint, and cut / fill.
void probe_side(Stn& st, int side, const GroundFn& ground, const GradingParams& p, const SegIndex* idx, int self) {
    Probe& P = st.P[side];
    const double sg = side == 0 ? 1.0 : -1.0;
    const double nx = -std::sin(st.h) * sg, ny = std::cos(st.h) * sg;
    const double ox = st.x + nx * st.hw, oy = st.y + ny * st.hw;
    const int K = std::max(4, static_cast<int>(std::floor(p.corridor_max / kRes)));
    P.zf = st.zf;
    P.N.resize(static_cast<std::size_t>(K) + 1);
    for (int i = 0; i <= K; ++i) P.N[static_cast<std::size_t>(i)] = static_cast<float>(ground(ox + nx * i * kRes, oy + ny * i * kRes));
    P.cut = static_cast<double>(P.N[0]) - st.zf > 1e-3;
    P.ce = kInf;
    P.cB = -1;
    if (idx) {
        for (double e = 0.5; e <= std::min(40.0, p.corridor_max); e += 0.5) {
            const SegIndex::Seg* sgm = nullptr;
            double tt = 0;
            if (!idx->hit(ox + nx * e, oy + ny * e, self, 0.25, sgm, tt)) continue;
            P.ce = e;
            P.cz = sgm->za + (sgm->zb - sgm->za) * tt - p.formation_drop;
            P.cB = sgm->road;
            const double c = std::cos(st.h - sgm->h);
            P.cpar = std::abs(c) >= kParallel;
            P.canti = c < -0.7;
            break;
        }
    }
}

// Stations of one road in order along it: run-out (far end first), the road, run-out.
struct RoadPlan {
    SampledRoad* r = nullptr;
    int self = 0;
    std::vector<Stn> st;
    Box2 box;
};

void build_stations(RoadPlan& rp, const GradingParams& p) {
    SampledRoad& r = *rp.r;
    rp.st.clear();
    auto push = [&](RoadSample& s) {
        Stn t;
        t.rs = &s;
        t.x = s.x;
        t.y = s.y;
        t.h = s.h;
        t.zf = formation_at(s, p);
        t.br = s.br;
        t.tu = s.tu;
        t.hw = r.half_width;
        rp.st.push_back(t);
    };
    for (RoadSample& s : r.samples) push(s);
    double acc = 0;
    for (std::size_t i = 0; i < rp.st.size(); ++i) {
        if (i > 0) acc += std::hypot(rp.st[i].x - rp.st[i - 1].x, rp.st[i].y - rp.st[i - 1].y);
        rp.st[i].s = acc;
    }
}

// Wing sources and the wall-height envelope, then the final section of each side.
void plan_sides(RoadPlan& rp, const GradingParams& p, const GroundFn& ground) {
    (void)ground;
    std::vector<Stn>& S = rp.st;
    const int n = static_cast<int>(S.size());
    for (int side = 0; side < 2; ++side) {
        // candidates
        std::vector<Cand> C(static_cast<std::size_t>(n));
        Flags skip(static_cast<std::size_t>(n), 0);
        for (int i = 0; i < n; ++i) {
            Stn& t = S[static_cast<std::size_t>(i)];
            if (t.tu) { skip[static_cast<std::size_t>(i)] = 1; continue; }
            make_cand(t.P[side], p, t.C[side]);
            C[static_cast<std::size_t>(i)] = t.C[side];
            if (t.mode[side] != 0) skip[static_cast<std::size_t>(i)] = 1;
            // a bridge station: a side that is not clearly cut is the open (fill) side of the structure
            if (t.br && !(t.P[side].cut && t.C[side].HT >= 0.5)) { skip[static_cast<std::size_t>(i)] = 1; t.pick[side] = PStruct; }
        }
        std::vector<int> pick;
        choose_types(C, skip, pick);
        for (int i = 0; i < n; ++i)
            if (!skip[static_cast<std::size_t>(i)]) S[static_cast<std::size_t>(i)].pick[side] = pick[static_cast<std::size_t>(i)];
        // wall height requested per station, and the wing sources beside structures
        std::vector<double> hreq(static_cast<std::size_t>(n), 0.0), henv(static_cast<std::size_t>(n), 0.0);
        for (int i = 0; i < n; ++i) {
            Stn& t = S[static_cast<std::size_t>(i)];
            if (skip[static_cast<std::size_t>(i)] || t.pick[side] != PWall) continue;
            hreq[static_cast<std::size_t>(i)] = C[static_cast<std::size_t>(i)].w_h;
        }
        // the wall height dies into the bank: every wall station is a source whose height eases off along the road with a smoothstep of length 2 H / wall_end_rate
        // (its steepest part is 0.75 wall_end_rate m per m: 2 m stations sample the ramp, and a corner of more than 0.3 would be a crease)
        const double rate = std::max(0.05, p.wall_end_rate);
        auto taper = [](double H, double d, double D) {
            if (d >= D) return 0.0;
            const double x = d / D;
            return H * (1.0 - x * x * (3.0 - 2.0 * x));
        };
        auto spread = [&](std::vector<double>& env, int j, double H, double D, bool same_cut_only) {
            const bool cj = S[static_cast<std::size_t>(j)].C[side].cut;
            for (const int dir : {-1, 1})
                for (int q = j; q >= 0 && q < n; q += dir) {
                    const Stn& b = S[static_cast<std::size_t>(q)];
                    const double d = std::abs(b.s - S[static_cast<std::size_t>(j)].s);
                    if (d >= D) break;
                    if (q != j && (b.br || b.tu || (same_cut_only && b.C[side].cut != cj))) break;
                    env[static_cast<std::size_t>(q)] = std::max(env[static_cast<std::size_t>(q)], taper(H, d, D));
                }
        };
        for (int i = 0; i < n; ++i)
            if (hreq[static_cast<std::size_t>(i)] > 0) spread(henv, i, hreq[static_cast<std::size_t>(i)], 2.0 * hreq[static_cast<std::size_t>(i)] / rate, true);
        // wing walls beside a bridge / tunnel station: the full retained height at the structure, easing off along the road like any wall (2 H / wall_end_rate)
        for (int i = 0; i < n; ++i) {
            if (!(S[static_cast<std::size_t>(i)].br || S[static_cast<std::size_t>(i)].tu)) continue;
            for (const int dir : {-1, 1}) {
                const int q0 = i + dir;
                if (q0 < 0 || q0 >= n || S[static_cast<std::size_t>(q0)].br || S[static_cast<std::size_t>(q0)].tu || skip[static_cast<std::size_t>(q0)]) continue;
                const Stn& a = S[static_cast<std::size_t>(q0)];
                if (a.pick[side] == PRock || a.pick[side] == PStruct) continue;
                if (a.mec[side] > 0 && std::abs(a.mz[side] - a.zf) < kEqualLevel) continue;  // a road at the same level beside: its slope lands here and the ground between is graded flat, there is no hill for a wing to retain
                const double H = std::min(p.wall_cap, a.C[side].HT);
                if (H < kWallVisible) continue;
                const double D = 2.0 * H / rate;
                for (int q = q0; q >= 0 && q < n; q += dir) {
                    const Stn& b = S[static_cast<std::size_t>(q)];
                    if (b.br || b.tu || skip[static_cast<std::size_t>(q)] || b.C[side].cut != a.C[side].cut) break;
                    const double d = std::abs(b.s - a.s);
                    if (d >= D) break;
                    if (b.pick[side] == PRock || b.pick[side] == PStruct) break;
                    henv[static_cast<std::size_t>(q)] = std::max(henv[static_cast<std::size_t>(q)], taper(H, d, D));
                    S[static_cast<std::size_t>(q)].wing[side] = true;
                }
            }
        }
        // the shared wall beside another road tapers out along this road like any wall (a retained bench, see build_bench)
        std::vector<double> benv(static_cast<std::size_t>(n), 0.0);
        for (int i = 0; i < n; ++i)
            if (S[static_cast<std::size_t>(i)].mode[side] == 2) {
                const double H = S[static_cast<std::size_t>(i)].mz[side] - S[static_cast<std::size_t>(i)].zf;
                spread(benv, i, H, 2.0 * H / rate, false);
            }
        // build the sections
        for (int i = 0; i < n; ++i) {
            Stn& t = S[static_cast<std::size_t>(i)];
            SidePlan& out = t.rs->pl[side];
            out = SidePlan{};
            if (t.tu) continue;
            const Probe& P = t.P[side];
            out.cut = P.cut;
            if (t.mode[side] == 3) { out.type = SectionType::Supported; continue; }
            if (t.mode[side] == 1 || t.mode[side] == 2) {
                // designed ground up to the facing road: flat ramp (median / same level) or the one shared wall and its plateau
                const double ec = t.mec[side], zU = t.mz[side];
                out.cut = true;
                out.shared = t.mode[side] == 2;
                if (t.mode[side] == 1) {
                    out.type = SectionType::Median;
                    sp_add(out, 0, t.zf, 0);
                    sp_add(out, ec + 0.75, zU + (zU - t.zf) * 0.75 / std::max(ec, 0.5), 3);
                    out.e_end = out.e[out.n - 1];
                    out.daylight_e = static_cast<float>(ec);
                } else {
                    const double Tw = std::min(p.wall_thickness, std::max(ec, 1.0));
                    out.type = SectionType::WallSlope;
                    out.wall_h = static_cast<float>(zU - t.zf);
                    out.wall_top = static_cast<float>(zU);
                    out.wall_foot = static_cast<float>(t.zf);
                    out.wall_nat = true;
                    sp_add(out, 0, t.zf, 0);
                    sp_add(out, Tw - kRes, t.zf, 1);
                    sp_add(out, Tw, zU, 1);
                    sp_add(out, ec + 0.75, zU, 4);
                    out.e_end = out.e[out.n - 1];
                    out.daylight_e = static_cast<float>(ec);
                    out.height = out.wall_h;
                }
                continue;
            }
            const Cand& c = t.C[side];
            const int pk = t.pick[side];
            {   // beyond / beside the shared wall: the bench carries on while it is higher than the ground behind it
                const double hb = benv[static_cast<std::size_t>(i)];
                if (!t.br && P.cut && hb >= kWallVisible && hb > c.HT + 0.05) {
                    const Built B = build_bench(P, p, hb);
                    if (B.ok) { out = B.sp; continue; }
                }
            }
            auto fail = [&]() {  // nothing fits: Structure on a fill side, Refuse on a cut side
                out.type = P.cut ? SectionType::Refuse : SectionType::Structure;
            };
            if (t.br && pk == PStruct) { out.type = SectionType::Structure; continue; }
            if (pk == PStruct) { fail(); continue; }
            if (pk == PRock) {
                const Built B = build_rock(P, p);
                if (B.ok) out = B.sp; else fail();
                continue;
            }
            // wall height here: the requested one, or the end ramp / wing envelope beside a wall
            double h = henv[static_cast<std::size_t>(i)];
            if (pk == PWall) h = std::max(h, c.w_h);
            if (h < kWallPlan) h = 0;
            if (h > 0) {
                const double hn = std::max(0.0, (P.cut ? 1.0 : -1.0) * (P.at(p.wall_thickness) - P.zf));
                bool nat = h >= hn - 0.05;
                if (nat && hn > p.wall_max_height + 1e-9 && h <= p.wall_max_height + 1e-9) nat = false;  // a free-standing wall is never taller than wall_max_height: no snap up to the ground by a few cm
                if (nat) h = hn;
                if (h < kWallPlan) {
                    h = 0;
                } else {
                    Built B = build_soil(P, p, h, nat);
                    if (!B.ok && !nat) {  // a taller wall always daylights sooner: take the one that reaches the ground
                        h = std::min(hn, p.wall_cap);
                        B = build_soil(P, p, h, h >= hn - 0.05);
                    }
                    if (B.ok) {
                        out = B.sp;
                        out.h_raw = static_cast<float>(hreq[static_cast<std::size_t>(i)]);
                        continue;
                    }
                    h = 0;
                }
            }
            Built B = build_soil(P, p, 0, false);
            if (B.ok) { out = B.sp; out.h_raw = 0; continue; }
            if (pk == PSlope && c.r_ok) { B = build_rock(P, p); if (B.ok) { out = B.sp; continue; } }
            fail();
        }
    }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Structure classification (Auto: no slope, wall or rock face fits)
// ---------------------------------------------------------------------------------------------
namespace {

// Per station: does a side need a structure? Cut side: no slope, wall or rock face daylights (tunnel); fill side: no slope or wall does (bridge).
struct StructNeed {
    bool bridge = false, tunnel = false;
};

std::vector<StructNeed> structure_needs(const SampledRoad& r, const GroundFn& ground, const GradingParams& p) {
    const std::size_t n = r.samples.size();
    std::vector<StructNeed> out(n);
    const double hw = r.half_width;
    for (std::size_t i = 0; i < n; ++i) {
        const RoadSample& s = r.samples[i];
        Stn t;
        t.x = s.x;
        t.y = s.y;
        t.h = s.h;
        t.zf = s.z - p.formation_drop;
        t.hw = hw;
        const double dz = s.z - ground(s.x, s.y);
        bool tun = dz < -p.wall_cap, bri = dz > p.wall_cap;
        for (int side = 0; side < 2; ++side) {
            probe_side(t, side, ground, p, nullptr, -1);
            Cand c;
            make_cand(t.P[side], p, c);
            const bool fits = c.s_ok || c.w_ok || (c.cut && c.r_ok);
            if (!fits) {
                (c.cut ? tun : bri) = true;
            }
            // the depth rule of the first port stays: ground more than wall_cap above (below) the formation at the wall line is a tunnel (bridge)
            const double d0 = static_cast<double>(t.P[side].N[0]) - t.zf;
            if (d0 > p.wall_cap) tun = true;
            else if (-d0 > p.wall_cap) bri = true;
        }
        out[i].tunnel = tun;
        out[i].bridge = bri && !tun;
    }
    return out;
}

// Bridge / tunnel flags from the plan's own rule (structure_needs: no slope, wall or rock face fits, or the ground at the wall line is more than wall_cap away from the formation), then gaps closed.
void structure_flags(const SampledRoad& r, const GroundFn& ground, const GradingParams& p, Flags& br, Flags& tu) {
    const std::size_t n = r.samples.size();
    const std::vector<StructNeed> need = structure_needs(r, ground, p);
    br.assign(n, 0);
    tu.assign(n, 0);
    Flags mb(n, 0), mt(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        mb[i] = need[i].bridge;
        mt[i] = need[i].tunnel;
        br[i] = mb[i];
        tu[i] = mt[i];
    }
    close_gaps(br, kStructureGap);
    close_gaps(tu, kStructureGap);
    drop_short(tu, kStructureMinRun);
    for (std::size_t i = 0; i < n; ++i)  // smoothing may extend, never shrink below what the plan needs
        if (mt[i]) tu[i] = 1;
    for (std::size_t i = 0; i < n; ++i)
        if (br[i] && tu[i]) br[i] = 0;
}

std::vector<StructureRange> runs_of(const Flags& a, StructureKind kind) {
    std::vector<StructureRange> out;
    const int n = static_cast<int>(a.size());
    int i = 0;
    while (i < n) {
        if (!a[static_cast<std::size_t>(i)]) { ++i; continue; }
        int j = i;
        while (j + 1 < n && a[static_cast<std::size_t>(j + 1)]) ++j;
        out.push_back({i, j, kind});
        i = j + 1;
    }
    return out;
}

}  // namespace

std::vector<StructureRange> required_structures(const SampledRoad& road, const GroundFn& ground, const GradingParams& p) {
    Flags br, tu;
    structure_flags(road, ground, p, br, tu);
    std::vector<StructureRange> out = runs_of(br, StructureKind::Bridge);
    for (const StructureRange& r : runs_of(tu, StructureKind::Tunnel)) out.push_back(r);
    std::sort(out.begin(), out.end(), [](const StructureRange& a, const StructureRange& b) { return a.first < b.first; });
    return out;
}

std::vector<StructureRange> refused_stretches(const SampledRoad& road, const GroundFn& ground, const GradingParams& p) {
    // a stretch is refused when it needs a tunnel / bridge and the structure itself cannot be built: a bridge over more than twice the wall cap, a tunnel under a rock face taller than the bore
    std::vector<StructureRange> out;
    const std::size_t n = road.samples.size();
    int i = 0;
    while (i < static_cast<int>(n)) {
        const RoadSample& s = road.samples[static_cast<std::size_t>(i)];
        const double dz = s.z - ground(s.x, s.y);
        if (std::abs(dz) <= 2.5 * p.wall_cap) { ++i; continue; }
        int j = i;
        while (j + 1 < static_cast<int>(n) && std::abs(road.samples[static_cast<std::size_t>(j + 1)].z - ground(road.samples[static_cast<std::size_t>(j + 1)].x, road.samples[static_cast<std::size_t>(j + 1)].y)) > 2.5 * p.wall_cap) ++j;
        out.push_back({i, j, dz > 0 ? StructureKind::Bridge : StructureKind::Tunnel});
        i = j + 1;
    }
    return out;
}

void classify_structures(SampledRoad& road, const GroundFn& ground, const GradingParams& p, StructureMode mode) {
    std::vector<RoadSample>& S = road.samples;
    const std::size_t n = S.size();
    road.portals.clear();
    if (n == 0) return;
    Flags br, tu;
    if (mode == StructureMode::Auto) {
        structure_flags(road, ground, p, br, tu);
    } else {
        br.assign(n, 0);
        tu.assign(n, 0);
        for (std::size_t i = 0; i < n; ++i) {
            br[i] = S[i].br;
            tu[i] = S[i].tu && !S[i].br;
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        RoadSample& s = S[i];
        s.br = br[i];
        s.tu = tu[i];
        s.portal = tu[i] && (i == 0 || !tu[i - 1] || i == n - 1 || !tu[i + 1]);
        if (s.portal) road.portals.push_back(static_cast<int>(i));
    }
}

void classify_road(SampledRoad& road, const GroundFn& ground, const GradingParams& p, StructureMode mode) {
    classify_structures(road, ground, p, mode);
}

Box2 road_box(const SampledRoad& road, const GradingParams& p) {
    Box2 b{1e18, 1e18, -1e18, -1e18};
    for (const RoadSample& s : road.samples) {
        b.x0 = std::min(b.x0, s.x);
        b.x1 = std::max(b.x1, s.x);
        b.y0 = std::min(b.y0, s.y);
        b.y1 = std::max(b.y1, s.y);
    }
    const double m = road.half_width + p.corridor_max;
    return {b.x0 - m, b.y0 - m, b.x1 + m, b.y1 + m};
}

// ---------------------------------------------------------------------------------------------
// prepare_grading_roads: the plan of every road, then the ribbons
// ---------------------------------------------------------------------------------------------

std::vector<GradingRoad> prepare_grading_roads(std::vector<SampledRoad>& roads, const GroundFn& ground, const GradingParams& p) {
    std::vector<RoadPlan> plans;
    plans.reserve(roads.size());
    for (std::size_t i = 0; i < roads.size(); ++i) {
        SampledRoad& r = roads[i];
        r.refused = 0;
        r.end_len[0] = r.end_len[1] = 0;
        for (RoadSample& s : r.samples) {
            s.pl[0] = s.pl[1] = SidePlan{};
        }
        if (r.samples.size() < 2) continue;
        RoadPlan rp;
        rp.r = &r;
        rp.self = static_cast<int>(i);
        plans.push_back(std::move(rp));
    }
    // footprints of the real roads
    SegIndex idx;
    for (std::size_t i = 0; i < roads.size(); ++i) {
        const SampledRoad& r = roads[i];
        for (std::size_t k = 0; k + 1 < r.samples.size(); ++k) {
            const RoadSample &a = r.samples[k], &b = r.samples[k + 1];
            if ((a.br || a.tu) && (b.br || b.tu)) continue;
            idx.add({a.x, a.y, b.x, b.y, a.z, b.z, std::atan2(b.y - a.y, b.x - a.x), static_cast<int>(i), r.half_width, a.tu, b.tu});
        }
    }
    for (RoadPlan& rp : plans) {
        build_stations(rp, p);
        for (Stn& t : rp.st)
            for (int side = 0; side < 2; ++side) probe_side(t, side, ground, p, &idx, rp.self);
        // between roads, in plan space
        for (Stn& t : rp.st) {
            for (int side = 0; side < 2; ++side) {
                const Probe& P = t.P[side];
                if (P.cB < 0 || !P.cpar) continue;
                const SampledRoad& A = *rp.r;
                const SampledRoad& B = roads[static_cast<std::size_t>(P.cB)];
                const bool med = P.canti && A.dual && B.dual && A.type_id == B.type_id;
                const double lim = med ? std::max(A.median_gap, B.median_gap) + 3.0 : kShareGap;
                if (P.ce > lim) continue;
                const double Dz = P.cz - t.zf;
                t.mec[side] = P.ce;
                t.mz[side] = P.cz;
                if (std::abs(Dz) < kEqualLevel) {
                    if (med) t.mode[side] = 1;  // the central reservation of a dual carriageway is flat; two other roads at one level each land their slope on the other's footprint
                    else continue;
                } else if (Dz > 0 && Dz <= p.wall_cap) t.mode[side] = 2;
                else if (Dz < 0 && -Dz <= p.wall_cap) t.mode[side] = 3;
            }
        }
        plan_sides(rp, p, ground);
        for (const Stn& t : rp.st)
            for (int side = 0; side < 2; ++side)
                if (t.rs->pl[side].type == SectionType::Refuse) ++rp.r->refused;
    }
    // free ends (round 12): nothing carries on past the end plane; the earthworks wrap the end rectangle (grade_tile_into, apply_end). end_len is the reach
    // of that wrap past the plane: the larger of the sides' reach and the end batter's reach over the ground in front; no end at a structure (its abutment / portal is the end)
    for (RoadPlan& rp : plans)
        for (const int e : {0, 1}) {
            const Stn& t = e == 0 ? rp.st.front() : rp.st.back();
            rp.r->end_len[e] = 0;
            if (t.br || t.tu) continue;
            double reach = 0;
            for (int side = 0; side < 2; ++side) reach = std::max<double>(reach, t.rs->pl[side].e_end);
            double Hf = 0;
            const double nx = -std::sin(t.h), ny = std::cos(t.h);
            for (double q = -t.hw; q <= t.hw + 1e-9; q += 1.0) Hf = std::max(Hf, std::abs(ground(t.x + nx * q, t.y + ny * q) - t.zf));
            for (int side = 0; side < 2; ++side) {  // a shared platform / median strip beside the road ends at the plane too: its height over the ground sets the reach
                const SidePlan& s = t.rs->pl[side];
                if (!(s.shared || s.type == SectionType::Median) || s.n < 2) continue;
                const double sg = side == 0 ? 1.0 : -1.0;
                for (double le = 0; le <= s.e_end + 1e-9; le += 1.0) {
                    int c = 0;
                    double lvl = sp_eval(s, le, &c);
                    if (c == 1) lvl = s.wall_top;
                    Hf = std::max(Hf, std::abs(ground(t.x + nx * sg * (t.hw + le), t.y + ny * sg * (t.hw + le)) - lvl));
                }
            }
            const double front = p.verge + p.round_hinge + Hf * p.batter + 2.0 * p.round_daylight;
            rp.r->end_len[e] = std::min(p.corridor_max, std::max(reach, front) + 2.0);
        }
    // ribbons
    std::vector<GradingRoad> out;
    for (RoadPlan& rp : plans) {
        const SampledRoad& r = *rp.r;
        GradingRoad g;
        g.half_width = r.half_width;
        g.bbox = {1e18, 1e18, -1e18, -1e18};
        double reach = 0;
        for (const Stn& t : rp.st) {
            RibbonStation q;
            q.x = t.x;
            q.y = t.y;
            q.zf = t.zf;
            q.hw = t.hw;
            q.br = t.br;
            q.tu = t.tu;
            q.ngx = (ground(t.x + 1.0, t.y) - ground(t.x - 1.0, t.y)) / 2.0;
            q.ngy = (ground(t.x, t.y + 1.0) - ground(t.x, t.y - 1.0)) / 2.0;
            q.side[0] = t.rs->pl[0];
            q.side[1] = t.rs->pl[1];
            double m = t.hw + 1.0;
            for (int side = 0; side < 2; ++side) m = std::max(m, t.hw + q.side[side].e_end + 1.0);
            reach = std::max(reach, m);
            g.bbox.x0 = std::min(g.bbox.x0, t.x - m);
            g.bbox.x1 = std::max(g.bbox.x1, t.x + m);
            g.bbox.y0 = std::min(g.bbox.y0, t.y - m);
            g.bbox.y1 = std::max(g.bbox.y1, t.y + m);
            g.stations.push_back(std::move(q));
        }
        {   // ease the displacement over kEase stations either side of a soil slope / rock face switch (cut sides only; each station has one partner section)
            constexpr int kEase = 5;
            std::vector<RibbonStation>& gs = g.stations;
            const int ns = static_cast<int>(gs.size());
            auto kind = [](const SidePlan& sp) { return sp.n < 2 || sp.shared || !sp.cut ? 0 : sp.type == SectionType::Slope ? 1 : sp.type == SectionType::RockFace ? 2 : 0; };
            for (int sd = 0; sd < 2; ++sd)
                for (int i = 0; i + 1 < ns; ++i) {
                    RibbonStation &a = gs[static_cast<std::size_t>(i)], &b = gs[static_cast<std::size_t>(i + 1)];
                    const int ka = a.br || a.tu ? 0 : kind(a.side[sd]), kb = b.br || b.tu ? 0 : kind(b.side[sd]);
                    if (ka == 0 || kb == 0 || ka == kb) continue;
                    for (int dir = 0; dir < 2; ++dir) {  // dir 0: stations i, i-1, .. take the section of i + 1; dir 1: stations i + 1, i + 2, .. take that of i
                        const int src = dir == 0 ? i + 1 : i, kk = dir == 0 ? ka : kb;
                        if (kk != 1) continue;  // only the soil side eases (a mixed rock face would step more than the rock face itself)
                        for (int m = 0; m < kEase; ++m) {
                            const int j = dir == 0 ? i - m : i + 1 + m;
                            if (j < 0 || j >= ns) break;
                            RibbonStation& q = gs[static_cast<std::size_t>(j)];
                            if (q.br || q.tu || kind(q.side[sd]) != kk || q.altw[sd] > 0) break;
                            q.alt[sd] = gs[static_cast<std::size_t>(src)].side[sd];
                            q.altw[sd] = static_cast<float>(1.0 - static_cast<double>(m) / kEase);
                            reach = std::max(reach, q.hw + q.alt[sd].e_end + 1.0);
                            // the published reach of the station covers the partner section's displacement (the section polyline itself is unchanged)
                            RoadSample* rsj = rp.st[static_cast<std::size_t>(j)].rs;
                            rsj->pl[sd].e_end = std::max(rsj->pl[sd].e_end, q.alt[sd].e_end);
                        }
                    }
                }
        }
        g.reach = reach;
        for (const int e : {0, 1}) {  // the decay window of a free end (computed above for all roads together)
            const Stn& t = e == 0 ? rp.st.front() : rp.st.back();
            g.end_len[e] = r.end_len[e];
            const double m = g.end_len[e] + reach;
            if (g.end_len[e] <= 0) continue;
            g.bbox.x0 = std::min(g.bbox.x0, t.x - m);
            g.bbox.x1 = std::max(g.bbox.x1, t.x + m);
            g.bbox.y0 = std::min(g.bbox.y0, t.y - m);
            g.bbox.y1 = std::max(g.bbox.y1, t.y + m);
        }
        g.core = {1e18, 1e18, -1e18, -1e18};
        for (const RoadSample& q : r.samples) {
            g.core.x0 = std::min(g.core.x0, q.x - r.half_width);
            g.core.x1 = std::max(g.core.x1, q.x + r.half_width);
            g.core.y0 = std::min(g.core.y0, q.y - r.half_width);
            g.core.y1 = std::max(g.core.y1, q.y + r.half_width);
        }
        // portal planes: segment range they cut, plane point, unit normal pointing into the tunnel
        const std::vector<RibbonStation>& dec = g.stations;
        const int nd = static_cast<int>(dec.size());
        auto path_len = [&](int from, int to) {
            double d = 0;
            for (int q = from; q < to; ++q) d += std::hypot(dec[static_cast<std::size_t>(q + 1)].x - dec[static_cast<std::size_t>(q)].x, dec[static_cast<std::size_t>(q + 1)].y - dec[static_cast<std::size_t>(q)].y);
            return d;
        };
        const double span = g.reach + kPlaneMargin;
        for (int k = 0; k < nd; ++k) {
            const RibbonStation& a = dec[static_cast<std::size_t>(k)];
            if (!a.tu) continue;
            const double h = rp.st[static_cast<std::size_t>(k)].h;
            if (k > 0 && !dec[static_cast<std::size_t>(k - 1)].tu) {
                int k0 = k;
                while (k0 > 0 && path_len(k0, k) < span) --k0;
                g.planes.push_back({k0, k, a.x, a.y, std::cos(h), std::sin(h)});
            }
            if (k + 1 < nd && !dec[static_cast<std::size_t>(k + 1)].tu) {
                int k1 = k;
                while (k1 < nd - 1 && path_len(k, k1) < span) ++k1;
                g.planes.push_back({k, k1, a.x, a.y, -std::cos(h), -std::sin(h)});
            }
        }
        out.push_back(std::move(g));
    }
    for (std::size_t a = 0; a < out.size(); ++a)
        for (std::size_t b = 0; b < out.size(); ++b) {
            if (a == b) continue;
            const Box2 &x = out[a].bbox, &y = out[b].bbox;
            if (!(y.x1 < x.x0 || y.x0 > x.x1 || y.y1 < x.y0 || y.y0 > x.y1)) out[a].nbr.push_back(static_cast<int>(b));
        }
    return out;
}

// ---------------------------------------------------------------------------------------------
// Tiles: the raster, read from the ribbons
// ---------------------------------------------------------------------------------------------

std::vector<float> sample_natural_tile(const GroundFn& ground, const TileSpec& t) {
    std::vector<float> out(static_cast<std::size_t>(t.nx) * static_cast<std::size_t>(t.ny));
    for (int j = 0; j < t.ny; ++j)
        for (int i = 0; i < t.nx; ++i)
            out[static_cast<std::size_t>(j) * static_cast<std::size_t>(t.nx) + static_cast<std::size_t>(i)] =
                static_cast<float>(ground(t.x0 + i * t.res, t.y0 + j * t.res));
    return out;
}

std::vector<float> sample_natural_tile(const Heightfield& hf, const TileSpec& t) {
    std::vector<float> out(static_cast<std::size_t>(t.nx) * static_cast<std::size_t>(t.ny));
    for (int j = 0; j < t.ny; ++j)
        for (int i = 0; i < t.nx; ++i)
            out[static_cast<std::size_t>(j) * static_cast<std::size_t>(t.nx) + static_cast<std::size_t>(i)] =
                static_cast<float>(hf.height(t.x0 + i * t.res, t.y0 + j * t.res));
    return out;
}

void grade_tile_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const float* natural, float* out,
                     std::uint8_t* footprint) {
    GradeWorkspace ws;
    grade_tile_into(roads, p, t, natural, out, footprint, ws);
}

void grade_tile_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const float* base, float* out,
                     std::uint8_t* footprint, GradeWorkspace& ws) {
    const std::size_t N = static_cast<std::size_t>(t.nx) * static_cast<std::size_t>(t.ny);
    if (N == 0) return;
    const int nx = t.nx, ny = t.ny;
    const double res = t.res, x0 = t.x0, y0 = t.y0;
    const double rk = roll_k(p), rk_rock = roll_k_rock(p);
    ws.fp_z.assign(N, 1e9f);
    ws.cut_d.assign(N, 0.0f);
    ws.fill_d.assign(N, 0.0f);
    ws.cut_e.assign(N, 0.0f);
    ws.fill_e.assign(N, 0.0f);
    ws.kind.assign(N, 0);
    ws.rq_d.assign(N, 1e9f);
    ws.rq_k.assign(N, 0);
    ws.rq_c.assign(N, 0);
    const double tx1 = x0 + (nx - 1) * res, ty1 = y0 + (ny - 1) * res;
    std::vector<const PortalPlane*> ap;
    for (const GradingRoad& rd : roads) {
        const Box2& bb = rd.bbox;
        if (bb.x1 < x0 || bb.x0 > tx1 || bb.y1 < y0 || bb.y0 > ty1) continue;
        const std::vector<RibbonStation>& S = rd.stations;
        const int ns = static_cast<int>(S.size());
        const double R = rd.reach, R2 = R * R;
        int ri0 = nx, ri1 = -1, rj0 = ny, rj1 = -1;
        // the end planes of a free end: a texel beyond one belongs to the decay window of the end strip, not to the nearest-strip fallback of a bend
        struct EndPlane { bool on = false; double x = 0, y = 0, nx = 0, ny = 0; } eplane[2];
        if (ns >= 2) {
            if (rd.end_len[0] > 0) eplane[0] = {true, S[0].x, S[0].y, S[0].x - S[1].x, S[0].y - S[1].y};
            if (rd.end_len[1] > 0) eplane[1] = {true, S[static_cast<std::size_t>(ns - 1)].x, S[static_cast<std::size_t>(ns - 1)].y, S[static_cast<std::size_t>(ns - 1)].x - S[static_cast<std::size_t>(ns - 2)].x, S[static_cast<std::size_t>(ns - 1)].y - S[static_cast<std::size_t>(ns - 2)].y};
        }

        // The section of the strip between stations k and k + 1 at texel o: the formation under the road, the floor under a bridge deck, or the
        // section of one side (the displacement of the ground it causes, blended between the two stations). Displacements combine by the largest
        // (strips of a bend agree; of two roads the larger earthwork wins).
        // Past a free end (`ext`) the section of the end station carries on straight past the end plane: the lateral coordinate is the distance to the
        // line of the last strip, the formation continues at the road's grade, and every displacement is scaled by the decay window `wgt` (1 at the end
        // plane, 0 at end_len): the earthworks fade into the natural ground instead of stopping.
        auto add_cut = [&](std::size_t o, double d, double e, bool rock) {
            if (d > ws.cut_d[o]) { ws.cut_d[o] = static_cast<float>(d); ws.cut_e[o] = static_cast<float>(e); ws.kind[o] = static_cast<std::uint8_t>((ws.kind[o] & ~2) | (rock ? 2 : 0)); }
        };
        auto add_fill = [&](std::size_t o, double d, double e) {
            if (d > ws.fill_d[o]) { ws.fill_d[o] = static_cast<float>(d); ws.fill_e[o] = static_cast<float>(e); }
        };
        auto apply = [&](std::size_t o, int i, int j, int k) {
            const RibbonStation &A = S[static_cast<std::size_t>(k)], &B = S[static_cast<std::size_t>(k + 1)];
            const double dx = B.x - A.x, dy = B.y - A.y, L2 = dx * dx + dy * dy;
            const double rx = x0 + i * res - A.x, ry = y0 + j * res - A.y;
            const double t_raw = (rx * dx + ry * dy) / L2;
            const double tt = t_raw < 0 ? 0 : t_raw > 1 ? 1 : t_raw;  // weights of the two stations
            const double ex = rx - tt * dx, ey = ry - tt * dy, dd = std::sqrt(ex * ex + ey * ey);
            const double b = base[o];
            const double hw = A.hw + tt * (B.hw - A.hw), zf = A.zf + tt * (B.zf - A.zf);  // past a free end the formation level stays that of the end station (the sections carry on at their design levels)
            const double kk = rk, kk_rock = rk_rock;
            if (dd <= hw) {  // the formation: carriageway (road), the floor under a bridge deck, or past a free end the pad that eases into the ground
                if (A.br && B.br) {
                    // bridge-end run-out (round 14d): the shelf under the deck ends at the abutment, in the end plane; the round cap of the last strip would carry it up to hw past
                    // the plane as a face of the shelf depth (4.4 m at the s7 bridge end) standing in the open ground where nothing is built
                    if ((t_raw > 1.0 && k + 2 == ns) || (t_raw < 0.0 && k == 0)) return;
                    add_cut(o, smax(b - (zf - p.under_deck), kk), 0.0, false);
                } else if (zf < ws.fp_z[o]) {
                    ws.fp_z[o] = static_cast<float>(zf);
                }
                return;
            }
            const double e = dd - hw;
            const bool left = (dx * ry - dy * rx) > 0;
            const int sd = left ? 0 : 1;
            const SidePlan &sa = A.side[sd], &sb = B.side[sd];
            {   // the solid of a return wall (wall_runs): the band of thickness T inside the end plane where the platform stands above the ground outside it
                const RibbonStation* Ee = (k == 0 && rd.end_len[0] > 0) ? &A : (k + 2 == ns && rd.end_len[1] > 0) ? &B : nullptr;
                if (Ee) {
                    const SidePlan& se = Ee->side[sd];
                    const double al_in = (Ee == &A ? t_raw : 1.0 - t_raw) * std::sqrt(L2);
                    if (al_in <= p.wall_thickness && e > p.wall_thickness && se.shared && se.type == SectionType::WallSlope && se.wall_h >= kWallVisible && se.n >= 2 && e <= se.e_end) {
                        int c = 0;
                        double lvl = sp_eval(se, e, &c);
                        if (c == 1) lvl = se.wall_top;
                        if (lvl - b >= kWallVisible) {
                            if (lvl < ws.fp_z[o]) ws.fp_z[o] = static_cast<float>(lvl);
                            return;
                        }
                    }
                }
            }
            {   // the cap of the last strip of a road that ends at a bridge or portal: a shared platform beside it does not carry on past the end plane (nothing stands there; the facing road's own end is its limit)
                const bool past_end = (t_raw > 1.0 && k + 2 == ns && (B.br || B.tu)) || (t_raw < 0.0 && k == 0 && (A.br || A.tu));
                const SidePlan& se = t_raw > 1.0 ? sb : sa;
                if (past_end && se.shared && se.type == SectionType::WallSlope && se.wall_h >= kWallVisible) return;
            }
            const bool pa = sa.n >= 2 && e <= sa.e_end, pb = sb.n >= 2 && e <= sb.e_end;  // a section changes nothing beyond its own last point
            const bool xa = A.altw[sd] > 0 && e <= A.alt[sd].e_end, xb = B.altw[sd] > 0 && e <= B.alt[sd].e_end;
            if (!pa && !pb && !xa && !xb) return;
            // each station's section gives a displacement of the ground (zero beyond its reach); the strip between two stations blends the two displacements
            // linearly (the plan has one section per station, the ribbon is the strip between them). The nearer station decides the class (solid wall, rock).
            double cut_d = 0, fill_d = 0;
            int cls = 0;
            bool rock = false;
            double solid_v = 0, solid_h = 0;
            auto one = [&](const SidePlan& s, double w, bool nearer) {
                int c = 0;
                const double v = sp_eval(s, e, &c);
                if (nearer) cls = c;
                if (c == 1) {  // the wall's solid: ground inside it is hidden by the wall mesh
                    if (nearer) { solid_v = s.cut ? std::min(v, b) : std::max(v, b); solid_h = s.wall_h; }
                    if (s.cut) cut_d += w * smax(b - v, kk); else fill_d += w * smax(v - b, kk);
                    return;
                }
                if (c == 3) {  // designed level ground (median ramp): the ground follows the design
                    if (b > v) cut_d += w * smax(b - v, kk); else fill_d += w * smax(v - b, kk);
                    return;
                }
                const double kq = s.wall_h > 0 ? p.round_daylight / (2 * batter_above_wall(p, s.wall_h)) : kk;  // the slope above / below a wall has its own batter
                if (c == 4 || !s.cut) fill_d += w * smax(v - b, kq);
                else cut_d += w * smax(b - v, c == 2 ? kk_rock : kq);
                if (nearer && c == 2) rock = true;
            };
            if (pa && sb.n < 2 && (B.br || B.tu)) one(sa, 1.0, true);  // graded up to the abutment / portal: the station beside a structure decides the whole strip
            else if (pb && sa.n < 2 && (A.br || A.tu)) one(sb, 1.0, true);
            else {
                if (pa) one(sa, (1 - tt) * (1.0 - A.altw[sd]), tt < 0.5 && A.altw[sd] <= 0.5);
                if (xa) one(A.alt[sd], (1 - tt) * A.altw[sd], tt < 0.5 && A.altw[sd] > 0.5);
                if (pb) one(sb, tt * (1.0 - B.altw[sd]), tt >= 0.5 && B.altw[sd] <= 0.5);
                if (xb) one(B.alt[sd], tt * B.altw[sd], tt >= 0.5 && B.altw[sd] > 0.5);
            }
            if (cls == 1) {
                if (solid_v < ws.fp_z[o]) ws.fp_z[o] = static_cast<float>(solid_v);
                return;
            }
            add_cut(o, cut_d, e, rock);
            add_fill(o, fill_d, e);
        };

        // A free road end (round 12): nothing carries on past the end plane. The footprint is the rectangle of the road; the earthworks wrap it by the
        // distance to the rectangle. In front of the end (lateral position inside the road's width) the ground meets the last tarmac edge at the end batter
        // (cut: the ground rises from the formation at the batter; fill: the road ends on a headwall whose solid band the front wall run covers);
        // beside the end (corner zone) the nearer side's own section wraps round the corner by the radial distance, its wall (if any) ends at the plane.
        auto returns_here = [&](const RibbonStation& E) {
            for (const SidePlan& sp : E.side)
                if (sp.shared && sp.type == SectionType::WallSlope && sp.n >= 2 && sp.wall_h >= kWallVisible) return true;
            return false;
        };
        auto apply_end = [&](std::size_t o, int i, int j, int k, bool back) {
            const RibbonStation &A = S[static_cast<std::size_t>(k)], &B = S[static_cast<std::size_t>(k + 1)];
            const RibbonStation& E = back ? B : A;
            const double dx = B.x - A.x, dy = B.y - A.y, L = std::sqrt(dx * dx + dy * dy), rx_ = dx / L, ry_ = dy / L;
            const double px = x0 + i * res - E.x, py = y0 + j * res - E.y;
            const double a = (back ? 1.0 : -1.0) * (px * rx_ + py * ry_), q = -px * ry_ + py * rx_, aq = std::abs(q);
            const double b = base[o], zf = E.zf, hw = E.hw, kk = rk;
            // the roll-over of an end slope into the natural ground: a slope break of size |grad(ground - design)| rolled over a height window k has curvature |grad|^2 / (2 k)
            // across the plan, so k grows with the square of that gradient (the crease limit); the design falls / rises at 1 : batter outward
            const double ox_ = (back ? 1.0 : -1.0) * rx_, oy_ = (back ? 1.0 : -1.0) * ry_;
            const double dn_a = E.ngx * ox_ + E.ngy * oy_, gdd = E.ngx * E.ngx + E.ngy * E.ngy + 2.0 * std::abs(dn_a) / p.batter + 1.0 / (p.batter * p.batter);
            const double kfront = std::max(p.round_daylight / (2 * p.batter), kCreaseK * gdd);
            const double kroc = 1.0 / p.rock_cut_batter, krock_end = std::max(rk_rock, kCreaseK * (E.ngx * E.ngx + E.ngy * E.ngy + 2.0 * std::abs(dn_a) * kroc + kroc * kroc));
            // one side section read at lateral e with weight w (the same reading as a strip of the road)
            const double mixa = aq <= hw ? 1.0 : std::clamp(a / (2.0 * p.round_daylight), 0.0, 1.0);  // the end roll-overs grow from the strip's own at the plane (continuity) to the full size
            auto sect = [&](const SidePlan& s, double e, double w) {
                // the natural ground at the corner is not the one the plan met at the end station, so the section is not rolled over into it at its last point: the last segment
                // carries on (extrapolated) and its displacement fades out over a length that keeps the fade inside the crease limit (curvature 6 D / F^2)
                if (e > s.e_end) {
                    if (s.wall_nat) return;  // a wall that reaches the natural ground regrades nothing beyond it
                    const double dend = std::abs(sp_eval(s, s.e_end) - b), F = std::max(2.0 * p.round_daylight, std::sqrt(10.0 * dend));
                    const double u = (e - s.e_end) / F;
                    if (u >= 1.0) return;
                    w *= 1.0 - u * u * (3.0 - 2.0 * u);
                }
                int c = 0;
                const double v = sp_eval(s, e, &c);
                if (c == 1) {  // the wall's solid; the wall run across / round the end carries the mesh
                    if (w >= 0.5) {
                        const double sv = s.cut ? std::min(v, b) : std::max(v, b);
                        if (sv < ws.fp_z[o]) ws.fp_z[o] = static_cast<float>(sv);
                    }
                    return;
                }
                if (c == 3) {
                    if (b > v) add_cut(o, w * smax(b - v, kk), e, false); else add_fill(o, w * smax(v - b, kk), e);
                    return;
                }
                const double kq = s.wall_h > 0 ? p.round_daylight / (2 * batter_above_wall(p, s.wall_h)) : kk + (kfront - kk) * mixa;
                if (c == 4 || !s.cut) add_fill(o, w * smax(v - b, kq), e);
                else add_cut(o, w * smax(b - v, c == 2 ? rk_rock + (krock_end - rk_rock) * mixa : kq), e, c == 2);
            };
            // the plain verge-and-batter design at lateral e: cut (rising from the formation) and fill (falling), weighted by which side of the formation the ground is on,
            // so there is no jump where the ground crosses the formation level
            auto plain_at = [&](double e, double w, double lvl) {
                const double bt = p.batter, kb = kk + (kfront - kk) * mixa, hv = hinge(std::max(0.0, e - p.verge), p.round_hinge) / bt;
                const double wc = cut_weight(b - lvl);
                if (wc > 0) add_cut(o, w * wc * smax(b - (lvl + hv), kb), e, false);
                if (wc < 1) add_fill(o, w * (1.0 - wc) * smax((lvl - hv) - b, kb), e);
            };
            auto usable = [](const SidePlan& s) { return s.n >= 2 && !s.shared && (s.type == SectionType::Slope || s.type == SectionType::WallSlope || s.type == SectionType::RockFace); };
            if (aq <= hw) {
                // in front of the end: the end continues the WALL of the cut section (where the ground is above the formation) and of the fill section (below it) of the road's
                // sides, a plain verge-and-batter otherwise (a toe ditch or a rock face stops at the end plane)
                const double wc = cut_weight(b - zf);
                const SidePlan* cs = end_section(E.side[0], E.side[1], true);
                const SidePlan* fs = end_section(E.side[0], E.side[1], false);
                const bool cw = cs && (cs->type == SectionType::WallSlope || cs->type == SectionType::RockFace), fw = fs && fs->type == SectionType::WallSlope;
                // an end with a return wall (a shared wall beside it): the corner has no batter to wrap, so the cut in front of the end is held by a headwall across the end plane (wall_runs), its solid band outward
                const bool ret = returns_here(E);
                if (cw && wc > 0) sect(*cs, a, wc);
                if (fw && wc < 1) sect(*fs, a, 1.0 - wc);
                if (!cw || !fw) {  // the plain design for the kind that has no wall
                    const double bt = p.batter, kb = kk + (kfront - kk) * mixa, hv = hinge(std::max(0.0, a - p.verge), p.round_hinge) / bt;
                    if (!cw && wc > 0) {
                        if (ret) {  // natural ground in front: where it stands more than kWallVisible above the formation the headwall (its solid band outward) holds it, below that the step is a kerb
                            if (b - zf >= kWallVisible && a <= p.wall_thickness && static_cast<float>(b) < ws.fp_z[o]) ws.fp_z[o] = static_cast<float>(b);
                        } else add_cut(o, wc * smax(b - (zf + hv), kb), a, false);
                    }
                    if (!fw && wc < 1) add_fill(o, (1.0 - wc) * smax((zf - hv) - b, kb), a);
                }
                return;
            }
            const SidePlan& s = E.side[q > 0 ? 0 : 1];
            const double ec = std::hypot(a, aq - hw);
            if (usable(s)) {
                // a rock face at the corner carries on the front's cut weight (the cut design where the ground is above the formation, the plain fill design below it): the
                // front zone (aq <= hw) weights it, and a full-weight face beside a part-weight one is a 1 m step along the line aq = hw (over_height_cliff at (-3.0, 5.25))
                if (s.cut && s.type == SectionType::RockFace) {
                    const double wcc = cut_weight(b - zf);
                    const double hvc = hinge(std::max(0.0, ec - p.verge), p.round_hinge) / p.batter, kbc = kk + (kfront - kk) * mixa;
                    sect(s, ec, wcc);
                    if (wcc < 1) add_fill(o, (1.0 - wcc) * smax((zf - hvc) - b, kbc), ec);
                } else sect(s, ec, 1.0);
            }
            else if (s.shared && s.type == SectionType::WallSlope && s.wall_h >= kWallVisible) { /* the platform is retained by the return wall in the plane (wall_runs): the ground past the plane is natural */ }
            else if (s.shared || s.type == SectionType::Median) {  // a median / the shared platform: the facing road's end carries on at the level of the strip between the two roads; it ends at the plane at the end batter
                const double el = aq - hw;
                if (el <= s.e_end && s.n >= 2) {
                    int c = 0;
                    double lvl = sp_eval(s, el, &c);
                    if (c == 1) lvl = s.wall_top;
                    plain_at(a, 1.0, lvl);
                }
            } else if (s.type != SectionType::Supported) plain_at(ec, 1.0, zf);
            else {  // a supported side is held by the neighbouring road: the end slope of the front fades out sideways over a short distance (no fin where it stops), nothing wraps
                const double Fd = std::max(2.0 * p.round_daylight, std::sqrt(10.0 * std::abs(zf - b))), u = std::clamp((aq - hw) / Fd, 0.0, 1.0), w = 1.0 - u * u * (3.0 - 2.0 * u);  // fade length: the crease limit (curvature 6 D / F^2)
                if (w > 0) plain_at(a, w, zf);
            }
        };

        // pass 1: every strip whose own span contains the texel's projection applies (inside a bend several strips do: the largest displacement wins, so the ground has no
        // jump where the nearest strip changes); the nearest strip of all is remembered for the texels no strip spans (outside a bend). Past a free end the end strip
        // applies under the decay window.
        for (int k = 0; k + 1 < ns; ++k) {
            const RibbonStation &A = S[static_cast<std::size_t>(k)], &B = S[static_cast<std::size_t>(k + 1)];
            if (A.tu && B.tu) continue;  // bored: not graded
            const double dx = B.x - A.x, dy = B.y - A.y, L2 = dx * dx + dy * dy;
            if (L2 < 1e-12) continue;
            const double endf = k == 0 ? rd.end_len[0] : 0.0, endb = k == ns - 2 ? rd.end_len[1] : 0.0;
            const double Rb = R + std::max(endf, endb);
            const int i0 = std::max(0, static_cast<int>(std::floor((std::min(A.x, B.x) - Rb - x0) / res)));
            const int i1 = std::min(nx - 1, static_cast<int>(std::ceil((std::max(A.x, B.x) + Rb - x0) / res)));
            const int j0 = std::max(0, static_cast<int>(std::floor((std::min(A.y, B.y) - Rb - y0) / res)));
            const int j1 = std::min(ny - 1, static_cast<int>(std::ceil((std::max(A.y, B.y) + Rb - y0) / res)));
            if (i0 > i1 || j0 > j1) continue;
            ri0 = std::min(ri0, i0); ri1 = std::max(ri1, i1); rj0 = std::min(rj0, j0); rj1 = std::max(rj1, j1);
            ap.clear();
            for (const PortalPlane& pl : rd.planes)
                if (k >= pl.k0 && k < pl.k1) ap.push_back(&pl);
            const double sq = std::sqrt(L2);
            const double t_hi = 1 + kPlaneOver / sq, t_lo = -kPlaneOver / sq;
            for (int j = j0; j <= j1; ++j) {
                const double ry = y0 + j * res - A.y;
                for (int i = i0; i <= i1; ++i) {
                    const double rx = x0 + i * res - A.x;
                    if (!ap.empty()) {  // past a tunnel portal plane: natural ground (the headwall hides the one-texel step)
                        const double px = rx + A.x, py = ry + A.y;
                        bool beyond = false;
                        for (const PortalPlane* pl : ap)
                            if ((px - pl->x) * pl->nx + (py - pl->y) * pl->ny > kPlaneOver) { beyond = true; break; }
                        if (beyond) continue;
                    }
                    const double t_raw = (rx * dx + ry * dy) / L2;
                    if ((B.tu && !A.tu && t_raw > t_hi) || (A.tu && !B.tu && t_raw < t_lo)) continue;
                    const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(i);
                    if (t_raw >= 0 && t_raw <= 1) {
                        const double ex = rx - t_raw * dx, ey = ry - t_raw * dy;
                        if (ex * ex + ey * ey > R2) continue;
                        ws.rq_c[o] = 1;
                        apply(o, i, j, k);
                        continue;
                    }
                    const double len = t_raw > 1 ? endb : endf;
                    if (len > 0) {  // past a free end
                        const double a = (t_raw > 1 ? t_raw - 1 : -t_raw) * sq;
                        if (a >= len) continue;
                        const double ex = rx - t_raw * dx, ey = ry - t_raw * dy;
                        if (ex * ex + ey * ey > R2) continue;
                        ws.rq_c[o] = 1;
                        apply_end(o, i, j, k, t_raw > 1);
                        continue;
                    }
                    const double tt = t_raw < 0 ? 0 : 1;
                    const double ex = rx - tt * dx, ey = ry - tt * dy, d2 = ex * ex + ey * ey;
                    if (d2 > R2) continue;
                    const float dd = static_cast<float>(std::sqrt(d2));
                    if (dd < ws.rq_d[o]) { ws.rq_d[o] = dd; ws.rq_k[o] = k; }
                }
            }
        }
        // pass 2: the texels no strip spans take the nearest strip (its end station's section)
        for (int j = rj0; j <= rj1; ++j)
            for (int i = ri0; i <= ri1; ++i) {
                const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(i);
                if (ws.rq_d[o] < 1e8f && !ws.rq_c[o]) {
                    // a texel beyond a free end plane belongs to the end wrap, not to the nearest-strip fallback of a bend
                    bool beyond = false;
                    for (int e = 0; e < 2; ++e) {
                        const EndPlane& ep = eplane[e];
                        if (!ep.on) continue;
                        const double nl = std::hypot(ep.nx, ep.ny), a = ((x0 + i * res - ep.x) * ep.nx + (y0 + j * res - ep.y) * ep.ny) / nl;
                        if (a > 0) beyond = true;
                    }
                    if (!beyond) apply(o, i, j, ws.rq_k[o]);
                }
                ws.rq_d[o] = 1e9f;  // reset for the next road
                ws.rq_c[o] = 0;
            }
    }
    for (std::size_t o = 0; o < N; ++o) {
        double g = base[o];
        bool fp = false;
        if (ws.fp_z[o] < 1e8f) {
            g = ws.fp_z[o];
            fp = true;
        } else {
            const double dc = ws.cut_d[o], df = ws.fill_d[o];
            if (dc > 0 && df > 0) {  // a cut and a fill of two roads meet: blend their displacements, each weighted by its size over its distance to its own road
                const double wc = dc / (static_cast<double>(ws.cut_e[o]) + 1), wf = df / (static_cast<double>(ws.fill_e[o]) + 1);
                g += (df * wf - dc * wc) / (wc + wf);
            } else if (dc > 0) {
                g -= dc;
            } else if (df > 0) {
                g += df;
            }
        }
        out[o] = static_cast<float>(g);
        if (footprint) footprint[o] = fp ? 1 : ((ws.kind[o] & 2) && ws.cut_d[o] > 0.05f && g < base[o] - 0.05 ? 2 : 0);
    }
}

GradedTile grade_tile(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const std::vector<float>& natural) {
    GradedTile g;
    const std::size_t N = static_cast<std::size_t>(t.nx) * static_cast<std::size_t>(t.ny);
    g.height.assign(N, 0.0f);
    g.footprint.assign(N, 0);
    if (natural.size() < N) return g;
    grade_tile_into(roads, p, t, natural.data(), g.height.data(), g.footprint.data());
    return g;
}

void grade_tile_smooth_into(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const GroundFn& natural, float* out,
                            std::uint8_t* footprint, GradeWorkspace& ws) {
    const std::vector<float> nat = sample_natural_tile(natural, t);
    grade_tile_into(roads, p, t, nat.data(), out, footprint, ws);
}

GradedTile grade_tile_smooth(const std::vector<GradingRoad>& roads, const GradingParams& p, const TileSpec& t, const GroundFn& natural) {
    GradedTile g;
    const std::size_t N = static_cast<std::size_t>(t.nx) * static_cast<std::size_t>(t.ny);
    g.height.assign(N, 0.0f);
    g.footprint.assign(N, 0);
    GradeWorkspace ws;
    grade_tile_smooth_into(roads, p, t, natural, g.height.data(), g.footprint.data(), ws);
    return g;
}

// ---------------------------------------------------------------------------------------------
// Wall runs and rock runs, read from the plan
// ---------------------------------------------------------------------------------------------

std::vector<WallRun> wall_runs(const SampledRoad& road, const GroundFn& ground, const GradingParams& p) {
    const std::vector<RoadSample>& S = road.samples;
    const int n = static_cast<int>(S.size());
    std::vector<WallRun> runs;
    for (const char side : {'L', 'R'}) {
        const int sd = side == 'L' ? 0 : 1;
        const double sg = side == 'L' ? 1.0 : -1.0;
        auto w_flag = [&](int i) {
            if (i < 0 || i >= n) return false;
            const RoadSample& q = S[static_cast<std::size_t>(i)];
            const SidePlan& pl = q.pl[sd];
            return !q.tu && (!q.br || pl.cut) && pl.type == SectionType::WallSlope && pl.wall_h >= kWallVisible;  // a cut wall runs on along a deck: it holds the hill beside a half-viaduct
        };
        auto plain = [&](int i) {  // a station where a wall run may taper to nothing (not a structure, not off the ends)
            if (i < 0 || i >= n) return false;
            const RoadSample& q = S[static_cast<std::size_t>(i)];
            return !q.br && !q.tu && q.pl[sd].type != SectionType::RockFace;  // a wall butts into a rock face (photo 04) instead of tapering
        };
        // the top of a fill wall: a kerb-high edge for a low wall, the parapet (region data: wall_parapet) from drop_barrier_h of retained height up
        auto fill_top = [&](double zf, double h) {
            const double f = p.drop_barrier_h > 1e-9 ? std::min(1.0, h / p.drop_barrier_h) : 1.0;
            return zf + 0.3 + f * (p.wall_parapet - 0.3);
        };
        // the wall point of station i; zero: the tapered end of a run (height 0 at the next / previous station: the wall dies into the bank)
        auto make_pt = [&](int i, int ref, bool zero, bool& cut_out, bool& shared_out, bool& over_out) {
            const RoadSample& s = S[static_cast<std::size_t>(i)];
            const SidePlan& pl = S[static_cast<std::size_t>(ref)].pl[sd];
            const double hw = road.half_width;
            const double nx = -std::sin(s.h) * sg, ny = std::cos(s.h) * sg, zf = s.z - p.formation_drop;
            const bool cut = pl.cut;
            double h = zero ? 0.0 : pl.wall_h;
            if (s.tu && !zero && !pl.shared) {  // the portal's headwall: the wall carries the full retained height up to the ground at the portal plane
                const double hn = cut ? ground(s.x + nx * (hw + p.wall_thickness), s.y + ny * (hw + p.wall_thickness)) - zf : zf - ground(s.x + nx * (hw + p.wall_thickness), s.y + ny * (hw + p.wall_thickness));
                h = std::max(h, std::min(std::max(0.0, hn) + 0.2, p.wall_cap));
            }
            WallPoint wp;
            wp.x = s.x + nx * hw;
            wp.y = s.y + ny * hw;
            wp.h = s.h;
            wp.nat = pl.wall_nat || zero;
            if (cut) {
                wp.zTop = zf + h;
                wp.zBot = zf;
                wp.top = zf + h + 0.4 + std::max(0.0, 0.5 - h);
            } else {
                wp.zTop = zf;
                wp.zBot = zf - h;
                wp.top = fill_top(zf, h);
            }
            if (pl.shared && !zero) {
                wp.zTop = pl.wall_top;
                wp.zBot = pl.wall_foot;
                wp.top = pl.wall_top + (p.drop_barrier_h > 0 && pl.wall_h >= p.drop_barrier_h ? p.wall_parapet : 0.4);  // the upper road's edge above a drop: parapet
            }
            cut_out = cut;
            shared_out = pl.shared;
            over_out = h > p.wall_max_height + 1e-6;
            return wp;
        };
        int cur = -1, last_ref = -1;
        for (int i = 0; i < n; ++i) {
            const RoadSample& s = S[static_cast<std::size_t>(i)];
            int ref = -1;
            if (w_flag(i)) ref = i;
            else if (s.tu && s.portal && w_flag(i - 1)) ref = i - 1;  // a portal station joins the wall run beside it
            else if (s.tu && s.portal && w_flag(i + 1)) ref = i + 1;
            if (ref < 0) {
                if (cur >= 0 && plain(i)) {  // the run ends: one more point at this station with height 0
                    bool c, sh, ov;
                    runs[static_cast<std::size_t>(cur)].pts.push_back(make_pt(i, last_ref, true, c, sh, ov));
                }
                cur = -1;
                continue;
            }
            bool cut, shared, over;
            const WallPoint wp = make_pt(i, ref, false, cut, shared, over);
            if (cur < 0 || runs[static_cast<std::size_t>(cur)].cut != cut || runs[static_cast<std::size_t>(cur)].shared != shared) {
                WallRun r;
                r.side = side;
                r.cut = cut;
                r.lo = 0;
                r.hi = p.wall_thickness;
                r.shared = shared;
                if (plain(i - 1) && !w_flag(i - 1)) {  // the run starts: a point at the previous station with height 0
                    bool c, sh, ov;
                    r.pts.push_back(make_pt(i - 1, ref, true, c, sh, ov));
                }
                runs.push_back(std::move(r));
                cur = static_cast<int>(runs.size()) - 1;
            }
            runs[static_cast<std::size_t>(cur)].over = runs[static_cast<std::size_t>(cur)].over || over;
            runs[static_cast<std::size_t>(cur)].pts.push_back(wp);
            last_ref = ref;
        }
    }
    // The portal wings (decision 1, 24 Oct): a tunnel portal that meets a cut face of any type (soil slope, wall and slope, rock face) gets a headwall wing across the portal
    // plane from the stub's outer face (lateral hw + wall_thickness, built by the structure mesh) out to where the cut daylights: the hill over the tunnel stands behind it
    // (its top is the natural ground directly behind the wall, so the top never stands above the retained ground; coping and parapet come with the wall mesh), the open cutting
    // is in front. The wing's height at lateral e is the natural ground less the design level of the neighbouring open station's section; a run closes where it falls below
    // kWallVisible. Where the ground behind is lower than the portal crown the structure mesh's own headwall (crown + margin) is the higher one: this wing never is.
    for (int i = 0; i < n; ++i) {
        const RoadSample& Pt = S[static_cast<std::size_t>(i)];
        if (!(Pt.tu && Pt.portal)) continue;
        const int j = (i > 0 && !S[static_cast<std::size_t>(i - 1)].tu) ? i - 1 : (i + 1 < n && !S[static_cast<std::size_t>(i + 1)].tu) ? i + 1 : -1;
        if (j < 0) continue;
        const RoadSample& O = S[static_cast<std::size_t>(j)];
        const double hw = road.half_width, T = p.wall_thickness;
        double ox = Pt.x - O.x, oy = Pt.y - O.y;  // from the open side towards the bore: behind the headwall
        const double ol = std::hypot(ox, oy);
        if (ol < 1e-9) continue;
        ox /= ol;
        oy /= ol;
        const double nlx = -std::sin(Pt.h), nly = std::cos(Pt.h);  // left of the road
        const double hdx = oy, hdy = -ox;                           // the wing's heading (its left normal is the outward direction (ox, oy))
        const double ord = nlx * hdx + nly * hdy > 0 ? 1.0 : -1.0;  // points follow the wing's heading: increasing lateral q when the heading runs left
        for (int sd = 0; sd < 2; ++sd) {
            const SidePlan& nb = O.pl[sd];
            if (nb.n < 2 || !nb.cut || nb.shared) continue;
            if (!nb.wall_nat && nb.e_end - nb.daylight_e < 1e-3) continue;  // a section that lands on a neighbouring road's footprint has that road's earthworks to meet at the plane: no wing there
            if (nb.type != SectionType::Slope && nb.type != SectionType::WallSlope && nb.type != SectionType::RockFace) continue;
            const double sg = sd == 0 ? 1.0 : -1.0;
            std::vector<WallPoint> pts;
            auto point = [&](double e, double top, double bot) {
                const double q = sg * (hw + e);
                WallPoint wp;
                wp.x = Pt.x + nlx * q;
                wp.y = Pt.y + nly * q;
                wp.h = std::atan2(-ox, oy);
                wp.nat = true;
                wp.zTop = top;
                wp.zBot = bot;
                wp.top = top + p.wall_parapet;  // the retained ground directly behind the wing plus the parapet (region data wall_parapet, photos 94 and 97: a solid parapet of 1 m)
                return wp;
            };
            bool open = false;
            for (double e = T; e <= nb.e_end + 1e-9; e += 1.0) {
                int c = 0;
                const double front = sp_eval(nb, e, &c);
                const double q = sg * (hw + e);
                const double gx = Pt.x + nlx * q, gy = Pt.y + nly * q;
                double top = ground(gx, gy);  // the retained ground behind the wall: the highest natural ground across its band (the hill rises behind a portal)
                for (const double d : {0.5 * T, T}) top = std::max(top, ground(gx + ox * d, gy + oy * d));
                const double h = std::min(top - front, p.wall_cap);
                if (h >= kWallVisible) {
                    pts.push_back(point(e, top, top - h));
                    open = true;
                } else if (open) {
                    pts.push_back(point(e, top, top));  // closes: retained height 0 at the first point past the daylight; its top is the ground behind plus the same parapet
                    break;
                }
            }
            if (pts.size() >= 2) {
                if (ord * sg < 0) std::reverse(pts.begin(), pts.end());
                WallRun r;
                r.side = 'L';
                r.cut = true;
                r.portal = true;
                r.lo = 0;
                r.hi = T;
                for (const WallPoint& w : pts) r.over = r.over || (w.zTop - w.zBot) > p.wall_max_height + 1e-6;
                r.pts = std::move(pts);
                runs.push_back(std::move(r));
            }
        }
    }
    // The headwall of a free end (round 12): the end continues the wall of the cut / fill section beside it across the end plane (a wall across the end, its solid band
    // the front texels of grade_tile_into), where the ground there is above / below the formation by at least kWallVisible. It reaches round the corner only where the side
    // beside it is the same kind of wall.
    for (const int e : {0, 1}) {
        if (road.end_len[e] <= 0 || n < 2) continue;
        const RoadSample& E = S[static_cast<std::size_t>(e == 0 ? 0 : n - 1)];
        if (E.br || E.tu) continue;
        const double hw = road.half_width, zf = E.z - p.formation_drop, T = p.wall_thickness;
        const double ox = std::cos(E.h) * (e == 0 ? -1.0 : 1.0), oy = std::sin(E.h) * (e == 0 ? -1.0 : 1.0);  // outward from the end plane
        const double nxr = -std::sin(E.h), nyr = std::cos(E.h);                                               // left of the road
        for (const bool cut : {false, true}) {
            const SidePlan* sec = end_section(E.pl[0], E.pl[1], cut);
            double hcap = sec && sec->type == SectionType::WallSlope && sec->wall_h >= kWallVisible ? static_cast<double>(sec->wall_h) : 0.0;
            if (hcap <= 0 && cut)  // an end with a return wall (below): the cut in front of the end is held by a headwall across the plane, up to the free-standing limit, the corner has no batter to wrap
                for (const SidePlan& sp : E.pl)
                    if (sp.shared && sp.type == SectionType::WallSlope && sp.n >= 2 && sp.wall_h >= kWallVisible) hcap = p.wall_max_height;
            if (hcap <= 0) continue;
            auto beside = [&](const SidePlan& s) { return s.type == SectionType::WallSlope && s.cut == cut && s.wall_h >= kWallVisible && !s.shared ? T : 0.0; };
            const double lat_l = hw + beside(E.pl[0]), lat_r = hw + beside(E.pl[1]);
            auto height_at = [&](double q) {  // retained height across the end at lateral q
                const double gx = E.x + nxr * q, gy = E.y + nyr * q;
                if (!cut) return std::min<double>(hcap, zf - ground(gx, gy));
                return std::min<double>(hcap, ground(gx + ox * T, gy + oy * T) - zf);
            };
            auto point = [&](double q, double h) {
                WallPoint wp;
                wp.x = E.x + nxr * q;
                wp.y = E.y + nyr * q;
                wp.h = std::atan2(-ox, oy);  // the wall's outward normal (left of its heading) points away from the road
                wp.nat = true;
                if (cut) {
                    wp.zTop = zf + h;
                    wp.zBot = zf;
                    wp.top = zf + h + 0.4 + std::max(0.0, 0.5 - h);
                } else {
                    const double f = p.drop_barrier_h > 1e-9 ? std::min(1.0, h / p.drop_barrier_h) : 1.0;
                    wp.zTop = zf;
                    wp.zBot = zf - h;
                    wp.top = zf + 0.3 + f * (p.wall_parapet - 0.3);
                }
                return wp;
            };
            const double step = 1.0;
            WallRun run;
            auto fresh = [&]() { run = WallRun{}; run.side = 'L'; run.cut = cut; run.lo = 0; run.hi = T; };
            auto flush = [&]() {
                if (run.pts.size() >= 2) {
                    if (e == 1) std::reverse(run.pts.begin(), run.pts.end());  // points follow the wall's heading: left-of-road increasing at the first end, decreasing at the last
                    runs.push_back(run);
                }
                fresh();
            };
            fresh();
            for (double q = -lat_r; q <= lat_l + 1e-9; q += step) {
                const double h = height_at(q);
                if (h >= kWallVisible) {
                    if (run.pts.empty() && q - step >= -lat_r - 1e-9) run.pts.push_back(point(q - step, 0.0));  // the run starts: height 0 one step back
                    run.pts.push_back(point(q, h));
                    run.over = run.over || h > p.wall_max_height + 1e-6;
                } else if (!run.pts.empty()) {
                    run.pts.push_back(point(q, 0.0));
                    flush();
                }
            }
            flush();
        }
    }
    // The RETURN WALL of a shared wall at a free end (owner decision A, 23 Oct): the platform between the two roads stands up to its retained height over the lower
    // road's end ground, and a splay or rake cannot lose that height inside the end plane. The wall turns 90 degrees and runs along the end plane, into the higher
    // ground, its top following the platform's finished level (the shared side's section) down until the retained height is below kWallVisible. It lies in the plane:
    // its points are a micrometre inside it (nothing stands past the plane), its band of thickness T lies inward, where the platform is. A shared wall that is already
    // below kWallVisible at the end needs none: the end batter (grade_tile_into) resolves it.
    for (const int e : {0, 1}) {
        if (road.end_len[e] <= 0 || n < 2) continue;
        const RoadSample& E = S[static_cast<std::size_t>(e == 0 ? 0 : n - 1)];
        if (E.br || E.tu) continue;
        const double hw = road.half_width, T = p.wall_thickness;
        const double ox = std::cos(E.h) * (e == 0 ? -1.0 : 1.0), oy = std::sin(E.h) * (e == 0 ? -1.0 : 1.0);
        const double nxr = -std::sin(E.h), nyr = std::cos(E.h);
        for (int sd = 0; sd < 2; ++sd) {
            const SidePlan& s = E.pl[sd];
            if (!s.shared || s.type != SectionType::WallSlope || s.n < 2 || s.wall_h < kWallVisible) continue;
            const double sg = sd == 0 ? 1.0 : -1.0;
            WallRun run;
            run.side = 'L';  // the frame of the run: heading chosen so that the offset direction (-sin h, cos h) is inward, away from the end plane's outer side
            run.cut = true;
            run.shared = true;
            run.lo = 0;
            run.hi = T;
            const double hh = std::atan2(ox, -oy), eps = 1e-6;
            for (double q = 0; q <= s.e_end + 1e-9; q += 0.5) {
                int c = 0;
                double lvl = sp_eval(s, q, &c);
                if (c == 1) lvl = s.wall_top;
                const double lam = hw + q;
                const double px = E.x + nxr * sg * lam - ox * eps, py = E.y + nyr * sg * lam - oy * eps;
                const double nat = ground(E.x + nxr * sg * lam, E.y + nyr * sg * lam);
                const double h = lvl - nat;
                WallPoint wp;
                wp.x = px;
                wp.y = py;
                wp.h = hh;
                wp.nat = true;
                wp.zTop = lvl;
                wp.zBot = std::min(nat, lvl);
                wp.top = lvl + 0.4 + std::max(0.0, 0.5 - h);
                if (h < kWallVisible) {  // the last point: the low remains of the wall, the ground there is the platform's toe
                    if (!run.pts.empty()) run.pts.push_back(wp);
                    break;
                }
                run.pts.push_back(wp);
            }
            if (run.pts.size() >= 2) runs.push_back(run);
        }
    }
    return runs;
}

std::vector<SurfaceRun> surface_runs(const SampledRoad& road) {
    std::vector<SurfaceRun> out;
    const std::vector<RoadSample>& S = road.samples;
    const int n = static_cast<int>(S.size());
    for (const char side : {'L', 'R'}) {
        const int sd = side == 'L' ? 0 : 1;
        int i = 0;
        while (i < n) {
            if (S[static_cast<std::size_t>(i)].pl[sd].type != SectionType::RockFace) { ++i; continue; }
            int j = i;
            while (j + 1 < n && S[static_cast<std::size_t>(j + 1)].pl[sd].type == SectionType::RockFace) ++j;
            SurfaceRun r;
            r.side = side;
            r.first = i;
            r.last = j;
            out.push_back(r);
            i = j + 1;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------------------------
// Tunnels
// ---------------------------------------------------------------------------------------------

TunnelProfile tunnel_profile(double half_width, const GradingParams& p) {
    TunnelProfile t;
    t.W = half_width;
    t.rise = p.tunnel.rise_k * half_width;
    t.Hs = p.tunnel.clear_height;
    t.R = (half_width * half_width + t.rise * t.rise) / (2 * t.rise);
    t.Hc = t.Hs + t.rise;
    t.zc = t.Hs + t.rise - t.R;
    return t;
}

double tunnel_roof(const TunnelProfile& prof, double q, double off) {
    return prof.zc + std::sqrt(std::max((prof.R + off) * (prof.R + off) - q * q, 0.0));
}

std::vector<StructureRange> tunnel_runs(const SampledRoad& road) {
    const std::vector<RoadSample>& S = road.samples;
    const int n = static_cast<int>(S.size());
    std::vector<StructureRange> out;
    int i = 0;
    while (i < n) {
        if (!S[static_cast<std::size_t>(i)].tu) { ++i; continue; }
        int j = i;
        while (j + 1 < n && S[static_cast<std::size_t>(j + 1)].tu) ++j;
        if (j > i) out.push_back({i, j, StructureKind::Tunnel});
        i = j + 1;
    }
    return out;
}

std::vector<TunnelVolume> tunnel_volumes(const std::vector<SampledRoad>& roads, const GradingParams& p) {
    std::vector<TunnelVolume> out;
    for (std::size_t ri = 0; ri < roads.size(); ++ri) {
        const SampledRoad& r = roads[ri];
        if (r.samples.size() < 2) continue;
        const TunnelProfile prof = tunnel_profile(r.half_width, p);
        for (const StructureRange& run : tunnel_runs(r)) {
            TunnelVolume v;
            v.road = static_cast<int>(ri);
            v.a = run.first;
            v.b = run.last;
            v.prof = prof;
            for (int i = run.first; i <= run.last; ++i) {
                const RoadSample& s = r.samples[static_cast<std::size_t>(i)];
                v.st.push_back({s.x, s.y, s.z, s.h, s.s});
            }
            out.push_back(std::move(v));
        }
    }
    return out;
}

int tunnel_table_width(const GradingParams& p) { return 2 + 2 * (p.tunnel.chunk + 1); }

int pack_tunnels(std::vector<float>& data, int max_rows, const std::vector<TunnelVolume>& vols,
                 const GradingParams& p, Vec2 origin) {
    const int W = tunnel_table_width(p);
    data.assign(static_cast<std::size_t>(W) * static_cast<std::size_t>(std::max(0, max_rows)) * 4, 0.0f);
    const TunnelParams& tp = p.tunnel;
    int row = 0;
    for (const TunnelVolume& v : vols) {
        const int m = static_cast<int>(v.st.size());
        const double off = tp.lining + tp.margin;
        const TunnelProfile& pr = v.prof;
        for (int s0 = 0; s0 + 1 < m && row < max_rows; s0 += tp.chunk, ++row) {
            const int s1 = std::min(m - 1, s0 + tp.chunk), n_seg = s1 - s0;
            const std::size_t base = static_cast<std::size_t>(row) * static_cast<std::size_t>(W) * 4;
            double x0 = 1e18, y0 = 1e18, z0 = 1e18, x1 = -1e18, y1 = -1e18, z1 = -1e18;
            for (int j = 0; j <= n_seg; ++j) {
                const TunnelStation& st = v.st[static_cast<std::size_t>(s0 + j)];
                const std::size_t o = base + static_cast<std::size_t>(2 + 2 * j) * 4;
                const double wd = pr.W + off, sx = st.x - origin.x, sy = st.y - origin.y;
                data[o] = static_cast<float>(sx);
                data[o + 1] = static_cast<float>(sy);
                data[o + 2] = static_cast<float>(st.z);
                data[o + 3] = static_cast<float>(wd);
                data[o + 4] = static_cast<float>(pr.zc);
                data[o + 5] = static_cast<float>(pr.R + off);
                data[o + 6] = (s0 + j == 0 || s0 + j == m - 1) ? 1.0f : 0.0f;
                data[o + 7] = 0.0f;
                x0 = std::min(x0, sx - wd - 1);
                x1 = std::max(x1, sx + wd + 1);
                y0 = std::min(y0, sy - wd - 1);
                y1 = std::max(y1, sy + wd + 1);
                z0 = std::min(z0, st.z - tp.floor_depth - 0.1);
                z1 = std::max(z1, st.z + pr.Hc + off + 0.1);
            }
            data[base] = static_cast<float>(x0);
            data[base + 1] = static_cast<float>(y0);
            data[base + 2] = static_cast<float>(z0);
            data[base + 3] = static_cast<float>(n_seg);
            data[base + 4] = static_cast<float>(x1);
            data[base + 5] = static_cast<float>(y1);
            data[base + 6] = static_cast<float>(z1);
            data[base + 7] = 0.0f;
        }
    }
    return row;
}

bool in_bore(const float* data, int width_texels, int rows, double x, double y, double up, const GradingParams& p) {
    const std::size_t W = static_cast<std::size_t>(width_texels);
    for (int c = 0; c < rows; ++c) {
        const std::size_t b = static_cast<std::size_t>(c) * W * 4;
        if (x < data[b] || x > data[b + 4] || y < data[b + 1] || y > data[b + 5] || up < data[b + 2] || up > data[b + 6])
            continue;
        const int n = static_cast<int>(data[b + 3]);
        for (int i = 0; i < n; ++i) {
            const std::size_t a = b + static_cast<std::size_t>(2 + 2 * i) * 4, e = a + 8;
            const double ax = data[a], ay = data[a + 1], dx = data[e] - ax, dy = data[e + 1] - ay, L2 = dx * dx + dy * dy;
            if (L2 < 1e-9) continue;
            const double px = x - ax, py = y - ay, t = (px * dx + py * dy) / L2;
            if (t < (data[a + 6] > 0.5f ? 0.0 : -0.1) || t > (data[e + 6] > 0.5f ? 1.0 : 1.1)) continue;
            const double lat = (dx * py - dy * px) / std::sqrt(L2);
            const double tc = t < 0 ? 0 : t > 1 ? 1 : t;
            auto mx = [&](std::size_t k) { return static_cast<double>(data[a + k]) + (static_cast<double>(data[e + k]) - data[a + k]) * tc; };
            const double zr = mx(2), Wd = mx(3), zc = mx(4), R = mx(5), rel = up - zr, al = std::abs(lat);
            if (al <= Wd && rel >= -p.tunnel.floor_depth && rel <= zc + std::sqrt(std::max(R * R - al * al, 0.0))) return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
// RoadGraph adapter
// ---------------------------------------------------------------------------------------------

GroundFn ground_fn(const Heightfield& hf) {
    return [&hf](double x, double y) { return hf.height(x, y); };
}

SampledRoad sample_edge_for_grading(const Edge& e, const std::string& type_id, double half_width, bool dual,
                                    double median_gap, const GradingParams& p) {
    SampledRoad r;
    r.type_id = type_id;
    r.half_width = half_width;
    r.dual = dual;
    r.median_gap = median_gap;
    const std::vector<Clothoid>& spans = e.horizontal.spans;
    if (spans.empty()) return r;
    // station arc lengths: per span at most sample_step apart and at most 0.05 rad of heading change per step
    std::vector<double> sv;
    std::vector<double> span_s0;
    double acc = 0;
    for (std::size_t i = 0; i < spans.size(); ++i) {
        const Clothoid& c = spans[i];
        span_s0.push_back(acc);
        const double turn = std::abs(c.k0 * c.length + 0.5 * c.dk * c.length * c.length);
        const int n = std::max({2, static_cast<int>(std::ceil(c.length / p.sample_step)), static_cast<int>(std::ceil(turn / 0.05))});
        for (int j = i == 0 ? 0 : 1; j <= n; ++j) sv.push_back(acc + c.length * j / n);
        acc += c.length;
    }
    const double total = acc, tol = 1e-6;
    // extra stations exactly at structure boundaries, so portal planes and abutments sit on the spans
    for (const StructureSpan& sp : e.structure)
        for (const double s : {sp.s0, sp.s1}) {
            if (s <= tol || s >= total - tol) continue;
            bool have = false;
            for (const double q : sv) have = have || std::abs(q - s) < tol;
            if (!have) sv.push_back(s);
        }
    std::sort(sv.begin(), sv.end());
    for (const double s : sv) {
        std::size_t si = 0;
        while (si + 1 < spans.size() && s > span_s0[si] + spans[si].length) ++si;
        const Clothoid& c = spans[si];
        const double u = std::clamp(s - span_s0[si], 0.0, c.length);
        const Vec2 pt = c.point(u);
        RoadSample rs;
        rs.s = s;
        rs.x = pt.x;
        rs.y = pt.y;
        rs.h = c.heading(u);
        rs.z = e.vertical.z(s);
        for (const StructureSpan& sp : e.structure) {
            if (s < sp.s0 - tol || s > sp.s1 + tol) continue;
            if (sp.kind == StructureKind::Bridge) rs.br = true;
            else if (sp.kind == StructureKind::Tunnel) rs.tu = true;
        }
        if (rs.br) rs.tu = false;
        r.samples.push_back(rs);
    }
    return r;
}

std::vector<SampledRoad> sample_graph_for_grading(const RoadGraph& g, const GradingParams& p) {
    std::vector<SampledRoad> out;
    const RegionPack* region = g.region();
    if (!region) return out;
    for (const auto& [id, e] : g.edges()) {
        const RoadType* rt = region->road_type(e.road_type);
        if (!rt) continue;
        const double hw = cross_section_width(instantiate_lanes(e, *rt, region->driving_side)) / 2;
        out.push_back(sample_edge_for_grading(e, rt->id, hw, rt->dual, rt->median_gap, p));
    }
    return out;
}

}  // namespace cp
