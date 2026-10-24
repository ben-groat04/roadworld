// Tests for cp/grading.h, round 10 (plan-first grading).
//
// The 18 cases (tests/data/grading/*.json) keep ONLY their inputs: the analytic natural ground and the sampled roads. Their old expected
// outputs came from the JS prototype's round 8 grading (tiers, run_treatment, relaxation) and no longer describe the grading; the checks
// below are properties that must hold on the plan and on the ground it makes. Where a number comes from a photo or a written rule the
// comment says so (docs/progress/grade-r10/COMPARE.md, docs/road-marking-rules.md); the others are the prototype scene-check invariants
// (prototypes/road-draw/tools/scene.mjs --check), ported unchanged. NO waiver, skip or should_fail is used for any case.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "nlohmann/json.hpp"
#include "cp/grading.h"
#include "cp/road_commands.h"

using namespace cp;
using json = nlohmann::json;

namespace {

const char* const kCases[] = {"straight_crossfall", "cutting",     "embankment",        "tight_curve_high_fill",
                              "wall_steep_side",    "bridge_valley", "tunnel_curved_grade", "dual_pair",
                              "crossing_and_ends",  "steep_pair",
                              "bench_side_hill", "over_height_cliff", "adjacent_levels", "embankment_end", "cutting_toe",
                              "side_hill_realistic", "stress_gradient_085", "short_run_between_bridges", "bridge_end_runout"};

// Largest slope change per 0.5 m texel between free texels: 0.3 for every case, no exceptions (the r12 comment that tight_curve_high_fill had its own 0.33 was stale: the code never used it).
// Mask (round 13): the footprint raster g.fp (carriageway AND the hidden wall solids), the toe ditch (a designed feature), every texel pair with a step above 1.2 m, each with a ONE texel ring
// (r12 used 3 texels, 1.5 m, which hid wall ends and rock crests). The number of masked texels is printed for every case. Texels under a wall solid are hidden by the wall mesh, so a vertical face there is not a crease.
constexpr double kCreaseMax = 0.3;

bool verbose() {
#if defined(_MSC_VER)
    char* v = nullptr;
    std::size_t len = 0;
    const bool on = _dupenv_s(&v, &len, "CP_GRADING_VERBOSE") == 0 && v != nullptr;
    std::free(v);
    return on;
#else
    return std::getenv("CP_GRADING_VERBOSE") != nullptr;
#endif
}

// ---- analytic natural ground (mirror of terrainFn in grade_golden.mjs) ----
struct Term {
    std::string k;
    double c0 = 0, cx = 0, cy = 0, amp = 0, sx = 0, sy = 0, slope = 0, yc = 0, sig = 0, fx = 0, fy = 0, ph = 0;
};

struct Terrain {
    double ox = 0, oy = 0;
    std::vector<Term> terms;
    double operator()(double X, double Y) const {
        const double x = X - ox, y = Y - oy;
        double z = 0;
        for (const Term& t : terms) {
            if (t.k == "plane") z += t.c0 + t.cx * x + t.cy * y;
            else if (t.k == "gauss")
                z += t.amp * std::exp(-((x - t.cx) * (x - t.cx) / (2 * t.sx * t.sx) + (y - t.cy) * (y - t.cy) / (2 * t.sy * t.sy)));
            else if (t.k == "slopeEnv") z += t.slope * (y - t.yc) * std::exp(-((x - t.cx) * (x - t.cx)) / (2 * t.sig * t.sig));
            else if (t.k == "sin") z += t.amp * std::sin(t.fx * x + t.fy * y + t.ph);
        }
        return z;
    }
};

double num(const json& j, const char* key) { return j.contains(key) ? j[key].get<double>() : 0.0; }

Terrain parse_terrain(const json& j) {
    Terrain t;
    t.ox = j["off"][0].get<double>();
    t.oy = j["off"][1].get<double>();
    for (const json& e : j["terms"]) {
        Term m;
        m.k = e["k"].get<std::string>();
        m.c0 = num(e, "c0"); m.cx = num(e, "cx"); m.cy = num(e, "cy"); m.amp = num(e, "amp");
        m.sx = num(e, "sx"); m.sy = num(e, "sy"); m.slope = num(e, "slope"); m.yc = num(e, "yc");
        m.sig = num(e, "sig"); m.fx = num(e, "fx"); m.fy = num(e, "fy"); m.ph = num(e, "ph");
        t.terms.push_back(m);
    }
    return t;
}

// Every case grades with the UK region pack's rules (one source of numbers).
const GradingParams& uk_params() {
    static const GradingParams p = [] {
        auto pack = load_region_pack_by_id(CP_DATA_DIR, "uk");
        REQUIRE_MESSAGE(pack, pack.error);
        return GradingParams::from_rules(pack->grading);
    }();
    return p;
}

struct Case {
    std::string name;
    json g;
    Terrain terrain;
    GroundFn ground;
    GradingParams params;
    std::vector<SampledRoad> roads;
    std::vector<GradingRoad> prepared;
    int proposed_stations = 0;  // stations the planner added to the authored spans (short_run_between_bridges)
};

std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::unique_ptr<Case> make_case(const std::string& name) {
    auto c = std::make_unique<Case>();
    c->name = name;
    const std::string text = read_file(std::string(CP_TEST_DATA_DIR) + "/grading/" + name + ".json");
    REQUIRE_MESSAGE(!text.empty(), "missing case input " << name);
    c->g = json::parse(text, nullptr, false);
    REQUIRE(!c->g.is_discarded());
    c->terrain = parse_terrain(c->g["terrain"]);
    const Terrain* tp = &c->terrain;
    c->ground = [tp](double x, double y) { return (*tp)(x, y); };
    c->params = uk_params();
    for (const json& rj : c->g["roads"]) {
        SampledRoad r;
        r.type_id = rj["type_id"];
        r.half_width = rj["hw"];
        r.dual = rj["dual"];
        r.median_gap = rj["gap"];
        for (const json& s : rj["samples"]) {
            RoadSample rs;
            rs.s = s[0]; rs.x = s[1]; rs.y = s[2]; rs.z = s[3]; rs.h = s[4];
            r.samples.push_back(rs);
        }
        if (c->g["authored"].is_array() && c->roads.empty())  // explicit bridge sample ranges (first road only)
            for (const json& rg : c->g["authored"])
                for (int i = rg[0].get<int>(); i <= rg[1].get<int>(); ++i) r.samples[static_cast<std::size_t>(i)].br = true;
        c->roads.push_back(std::move(r));
    }
    const StructureMode mode = c->g["authored"].is_array() ? StructureMode::Authored : StructureMode::Auto;
    for (SampledRoad& r : c->roads) classify_road(r, c->ground, c->params, mode);
    if (name == "short_run_between_bridges") {
        // An authored bridge pair on a hill that the wall cap cannot hold beyond the second bridge: the planner PROPOSES the structure that is required there (owner decision 13)
        // and the player's own spans stay as they are. The ground is then graded and checked strictly like every other case.
        for (SampledRoad& r : c->roads)
            for (const StructureRange& sr : required_structures(r, c->ground, c->params))
                for (int i = sr.first; i <= sr.last; ++i) {
                    RoadSample& s = r.samples[static_cast<std::size_t>(i)];
                    if (s.br || s.tu) continue;
                    ++c->proposed_stations;
                    (sr.kind == StructureKind::Bridge ? s.br : s.tu) = true;
                }
        for (SampledRoad& r : c->roads) classify_road(r, c->ground, c->params, mode);
    }
    c->prepared = prepare_grading_roads(c->roads, c->ground, c->params);
    return c;
}

TileSpec golden_tile(const json& t) { return {t["x0"], t["y0"], t["nx"], t["ny"], t["res"]}; }

// Graded ground for a whole case region (tile big enough to hold every road plus margin).
struct Graded {
    TileSpec t;
    std::vector<float> base, h;
    std::vector<std::uint8_t> fp;
    double at(double x, double y) const {
        const double fx = std::clamp((x - t.x0) / t.res, 0.0, t.nx - 1.0001), fy = std::clamp((y - t.y0) / t.res, 0.0, t.ny - 1.0001);
        const int i = static_cast<int>(fx), j = static_cast<int>(fy);
        const double u = fx - i, v = fy - j;
        auto g = [&](int a, int b) { return static_cast<double>(h[static_cast<std::size_t>(b) * static_cast<std::size_t>(t.nx) + static_cast<std::size_t>(a)]); };
        return (g(i, j) * (1 - u) + g(i + 1, j) * u) * (1 - v) + (g(i, j + 1) * (1 - u) + g(i + 1, j + 1) * u) * v;
    }
};

Graded grade_region(const Case& c, double margin = 45) {
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    for (const SampledRoad& r : c.roads)
        for (const RoadSample& s : r.samples) {
            x0 = std::min(x0, s.x); x1 = std::max(x1, s.x); y0 = std::min(y0, s.y); y1 = std::max(y1, s.y);
        }
    Graded g;
    g.t.res = 0.5;
    g.t.x0 = std::floor((x0 - margin) * 2) / 2;
    g.t.y0 = std::floor((y0 - margin) * 2) / 2;
    g.t.nx = static_cast<int>(std::ceil((x1 + margin - g.t.x0) * 2)) + 1;
    g.t.ny = static_cast<int>(std::ceil((y1 + margin - g.t.y0) * 2)) + 1;
    g.base = sample_natural_tile(c.ground, g.t);
    g.h.assign(g.base.size(), 0.f);
    g.fp.assign(g.base.size(), 0);
    GradeWorkspace ws;
    grade_tile_into(c.prepared, c.params, g.t, g.base.data(), g.h.data(), g.fp.data(), ws);
    return g;
}

struct Hit {
    int count = 0, total = 0;
    std::string worst;
    double worst_v = -1;
    void bad(double v, const std::string& what) {
        ++count;
        if (v > worst_v) { worst_v = v; worst = what; }
    }
};

// Is another road's footprint / slope reach within `reach` m of (x, y)?
bool other_road_near(const Case& c, std::size_t self, double x, double y, double reach) {
    for (std::size_t ri = 0; ri < c.roads.size(); ++ri) {
        if (ri == self) continue;
        const double lim = reach + c.roads[ri].half_width;
        for (const RoadSample& s : c.roads[ri].samples)
            if ((s.x - x) * (s.x - x) + (s.y - y) * (s.y - y) < lim * lim) return true;
    }
    return false;
}

struct PortalPlaneQ {
    const TunnelStation* p;
    double nx, ny, lx, ly, hw;
};

std::vector<PortalPlaneQ> portal_planes(const TunnelVolume& v, double hw) {
    const TunnelStation &a = v.st.front(), &b = v.st.back();
    std::vector<PortalPlaneQ> out;
    out.push_back({&a, std::cos(a.h), std::sin(a.h), -std::sin(a.h), std::cos(a.h), hw});
    out.push_back({&b, -std::cos(b.h), -std::sin(b.h), -std::sin(b.h), std::cos(b.h), hw});
    return out;
}

// Plan summary of a case: counts of section types over the real stations (both sides).
struct Tally {
    int slope = 0, wall = 0, rock = 0, structure = 0, supported = 0, median = 0, refuse = 0, none = 0, stations = 0;
    int bridges = 0, tunnels = 0;
    double max_wall = 0;
};
Tally tally(const Case& c) {
    Tally t;
    for (const SampledRoad& r : c.roads)
        for (const RoadSample& s : r.samples) {
            ++t.stations;
            t.bridges += s.br;
            t.tunnels += s.tu;
            for (const SidePlan& pl : s.pl) {
                switch (pl.type) {
                    case SectionType::Slope: ++t.slope; break;
                    case SectionType::WallSlope: ++t.wall; t.max_wall = std::max<double>(t.max_wall, pl.wall_h); break;
                    case SectionType::RockFace: ++t.rock; break;
                    case SectionType::Structure: ++t.structure; break;
                    case SectionType::Supported: ++t.supported; break;
                    case SectionType::Median: ++t.median; break;
                    case SectionType::Refuse: ++t.refuse; break;
                    default: ++t.none; break;
                }
            }
        }
    return t;
}

}  // namespace

// =============================================================================================
// Plan-level invariants (method review C, round 10): written before any picture
// =============================================================================================

TEST_CASE("grading plan: every station and side has a feasible type, a structure or a tool refusal (none left unresolved)") {
    int refused = 0, none_on_graded = 0, stations = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Tally t = tally(*c);
        if (const char* dp = std::getenv("CP_DUMP_PLAN"))  // CP_DUMP_PLAN=case prints the plan record of every station
            if (std::string(dp) == name)
                for (std::size_t ri = 0; ri < c->roads.size(); ++ri)
                    for (const RoadSample& s : c->roads[ri].samples)
                        std::fprintf(stderr, "PLAN %zu s=%.1f x=%.1f y=%.1f z=%.2f br=%d tu=%d | L t=%d h=%.2f dl=%.1f ee=%.1f | R t=%d h=%.2f dl=%.1f ee=%.1f\n", ri, s.s, s.x, s.y, s.z, (int)s.br, (int)s.tu, (int)s.pl[0].type, s.pl[0].wall_h, s.pl[0].daylight_e, s.pl[0].e_end, (int)s.pl[1].type, s.pl[1].wall_h, s.pl[1].daylight_e, s.pl[1].e_end);
        if (verbose())
            std::fprintf(stderr, "[plan] %-26s stations %4d slope %4d wall %4d (max %.1f m) rock %4d structure %4d supported %3d median %3d refuse %d  br %d tu %d\n", name, t.stations, t.slope, t.wall,
                         t.max_wall, t.rock, t.structure, t.supported, t.median, t.refuse, t.bridges, t.tunnels);
        for (const SampledRoad& r : c->roads)
            for (const RoadSample& s : r.samples) {
                ++stations;
                for (const SidePlan& pl : s.pl) {
                    if (pl.type == SectionType::Refuse) ++refused;
                    if (!s.tu && pl.type == SectionType::None) ++none_on_graded;
                }
            }
        CHECK_MESSAGE(t.refuse == 0, name << ": " << t.refuse << " Refuse sides (no slope, wall, rock face or structure fits) and no tool refusal");
    }
    CHECK(refused == 0);
    CHECK(none_on_graded == 0);
    CHECK(stations > 1500);
}

TEST_CASE("grading plan: a wall retains ground at its back face, ends buried or low, one per side, never stacked, rate-limited") {
    int runs_total = 0, pts_total = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const GradingParams& p = c->params;
        const Graded g = grade_region(*c);
        int floating = 0, retain_bad = 0, rate_bad = 0, short_runs = 0;
        std::string where;
        struct EndPt { double x, y; int run; };
        std::vector<EndPt> all_ends;  // every run end of the case: a run end that meets another run's end is a corner of one wall, not a free end
        {
            int id = 0;
            for (const SampledRoad& rr : c->roads)
                for (const WallRun& wr : wall_runs(rr, c->ground, p)) {
                    if (!wr.pts.empty()) { all_ends.push_back({wr.pts.front().x, wr.pts.front().y, id}); all_ends.push_back({wr.pts.back().x, wr.pts.back().y, id}); }
                    ++id;
                }
        }
        int run_id = -1;
        for (std::size_t ri = 0; ri < c->roads.size(); ++ri) {
            const SampledRoad& r = c->roads[ri];
            // one wall plan per side and station: the plan record has no tier field at all
            for (const WallRun& run : wall_runs(r, c->ground, p)) {
                ++run_id;
                if (std::getenv("CP_DUMP_RUNS") && !run.pts.empty()) std::fprintf(stderr, "RUN %s road %zu id %d cut %d shared %d over %d n %zu first %.1f,%.1f h %.2f last %.1f,%.1f h %.2f\n", name, ri, run_id, (int)run.cut, (int)run.shared, (int)run.over, run.pts.size(), run.pts.front().x, run.pts.front().y, run.pts.front().zTop - run.pts.front().zBot, run.pts.back().x, run.pts.back().y, run.pts.back().zTop - run.pts.back().zBot);
                ++runs_total;
                pts_total += static_cast<int>(run.pts.size());
                double peak = 0;
                const double sg = run.side == 'L' ? 1.0 : -1.0;
                for (std::size_t i = 0; i < run.pts.size(); ++i) {
                    const WallPoint& w = run.pts[i];
                    const double h = w.zTop - w.zBot;
                    peak = std::max(peak, h);
                    const double ux = -std::sin(w.h) * sg, uy = std::cos(w.h) * sg;
                    if (!run.cut || run.shared) continue;
                    // retained ground at the back face (cut wall): within 0.3 m of the wall top (the slope starts at the top, or the wall is buried in the natural ground)
                    const double gb = g.at(w.x + ux * (p.wall_thickness + 0.5), w.y + uy * (p.wall_thickness + 0.5));
                    if (h > 1.0 && gb < w.zTop - 0.3) { ++retain_bad; where = std::string(name) + " ground behind a cut wall below its top at x=" + std::to_string(w.x) + " y=" + std::to_string(w.y) + " gb=" + std::to_string(gb) + " top=" + std::to_string(w.zTop); }
                    if (i > 0) {
                        const double dsx = std::hypot(w.x - run.pts[i - 1].x, w.y - run.pts[i - 1].y);
                        const double dh = std::abs(h - (run.pts[i - 1].zTop - run.pts[i - 1].zBot));
                        if (!w.nat && dsx > 0.1 && dsx < 6 && dh / dsx > p.wall_end_rate * 1.5 + 0.15 && !run.shared) { ++rate_bad; where = std::string(name) + " wall height changes " + std::to_string(dh) + " m over " + std::to_string(dsx) + " m at x=" + std::to_string(w.x); }
                    }
                }
                if (!run.shared && peak < p.wall_min_height - 1e-6 && run.pts.size() > 2) ++short_runs;  // no run lower than wall_min_height: a run of low points is a slope
                // ends: low (<= 0.35 m), or butted into a structure, or buried (the ground beside the end face is at the wall top)
                for (const std::size_t i : {std::size_t{0}, run.pts.size() - 1}) {
                    if (run.pts.empty()) continue;
                    const WallPoint& w = run.pts[i];
                    const double h = w.zTop - w.zBot;
                    if (h <= 0.35 + 1e-6) continue;
                    bool near_struct = false;
                    for (const SampledRoad& rr : c->roads)
                        for (const RoadSample& q : rr.samples)
                            if ((q.br || q.tu) && std::hypot(q.x - w.x, q.y - w.y) < 8) near_struct = true;
                    if (near_struct) continue;
                    {   bool joined = false;
                        for (const EndPt& o : all_ends) if (o.run != run_id && std::hypot(o.x - w.x, o.y - w.y) < p.wall_thickness + 0.5) joined = true;
                        if (joined) continue;
                    }
                    if (run.cut && run.pts.size() >= 2) {  // a cut wall's end stands in the soil that carries on past it: the ground a metre beyond the end, at the wall's back face, is within a metre of the wall top
                        const WallPoint& pv = run.pts[i == 0 ? 1 : run.pts.size() - 2];
                        const double dl = std::hypot(w.x - pv.x, w.y - pv.y);
                        if (dl > 1e-6) {
                            const double ux = -std::sin(w.h) * sg, uy = std::cos(w.h) * sg;
                            const double gb = g.at(w.x + (w.x - pv.x) / dl + ux * (p.wall_thickness + 0.5), w.y + (w.y - pv.y) / dl + uy * (p.wall_thickness + 0.5));
                            if (gb >= w.zTop - 1.0) continue;
                        }
                    }
                    {   // butted into a rock face (photo 04) or a neighbouring road's structure: buried in the ground there
                        bool near_rock = false;
                        for (const SampledRoad& rr : c->roads)
                            for (const RoadSample& q : rr.samples)
                                if ((q.pl[0].type == SectionType::RockFace || q.pl[1].type == SectionType::RockFace) && std::hypot(q.x - w.x, q.y - w.y) < 4.5) near_rock = true;
                        if (near_rock) continue;
                    }
                    ++floating;
                    where = std::string(name) + " wall end " + std::to_string(h) + " m high at x=" + std::to_string(w.x) + " y=" + std::to_string(w.y);
                }
            }
        }
        CHECK_MESSAGE(floating == 0, name << ": " << floating << " wall ends neither low nor buried: " << where);
        CHECK_MESSAGE(retain_bad == 0, name << ": " << retain_bad << " cut walls with ground behind them below their top: " << where);
        CHECK_MESSAGE(rate_bad == 0, name << ": " << rate_bad << " wall height jumps above the end rate: " << where);
        CHECK_MESSAGE(short_runs == 0, name << ": " << short_runs << " wall runs lower than wall_min_height");
    }
    std::fprintf(stderr, "[count] runs_total %d pts_total %d\n", runs_total, pts_total);
    CHECK(runs_total > 20);
    CHECK(pts_total > 250);
}

TEST_CASE("grading plan: the changed ground ends at the plan's reach (daylight_e + roll-over), natural beyond it, no bound clip") {
    for (const char* name : kCases) {
        auto c = make_case(name);
        if (c->roads.size() != 1) continue;  // other roads' earthworks also change the scan line
        INFO("case " << std::string(name));
        const Graded g = grade_region(*c);
        int bad = 0, checked = 0;
        double worst = 0;
        std::string where;
        const SampledRoad& r = c->roads[0];
        for (std::size_t si = 3; si + 3 < r.samples.size(); ++si) {
            const RoadSample& s = r.samples[si];
            if (s.br || s.tu) continue;
            for (int sd = 0; sd < 2; ++sd) {
                const SidePlan& pl = s.pl[sd];
                const double sg = sd == 0 ? 1 : -1;
                if (pl.n < 2) continue;
                // stations next to this one share the reach: the texel belongs to the strip between stations, so look 3 m past the largest neighbouring reach
                double e_lim = pl.e_end;
                for (int dq = -2; dq <= 2; ++dq) e_lim = std::max<double>(e_lim, r.samples[static_cast<std::size_t>(static_cast<int>(si) + dq)].pl[sd].e_end);
                const double e = e_lim + 2.5;
                const double x = s.x - std::sin(s.h) * sg * (r.half_width + e), y = s.y + std::cos(s.h) * sg * (r.half_width + e);
                if (x < g.t.x0 + 2 || y < g.t.y0 + 2 || x > g.t.x0 + (g.t.nx - 3) * 0.5 || y > g.t.y0 + (g.t.ny - 3) * 0.5) continue;
                ++checked;
                const double d = std::abs(g.at(x, y) - c->ground(x, y));
                if (d > 0.02) { ++bad; if (d > worst) { worst = d; where = std::string(name) + " station " + std::to_string(si) + " side " + std::to_string(sd) + " e " + std::to_string(e); } }
            }
        }
        CHECK_MESSAGE(bad == 0, name << ": " << bad << "/" << checked << " scan points beyond the plan's reach differ from natural ground, worst " << worst << " at " << where);
    }
}

TEST_CASE("grading: the ground is identical for any tile or block size (bit for bit), walls and structures too") {
    for (const char* name : {"wall_steep_side", "embankment_end", "adjacent_levels", "dual_pair", "crossing_and_ends", "stress_gradient_085", "tunnel_curved_grade", "bridge_valley"}) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Graded whole = grade_region(*c);
        for (const int block : {32, 64, 128, 256}) {  // metres
            const int cells = static_cast<int>(block / whole.t.res);
            long long diff = 0;
            double worst = 0;
            for (int j0 = 0; j0 < whole.t.ny; j0 += cells)
                for (int i0 = 0; i0 < whole.t.nx; i0 += cells) {
                    TileSpec ts = whole.t;
                    ts.x0 = whole.t.x0 + i0 * whole.t.res;
                    ts.y0 = whole.t.y0 + j0 * whole.t.res;
                    ts.nx = std::min(cells, whole.t.nx - i0);
                    ts.ny = std::min(cells, whole.t.ny - j0);
                    const std::vector<float> nat = sample_natural_tile(c->ground, ts);
                    std::vector<float> out(nat.size());
                    std::vector<std::uint8_t> fp(nat.size());
                    GradeWorkspace ws;
                    grade_tile_into(c->prepared, c->params, ts, nat.data(), out.data(), fp.data(), ws);
                    for (int j = 0; j < ts.ny; ++j)
                        for (int i = 0; i < ts.nx; ++i) {
                            const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(ts.nx) + static_cast<std::size_t>(i);
                            const std::size_t w = static_cast<std::size_t>(j0 + j) * static_cast<std::size_t>(whole.t.nx) + static_cast<std::size_t>(i0 + i);
                            const double d = std::abs(static_cast<double>(out[o]) - whole.h[w]);
                            diff += d != 0.0;
                            worst = std::max(worst, d);
                            diff += fp[o] != whole.fp[w];
                        }
                }
            CHECK_MESSAGE(diff == 0, name << " block " << block << " m: " << diff << " texels differ from the one-call build, worst " << worst << " m");
        }
        // walls come from the plan, not the tile: a plan built twice gives the same wall meshes
        std::vector<SampledRoad> again = c->roads;
        classify_road(again[0], c->ground, c->params, c->g["authored"].is_array() ? StructureMode::Authored : StructureMode::Auto);
        const std::vector<GradingRoad> p2 = prepare_grading_roads(again, c->ground, c->params);
        const auto w1 = wall_runs(c->roads[0], c->ground, c->params), w2 = wall_runs(again[0], c->ground, c->params);
        REQUIRE(w1.size() == w2.size());
        for (std::size_t k = 0; k < w1.size(); ++k) {
            REQUIRE(w1[k].pts.size() == w2[k].pts.size());
            for (std::size_t q = 0; q < w1[k].pts.size(); ++q) CHECK((w1[k].pts[q].x == w2[k].pts[q].x && w1[k].pts[q].zTop == w2[k].pts[q].zTop && w1[k].pts[q].zBot == w2[k].pts[q].zBot));
        }
    }
}

// =============================================================================================
// Prototype invariants (tools/scene.mjs --check) on the C++ output
// =============================================================================================

TEST_CASE("grading invariants: ground under road, slopes daylight, median flat") {
    int under_total = 0, slopes_total = 0, median_total = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Graded g = grade_region(*c);
        Hit under, slopes, median;
        for (std::size_t ri = 0; ri < c->roads.size(); ++ri) {
            const SampledRoad& r = c->roads[ri];
            const double hw = r.half_width;
            for (std::size_t si = 0; si < r.samples.size(); ++si) {
                const RoadSample& s = r.samples[si];
                if (s.br || s.tu) continue;
                // ground_under_road: road - 0.6 <= ground <= road - 0.05 across the whole footprint
                for (double lat = -hw; lat <= hw + 1e-6; lat += 0.5) {
                    const double l = std::min(hw - 0.01, std::max(-hw + 0.01, lat));
                    const double x = s.x - std::sin(s.h) * l, y = s.y + std::cos(s.h) * l;
                    ++under.total;
                    const double d = s.z - g.at(x, y);
                    if (d < 0.05 - 1e-4 || d > 0.6 + 1e-4)
                        under.bad(d < 0.05 ? 0.05 - d : d - 0.6, "road " + std::to_string(ri) + " station " + std::to_string(si));
                }
                // slopes_daylight: a plain slope never overshoots the natural ground by more than 0.3 m and reaches it by its plan reach
                for (const int sg : {1, -1}) {
                    const SidePlan& pl = sg == 1 ? s.pl[0] : s.pl[1];
                    if (pl.type != SectionType::Slope) continue;
                    bool skip = false, counted = false;
                    double worst = 0;
                    for (double d = hw + 0.5; d <= hw + pl.e_end + 3.5; d += 0.5) {
                        const double x = s.x - std::sin(s.h) * sg * d, y = s.y + std::cos(s.h) * sg * d;
                        if (other_road_near(*c, ri, x, y, 25)) { skip = true; break; }  // another road's earthworks reach this far
                        const double b = c->ground(x, y), gg = g.at(x, y);
                        worst = std::max(worst, pl.cut ? gg - b : b - gg);
                        if (d >= hw + pl.e_end + 3.0 && std::abs(gg - b) > 0.15 && !counted) {
                            slopes.bad(std::abs(gg - b), "not converged at road " + std::to_string(ri) + " station " + std::to_string(si));
                            counted = true;
                        }
                    }
                    if (skip) continue;
                    ++slopes.total;
                    if (worst > 0.3) slopes.bad(worst, "overshoot at road " + std::to_string(ri) + " station " + std::to_string(si));
                }
                // median_flat: no step > 0.5 m between adjacent texels between the carriageways of a dual pair
                if (!r.dual) continue;
                const double nx = -std::sin(s.h), ny = std::cos(s.h), lim = r.median_gap + 2 * hw + 3;
                const RoadSample* partner = nullptr;
                double bd = 1e18, sgn = 1;
                for (std::size_t r2 = 0; r2 < c->roads.size(); ++r2) {
                    if (r2 == ri || c->roads[r2].type_id != r.type_id) continue;
                    for (const RoadSample& t : c->roads[r2].samples) {
                        const double dx = t.x - s.x, dy = t.y - s.y, d = std::hypot(dx, dy);
                        if (d > lim) continue;
                        const double lat = dx * nx + dy * ny;
                        if (std::abs(d - std::abs(lat)) < 2 && d < bd && std::cos(t.h - s.h) < -0.7) { bd = d; partner = &t; sgn = lat > 0 ? 1 : -1; }
                    }
                }
                if (!partner) continue;
                const double L = std::hypot(partner->x - s.x, partner->y - s.y);
                double prev = 0;
                bool have = false;
                for (double d = 0; d <= L + 1e-6; d += 0.5) {
                    const double gg = g.at(s.x + nx * sgn * d, s.y + ny * sgn * d);
                    if (have) {
                        ++median.total;
                        if (std::abs(gg - prev) > 0.5) median.bad(std::abs(gg - prev), "step at road " + std::to_string(ri) + " station " + std::to_string(si));
                    }
                    prev = gg;
                    have = true;
                }
            }
        }
        CHECK_MESSAGE(under.count == 0, std::string(name) << " ground_under_road: " << under.count << "/" << under.total << " bad, worst " << under.worst_v << " " << under.worst);
        CHECK_MESSAGE(slopes.count == 0, std::string(name) << " slopes_daylight: " << slopes.count << "/" << slopes.total << " bad, worst " << slopes.worst_v << " " << slopes.worst);
        CHECK_MESSAGE(median.count == 0, std::string(name) << " median_flat: " << median.count << "/" << median.total << " bad, worst " << median.worst_v << " " << median.worst);
        under_total += under.total;
        slopes_total += slopes.total;
        median_total += median.total;
    }
    std::fprintf(stderr, "[count] under %d slopes %d median %d\n", under_total, slopes_total, median_total);
    CHECK(under_total > 20000);
    CHECK(slopes_total > 1000);
    CHECK(median_total > 2000);
}

TEST_CASE("grading invariants: wall height cap, ground hidden by walls, no bare steps") {
    int wall_pts = 0, hidden_samples = 0, steps_checked = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Graded g = grade_region(*c);
        Hit cap, hidden, bare;
        struct WallQ { WallPoint p; double sg, lo, hi; };
        std::map<long long, std::vector<WallQ>> wall_grid;
        const double WC = 4;
        auto key = [&](long long a, long long b) { return a * 100003 + b; };
        for (std::size_t ri = 0; ri < c->roads.size(); ++ri) {
            const std::vector<WallRun> runs = wall_runs(c->roads[ri], c->ground, c->params);
            for (const WallRun& run : runs) {
                const double sg = run.side == 'L' ? 1 : -1;
                std::vector<double> cum{0.0};
                for (std::size_t i = 1; i < run.pts.size(); ++i)
                    cum.push_back(cum.back() + std::hypot(run.pts[i].x - run.pts[i - 1].x, run.pts[i].y - run.pts[i - 1].y));
                for (std::size_t pi = 0; pi < run.pts.size(); ++pi) {
                    const WallPoint& p = run.pts[pi];
                    ++wall_pts;
                    // wall_height_cap: a retaining wall is at most wall_max_height tall; only a wing beside an abutment / portal (within end_len_max + 6 m of a bridge /
                    // tunnel station) or the ONE shared wall between two roads (photo 50: 6 to 8 m) may be taller, up to wall_cap
                    {
                        bool near_struct = false;
                        for (const SampledRoad& rr : c->roads)
                            for (const RoadSample& q : rr.samples)
                                if ((q.br || q.tu) && std::hypot(q.x - p.x, q.y - p.y) < 2 * c->params.wall_cap / c->params.wall_end_rate + rr.half_width + 6) { near_struct = true; break; }
                        // owner answer B (23 Oct): a free-standing wall is at most wall_max_height (3 m); taller only beside a structure (rule A wing) or as the shared wall (photo 50), at most wall_cap, no allowance
                        const double lim = near_struct || run.shared ? c->params.wall_cap + 1e-6 : c->params.wall_max_height + 1e-6;
                        if (p.zTop - p.zBot > lim) cap.bad(p.zTop - p.zBot, "wall at " + std::to_string(p.x));
                    }
                    wall_grid[key(static_cast<long long>(std::floor(p.x / WC)), static_cast<long long>(std::floor(p.y / WC)))].push_back({p, sg, run.lo, run.hi});
                    // ground_hidden_by_walls: across the faces the ground never pokes through the wall
                    const bool end_zone = cum[pi] < 12 || cum.back() - cum[pi] < 12;
                    const double ux = -std::sin(p.h) * sg, uy = std::cos(p.h) * sg;
                    for (double e = run.lo - 0.3; e <= run.hi + 0.3 + 1e-9; e += 0.1) {
                        const double x = p.x + ux * e, y = p.y + uy * e, gg = g.at(x, y);
                        ++hidden.total;
                        const bool inside = e >= run.lo - 1e-9 && e <= run.hi + 1e-9;
                        const double lim = inside ? p.top - 0.3 : p.top;
                        if (gg > lim + 0.02) hidden.bad(gg - lim, std::string(run.cut ? "cut" : "fill") + " wall ground above top at e=" + std::to_string(e) + " x=" + std::to_string(p.x) + " y=" + std::to_string(p.y) + " ground " + std::to_string(gg) + " top " + std::to_string(p.top) + " zTop " + std::to_string(p.zTop) + " zBot " + std::to_string(p.zBot) + " nat " + std::to_string(c->ground(x, y)));
                        else if (!end_zone && p.nat && e > run.hi + 0.7 && !run.shared) {
                            bool near_other = false;
                            for (std::size_t o = 0; o < c->roads.size() && !near_other; ++o) {
                                if (o == ri) continue;
                                for (const RoadSample& q : c->roads[o].samples)
                                    if (std::abs(q.x - x) < 45 && std::abs(q.y - y) < 45 && std::hypot(q.x - x, q.y - y) < c->roads[o].half_width + 12) { near_other = true; break; }
                            }
                            if (!near_other && std::abs(gg - c->ground(x, y)) > 0.25) hidden.bad(std::abs(gg - c->ground(x, y)), "ramp outside the outer face at e=" + std::to_string(e) + " x=" + std::to_string(x) + " y=" + std::to_string(y));
                        }
                    }
                }
            }
        }
        // no_bare_steps: every texel step > 1 m lies inside a wall solid or within a bridge / tunnel zone
        auto in_wall = [&](double x, double y) {
            const long long cx = static_cast<long long>(std::floor(x / WC)), cy = static_cast<long long>(std::floor(y / WC));
            for (long long a = -1; a <= 1; ++a)
                for (long long b = -1; b <= 1; ++b) {
                    const auto it = wall_grid.find(key(cx + a, cy + b));
                    if (it == wall_grid.end()) continue;
                    for (const WallQ& q : it->second) {
                        const double dx = x - q.p.x, dy = y - q.p.y;
                        if (dx * dx + dy * dy > 3.5 * 3.5) continue;
                        const double e = (dx * -std::sin(q.p.h) + dy * std::cos(q.p.h)) * q.sg, al = dx * std::cos(q.p.h) + dy * std::sin(q.p.h);
                        if (e >= q.lo - 0.8 && e <= q.hi + 0.8 && std::abs(al) <= 2.5) return true;
                    }
                }
            return false;
        };
        // The only steps allowed besides a wall face are the ones a structure mesh stands on: the abutment (bearing + ballast, 1.7 m along the road) and the
        // headwall of a portal (2 m thick) across the road's width plus the wing wall's thickness, and nothing else: no zone around a structure, a rock end or a free end.
        auto in_structure_end = [&](double x, double y) {
            for (const SampledRoad& r : c->roads)
                for (std::size_t i = 0; i < r.samples.size(); ++i) {
                    const RoadSample& s = r.samples[i];
                    if (!(s.br || s.tu)) continue;
                    const bool first = i == 0 || !(r.samples[i - 1].br || r.samples[i - 1].tu), last = i + 1 == r.samples.size() || !(r.samples[i + 1].br || r.samples[i + 1].tu);
                    if (!(first || last || s.portal)) continue;  // a portal beside a bridge deck (tunnel run ending against a half-viaduct) still has its headwall
                    const double dx = x - s.x, dy = y - s.y;
                    const double al = dx * std::cos(s.h) + dy * std::sin(s.h), lat = -dx * std::sin(s.h) + dy * std::cos(s.h);
                    // a bridge end: the abutment across the road and its wing walls; a portal: the headwall, which retains the approach cutting across the whole cutting at the plane (photos 28, 29)
                    double reach = c->params.wall_thickness + 1.0;
                    if (s.tu) {
                        const bool prev_open = i > 0 && !r.samples[i - 1].tu;  // the side the portal faces: the neighbour that is not bored
                        const RoadSample& nb = prev_open ? r.samples[i - 1] : (i + 1 < r.samples.size() ? r.samples[i + 1] : s);
                        for (const SidePlan& pl : nb.pl) reach = std::max<double>(reach, pl.e_end + 1.0);
                    }
                    // a bridge end: the abutment stands INSIDE the end plane (the last 3 m of the deck); past the plane there is no structure and the ground is checked like any other
                    // (a bridge-end run-out rule, round 14d: no shelf, face or step past a bridge end)
                    if (!s.tu) {
                        const double outward = first ? -al : al;
                        if (std::abs(lat) <= r.half_width + reach && outward <= 0.5 && outward >= -3.0) return true;
                    } else if (std::abs(lat) <= r.half_width + reach && std::abs(al) <= 3.0) return true;
                }
            return false;
        };
        const int nx = g.t.nx, ny = g.t.ny;
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                const double h0 = g.h[static_cast<std::size_t>(j * nx + i)];
                for (const int di : {0, 1}) {
                    const int dj = 1 - di;
                    if (i + di >= nx || j + dj >= ny) continue;
                    const double st = std::abs(g.h[static_cast<std::size_t>((j + dj) * nx + i + di)] - h0);
                    if (st <= 1.001) continue;  // a rock-cut face at 0.5:1 steps 1.0 per 0.5 m texel
                    ++bare.total;
                    const double x = g.t.x0 + (i + di / 2.0) * 0.5, y = g.t.y0 + (j + dj / 2.0) * 0.5;
                    if (in_wall(x, y) || in_structure_end(x, y)) continue;
                    bare.bad(st, "bare step at " + std::to_string(x) + "," + std::to_string(y));
                    if (std::getenv("CP_DUMP_STEPS")) std::fprintf(stderr, "STEP %s %.2f %.2f %.2f\n", name, x, y, st);
                }
            }
        steps_checked += bare.total;
        hidden_samples += hidden.total;
        CHECK_MESSAGE(cap.count == 0, std::string(name) << " wall_height_cap: " << cap.count << " bad, worst " << cap.worst_v);
        CHECK_MESSAGE(hidden.count == 0, std::string(name) << " ground_hidden_by_walls: " << hidden.count << "/" << hidden.total << " bad, worst " << hidden.worst_v << " " << hidden.worst);
        CHECK_MESSAGE(bare.count == 0, std::string(name) << " no_bare_steps: " << bare.count << "/" << bare.total << " bad, worst " << bare.worst_v << " " << bare.worst);
    }
    std::fprintf(stderr, "[count] wall_pts %d hidden_samples %d steps_checked %d\n", wall_pts, hidden_samples, steps_checked);
    CHECK(wall_pts > 500);
    CHECK(hidden_samples > 10000);
    CHECK(steps_checked > 2000);
}

// "No crease": the change of ground slope between adjacent FREE texels (second difference / texel size) is bounded.
// Free = not a footprint texel (road, wall solid) and not within 3 texels of one or of a step above 1.2 m (wall faces, the toe ditch). No other exclusion: not near structures, rock ends, free ends or between two roads.
TEST_CASE("grading invariants: no crease (slope change between adjacent free texels is bounded)") {
    for (const char* name : kCases) {
        auto c = make_case(name);
        const Graded g = grade_region(*c);
        GradingParams nod = c->params;
        nod.toe_ditch_depth = 0;
        const std::vector<GradingRoad> prep_nod = prepare_grading_roads(c->roads, c->ground, nod);
        std::vector<float> hn(g.h.size());
        std::vector<std::uint8_t> fn(g.h.size());
        GradeWorkspace ws;
        grade_tile_into(prep_nod, nod, g.t, g.base.data(), hn.data(), fn.data(), ws);
        const int nx = g.t.nx, ny = g.t.ny;
        const double res = g.t.res;
        std::vector<std::uint8_t> mark(g.h.size(), 0);
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                const std::size_t o = static_cast<std::size_t>(j) * nx + i;
                if (g.fp[o] || std::abs(g.h[o] - hn[o]) > 1e-3) mark[o] = 1;  // footprint, and the toe ditch (a designed feature)
                if (i + 1 < nx && std::abs(g.h[o] - g.h[o + 1]) > 1.2) mark[o] = mark[o + 1] = 1;
                if (j + 1 < ny && std::abs(g.h[o] - g.h[o + nx]) > 1.2) mark[o] = mark[o + nx] = 1;
            }
        // the ground under a bridge deck is hidden by the deck: the shelf cut there (zf - under_deck) is not a surface anyone sees
        for (const SampledRoad& r : c->roads)
            for (const RoadSample& s : r.samples) {
                if (!s.br) continue;
                const int i0 = static_cast<int>(std::floor((s.x - r.half_width - 2 - g.t.x0) / res)), i1 = static_cast<int>(std::ceil((s.x + r.half_width + 2 - g.t.x0) / res));
                const int j0 = static_cast<int>(std::floor((s.y - r.half_width - 2 - g.t.y0) / res)), j1 = static_cast<int>(std::ceil((s.y + r.half_width + 2 - g.t.y0) / res));
                for (int j = std::max(0, j0); j <= std::min(ny - 1, j1); ++j)
                    for (int i = std::max(0, i0); i <= std::min(nx - 1, i1); ++i) {
                        const double dx = g.t.x0 + i * res - s.x, dy = g.t.y0 + j * res - s.y;
                        const double lat = -dx * std::sin(s.h) + dy * std::cos(s.h), al = dx * std::cos(s.h) + dy * std::sin(s.h);
                        if (std::abs(lat) <= r.half_width && std::abs(al) <= 1.0) mark[static_cast<std::size_t>(j) * nx + i] = 1;
                    }
            }
        { std::size_t masked = 0; for (const std::uint8_t m : mark) masked += m != 0; MESSAGE(std::string(name) << " crease mask: " << masked << " of " << mark.size() << " texels"); }
        double worst = 0;
        std::string where;
        for (int j = 3; j + 3 < ny; ++j)
            for (int i = 3; i + 3 < nx; ++i) {
                bool near = false;
                for (int dj = -1; dj <= 1 && !near; ++dj)
                    for (int di = -1; di <= 1; ++di)
                        if (mark[static_cast<std::size_t>(j + dj) * nx + i + di]) { near = true; break; }
                if (near) continue;
                const double x = g.t.x0 + i * res, y = g.t.y0 + j * res;
                const std::size_t o = static_cast<std::size_t>(j) * nx + i;
                const double cx = std::abs(g.h[o - 1] - 2.0 * g.h[o] + g.h[o + 1]) / res, cy = std::abs(g.h[o - nx] - 2.0 * g.h[o] + g.h[o + nx]) / res;
                const double v = std::max(cx, cy);
                if (v > 0.3 && std::getenv("CP_DUMP_CREASE")) std::fprintf(stderr, "CREASE %s %.2f %.1f %.1f\n", name, v, x, y);
                if (v > worst) { worst = v; where = "x=" + std::to_string(x) + " y=" + std::to_string(y); }
            }
        if (const char* dbg = std::getenv("CP_DUMP_ROW")) {  // CP_DUMP_ROW=case:y:x0:x1 prints heights along x at fixed y (natural too)
            char cs[64];
            double ry = 0, rx0 = 0, rx1 = 0;
            if (std::sscanf(dbg, "%63[^:]:%lf:%lf:%lf", cs, &ry, &rx0, &rx1) == 4 && std::string(cs) == name)
                for (double x = rx0; x <= rx1; x += 0.5) std::fprintf(stderr, "ROW %s y=%.1f x=%.1f g=%.3f n=%.3f\n", name, ry, x, g.at(x, ry), c->ground(x, ry));
        }
        if (const char* dbg = std::getenv("CP_DUMP_COL")) {  // CP_DUMP_COL=case:x:y0:y1 prints heights along y at fixed x (natural too)
            char cs[64];
            double cx = 0, cy0 = 0, cy1 = 0;
            if (std::sscanf(dbg, "%63[^:]:%lf:%lf:%lf", cs, &cx, &cy0, &cy1) == 4 && std::string(cs) == name)
                for (double y = cy0; y <= cy1; y += 0.5) std::fprintf(stderr, "COL %s x=%.1f y=%.1f g=%.3f n=%.3f\n", name, cx, y, g.at(cx, y), c->ground(cx, y));
        }
        MESSAGE(std::string(name) << " max slope change per texel: " << worst << " (" << where << ")");
        CHECK_MESSAGE(worst <= kCreaseMax, std::string(name) << " " << worst << " at " << where);
    }
}

// =============================================================================================
// Case 1, 2, 3 (round 10) and the structure rule
// =============================================================================================

TEST_CASE("grading case 1: a realistic side hill (0.4) gets slopes or ONE wall per side, no rock face, no structure, no refusal") {
    auto c = make_case("side_hill_realistic");
    const Tally t = tally(*c);
    CHECK(t.rock == 0);
    CHECK(t.structure == 0);
    CHECK(t.refuse == 0);
    CHECK(t.wall > 40);  // the hillside needs real low walls (photos 46, 05, 03, 53: 2 to 3 m, a steeper soil bank above)
    CHECK(t.max_wall <= c->params.wall_max_height + 0.05);  // 3 m (the 0.05 m is the snap of a wall to the natural ground at its back face)
    CHECK(t.max_wall >= 2.0);
    CHECK(t.tunnels == 0);
    CHECK(t.bridges == 0);
}

TEST_CASE("grading case 2: the 0.85 stress hill (40 degrees) is a tunnel: no rock face over rock_face_max, no wall over wall_max_height, never a debug slab") {
    // owner answer B (23 Oct): rock face at most 12 m, a free-standing wall at most 3 m; a hillside needing more is carried by a structure (here a cut over 12 m: a tunnel)
    auto c = make_case("stress_gradient_085");
    const Tally t = tally(*c);
    CHECK(t.refuse == 0);
    CHECK(t.bridges == 0);
    CHECK(t.tunnels > 100);
    CHECK(t.rock == 0);
    CHECK(t.wall == 0);
    const auto req = required_structures(c->roads[0], c->ground, c->params);
    REQUIRE(req.size() == 1);
    CHECK(req[0].kind == StructureKind::Tunnel);
    CHECK(c->roads[0].portals.size() >= 2);
    // the tallest rock face of the 40 degree hill (0 when the plan has none) is at most rock_face_max: an unconditional check on a value, not one that runs only if a face exists
    double tallest_rock = 0;
    for (const RoadSample& q : c->roads[0].samples)
        for (const SidePlan& pl : q.pl)
            tallest_rock = std::max(tallest_rock, pl.type == SectionType::RockFace ? static_cast<double>(pl.height) : 0.0);
    CHECK(tallest_rock <= c->params.rock_face_max + 1e-3);
}

TEST_CASE("grading: no rock face of any case is taller than rock_face_max (photos 04, 98: 9 to 12 m), and the cases between them contain rock faces") {
    double tallest_all = 0;
    int rock_sections = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        double tallest = 0;
        for (const SampledRoad& r : c->roads)
            for (const RoadSample& q : r.samples)
                for (const SidePlan& pl : q.pl)
                    if (pl.type == SectionType::RockFace) {
                        ++rock_sections;
                        tallest = std::max(tallest, static_cast<double>(pl.height));
                    }
        CHECK_MESSAGE(tallest <= c->params.rock_face_max + 1e-3, name << ": rock face " << tallest << " m over rock_face_max " << c->params.rock_face_max);
        tallest_all = std::max(tallest_all, tallest);
    }
    std::fprintf(stderr, "[count] rock_sections %d tallest %.2f\n", rock_sections, tallest_all);
    CHECK(rock_sections > 0);
}

TEST_CASE("grading case 2: a cliff (gradient 1.6, 58 degrees) becomes a tunnel with portals, never stacked walls or a bare cliff") {
    auto c = make_case("over_height_cliff");
    const Tally t = tally(*c);
    CHECK(t.refuse == 0);
    CHECK(t.tunnels > 20);
    CHECK(c->roads[0].portals.size() >= 2);
    // without the steep hill nothing is flagged
    auto flat = make_case("cutting");
    const Tally f = tally(*flat);
    CHECK(f.rock == 0);
    CHECK(f.structure == 0);
    CHECK(f.tunnels == 0);
    CHECK(f.bridges == 0);
}

TEST_CASE("grading case 3: two roads at different levels share ONE wall, built by the lower road; the upper road's side builds nothing") {
    auto c = make_case("adjacent_levels");  // lower road y = 0 (z 20), upper road y = 20 (z 28)
    int lower_shared = 0, upper_supported = 0, lower_walls = 0, upper_walls = 0;
    for (const RoadSample& s : c->roads[0].samples) {
        lower_shared += s.pl[0].shared;
        lower_walls += s.pl[0].type == SectionType::WallSlope;
    }
    for (const RoadSample& s : c->roads[1].samples) {
        upper_supported += s.pl[1].type == SectionType::Supported;
        upper_walls += s.pl[1].type == SectionType::WallSlope;
    }
    CHECK(lower_shared > 30);
    CHECK(lower_walls > 30);
    CHECK(upper_supported > 30);
    CHECK(upper_walls == 0);  // the upper road adds no second wall on its side facing the lower one
    // the shared wall reaches the upper road's formation
    for (const RoadSample& s : c->roads[0].samples)
        if (s.pl[0].shared) {
            CHECK(s.pl[0].wall_top == doctest::Approx(28 - c->params.formation_drop).epsilon(0.02));
            break;
        }
}

TEST_CASE("grading case 3: a free road end ends in a designed run-out: no cliff, no pit, cut and fill volumes reported") {
    for (const char* name : {"adjacent_levels", "embankment_end", "dual_pair", "side_hill_realistic", "cutting"}) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Graded g = grade_region(*c);
        double worst_step = 0, worst_pit = 0, cut_vol = 0, fill_vol = 0;
        int n = 0;
        std::string where;
        struct WP { double x, y, h, sg, lo, hi; };
        std::vector<WP> wallpts;  // the wall meshes of every road (headwalls and wings included): a wall face is a step the mesh covers
        for (const SampledRoad& rr : c->roads)
            for (const WallRun& wr : wall_runs(rr, c->ground, c->params))
                for (const WallPoint& q : wr.pts) wallpts.push_back({q.x, q.y, q.h, wr.side == 'L' ? 1.0 : -1.0, wr.lo, wr.hi});
        auto in_wall_mesh = [&](double x, double y) {
            for (const WP& q : wallpts) {
                const double dx = x - q.x, dy = y - q.y;
                if (dx * dx + dy * dy > 9.0) continue;
                const double lat = (-dx * std::sin(q.h) + dy * std::cos(q.h)) * q.sg, al = dx * std::cos(q.h) + dy * std::sin(q.h);
                if (std::abs(al) <= 1.5 && lat >= q.lo - 0.75 && lat <= q.hi + 0.75) return true;
            }
            return false;
        };
        for (std::size_t ri = 0; ri < c->roads.size(); ++ri) {
            const SampledRoad& r = c->roads[ri];
            for (const bool back : {false, true}) {
                const RoadSample& E = back ? r.samples.back() : r.samples.front();
                if (E.br || E.tu) continue;
                const double dx = std::cos(E.h) * (back ? 1 : -1), dy = std::sin(E.h) * (back ? 1 : -1);
                const double zf = E.z - c->params.formation_drop;
                for (double a = 0.5; a <= 40; a += 0.5)
                    for (double l = -(r.half_width + 25); l <= r.half_width + 25; l += 0.5) {
                        const double x = E.x + dx * a - dy * l, y = E.y + dy * a + dx * l;
                        if (other_road_near(*c, ri, x, y, 1.0)) continue;  // only another road's own tarmac edge is not this end's ground
                        if (x < g.t.x0 + 2 || y < g.t.y0 + 2 || x > g.t.x0 + (g.t.nx - 3) * 0.5 || y > g.t.y0 + (g.t.ny - 3) * 0.5) continue;
                        ++n;
                        if (in_wall_mesh(x, y)) continue;
                        for (const auto& d : {std::pair<double, double>{0.5, 0}, std::pair<double, double>{0, 0.5}}) {
                            if (in_wall_mesh(x + d.first, y + d.second)) continue;  // the neighbour is on the wall face
                            const double st = std::abs(g.at(x + d.first, y + d.second) - g.at(x, y));
                            if (st > worst_step) { worst_step = st; where = std::string(name) + " step at " + std::to_string(x) + "," + std::to_string(y); }
                        }
                        const double gg = g.at(x, y), nat = c->ground(x, y), dz = gg - nat;
                        (dz < 0 ? cut_vol : fill_vol) += std::abs(dz) * 0.25;
                        // formation here: the road's grade carried on past the end plane (the ground eases toward it under the decay window)
                        const RoadSample& E2 = back ? r.samples[r.samples.size() - 2] : r.samples[1];
                        const double zloc = zf + (E.z - E2.z) / std::max(1e-6, std::hypot(E.x - E2.x, E.y - E2.y)) * a;
                        if (gg < std::min(nat, std::min(zf, zloc)) - 0.3 && !in_wall_mesh(x, y)) {  // 0.3 m: the toe roll-over of an end slope dips a quarter of its height window (up to 1.7 m on a 1:1 hillside) below its own surface
                            const double pit = std::min(nat, std::min(zf, zloc)) - gg;
                            if (pit > worst_pit) { worst_pit = pit; where = std::string(name) + " pit at " + std::to_string(x) + "," + std::to_string(y); }
                        }
                    }
            }
        }
        if (verbose()) std::fprintf(stderr, "[free ends] %-22s cut %.0f m3 fill %.0f m3 past the end planes (within 40 m x 25 m beside)\n", name, cut_vol, fill_vol);
        CHECK(n > 500);
        CHECK_MESSAGE(worst_step <= 0.74, name << ": steepest step per 0.5 m texel past a free end " << worst_step << " m at " << where << " (the round 8 number is 0.74)");
        CHECK_MESSAGE(worst_pit <= 0.2, name << ": a pit " << worst_pit << " m below both natural ground and formation within 40 m x 25 m of an end plane: " << where);
    }
}

TEST_CASE("grading: Auto structure rule reports required bridge and tunnel spans from the plan (no slope, wall or rock face daylights)") {
    auto bridge = make_case("bridge_valley");
    const auto b = required_structures(bridge->roads[0], bridge->ground, bridge->params);
    REQUIRE(b.size() == 1);
    CHECK(b[0].kind == StructureKind::Bridge);
    CHECK(b[0].last > b[0].first);
    auto tunnel = make_case("tunnel_curved_grade");
    const auto t = required_structures(tunnel->roads[0], tunnel->ground, tunnel->params);
    REQUIRE(t.size() == 1);
    CHECK(t[0].kind == StructureKind::Tunnel);
    int tu = 0;
    for (const RoadSample& s : tunnel->roads[0].samples) tu += s.tu;
    CHECK(tu == t[0].last - t[0].first + 1);
    auto flat = make_case("straight_crossfall");
    CHECK(required_structures(flat->roads[0], flat->ground, flat->params).empty());
    // a 40 degree side hill needs a rock face over 12 m (rock_face_max, answer B): it is a tunnel
    auto steep = make_case("stress_gradient_085");
    const auto st = required_structures(steep->roads[0], steep->ground, steep->params);
    REQUIRE(st.size() == 1);
    CHECK(st[0].kind == StructureKind::Tunnel);
    CHECK(refused_stretches(steep->roads[0], steep->ground, steep->params).empty());
}

TEST_CASE("grading: authored structure spans are the truth, whatever the ground says") {
    auto c = make_case("straight_crossfall");  // plain ground: Auto finds no structure
    SampledRoad r = c->roads[0];
    for (std::size_t i = 40; i <= 60; ++i) r.samples[i].tu = true;
    for (std::size_t i = 80; i <= 90; ++i) r.samples[i].br = true;
    classify_road(r, c->ground, c->params, StructureMode::Authored);
    CHECK(r.samples[40].portal);
    CHECK(r.samples[60].portal);
    CHECK_FALSE(r.samples[50].portal);
    CHECK(r.portals == std::vector<int>{40, 60});
    CHECK(r.samples[85].br);
    CHECK_FALSE(r.samples[85].tu);
    CHECK_FALSE(r.samples[10].br);
}

TEST_CASE("grading: portal approaches are slopes with a short wing wall, not 24 m slabs") {
    auto c = make_case("tunnel_curved_grade");
    const SampledRoad& r = c->roads[0];
    int first = -1;
    for (std::size_t i = 0; i < r.samples.size(); ++i)
        if (r.samples[i].tu) { first = static_cast<int>(i); break; }
    REQUIRE(first > 12);
    int wall_before = 0;
    double len = 0;
    for (int i = first - 1; i >= 0 && r.samples[static_cast<std::size_t>(i)].pl[0].type == SectionType::WallSlope && r.samples[static_cast<std::size_t>(i)].pl[0].wall_h >= 0.35; --i) {
        ++wall_before;
        len += std::hypot(r.samples[static_cast<std::size_t>(i)].x - r.samples[static_cast<std::size_t>(i + 1)].x, r.samples[static_cast<std::size_t>(i)].y - r.samples[static_cast<std::size_t>(i + 1)].y);
    }
    CHECK(wall_before >= 2);
    CHECK(len <= 2 * c->params.wall_cap / c->params.wall_end_rate + 4);  // the wing's own taper (2 H / wall_end_rate) plus a sample or two
    CHECK(r.samples[static_cast<std::size_t>(first - 1)].pl[0].wall_h > 1.0);  // a real wall at the headwall
    CHECK(r.samples[static_cast<std::size_t>(first - wall_before - 3)].pl[0].type != SectionType::WallSlope);  // slope beyond the wing
}

TEST_CASE("grading: a cutting has a shallow ditch at its toe, fading out toward a free end; width / depth 0 disables it") {
    auto c = make_case("cutting_toe");
    const Graded g = grade_region(*c);
    const RoadSample* mid = nullptr;
    for (const RoadSample& s : c->roads[0].samples)
        if (std::abs(s.x - 100) < 1.1) { mid = &s; break; }
    REQUIRE(mid != nullptr);
    const double hw = c->roads[0].half_width, zf = mid->z - c->params.formation_drop;
    const double e_mid = c->params.verge + c->params.toe_ditch_width / 2;
    const double y = mid->y + hw + e_mid;
    CHECK(g.at(mid->x, y) < zf - 0.1);
    CHECK(g.at(mid->x, y) > zf - 0.4);
    CHECK(g.at(mid->x, mid->y + hw + c->params.verge + c->params.toe_ditch_width + 3.0) > zf + 0.8);
    GradingParams none = c->params;
    none.toe_ditch_depth = 0;
    std::vector<SampledRoad> roads2 = c->roads;
    const std::vector<GradingRoad> prep2 = prepare_grading_roads(roads2, c->ground, none);
    std::vector<float> h0(g.h.size());
    grade_tile_into(prep2, none, g.t, g.base.data(), h0.data());
    Graded g0 = g;
    g0.h = h0;
    CHECK(g0.at(mid->x, y) >= zf - 0.02);
}

TEST_CASE("grading: slope tops and toes are rolled over by the section itself (no relaxation pass)") {
    auto c = make_case("cutting");
    const Graded g = grade_region(*c);
    GradingParams sharp = c->params;
    sharp.round_daylight = 0;
    sharp.round_hinge = 0;
    std::vector<SampledRoad> roads2 = c->roads;
    const std::vector<GradingRoad> prep2 = prepare_grading_roads(roads2, c->ground, sharp);
    std::vector<float> hs(g.h.size());
    grade_tile_into(prep2, sharp, g.t, g.base.data(), hs.data());
    double max_dip = 0;
    std::size_t differ = 0;
    for (std::size_t o = 0; o < g.h.size(); ++o) {
        const double d = static_cast<double>(g.h[o]) - hs[o];
        max_dip = std::max(max_dip, std::abs(d));
        differ += std::abs(d) > 1e-6;
    }
    CHECK(differ > 100);
    CHECK(max_dip < c->params.round_daylight / 2 + 0.3);
    const SampledRoad& r = c->roads[0];
    const RoadSample& s = r.samples[r.samples.size() / 2];
    auto worst2 = [&](const Graded& q) {
        double w = 0;
        for (double d = r.half_width + c->params.verge + c->params.toe_ditch_width + 1; d < r.half_width + 30; d += 0.5) {
            auto h = [&](double e) { return q.at(s.x, s.y + e); };
            w = std::max(w, std::abs(h(d - 0.5) - 2 * h(d) + h(d + 0.5)));
        }
        return w;
    };
    Graded sh = g;
    sh.h = hs;
    CHECK(worst2(g) < worst2(sh));
}

TEST_CASE("grading: a slope that meets a neighbouring road's earthworks needs no wall; the same road alone does") {
    auto c = make_case("steep_pair");  // level roads at y = 0 and y = 15 cut into a 0.52 hillside
    int inner0 = 0, outer0 = 0, inner1 = 0, outer1 = 0;
    auto holds = [](const SidePlan& pl) { return pl.type == SectionType::WallSlope || pl.type == SectionType::RockFace; };  // a wall or (on the steepest stretch) a rock face
    // the neighbour earthwork exists only where neither road is on a structure there (a tunnel / bridge leaves the other road alone with its hillside: 3 m wall limit, answer B)
    auto bare = [&](std::size_t i) { for (int r = 0; r < 2; ++r) { const std::size_t a = i > 8 ? i - 8 : 0, b = std::min(i + 8, c->roads[static_cast<std::size_t>(r)].samples.size() - 1); for (std::size_t k = a; k <= b; ++k) if (c->roads[static_cast<std::size_t>(r)].samples[k].br || c->roads[static_cast<std::size_t>(r)].samples[k].tu) return false; } return true; };
    for (std::size_t i = 0; i < c->roads[0].samples.size(); ++i) { const RoadSample& s = c->roads[0].samples[i]; if (bare(i)) inner0 += holds(s.pl[0]); outer0 += holds(s.pl[1]); }
    for (std::size_t i = 0; i < c->roads[1].samples.size(); ++i) { const RoadSample& s = c->roads[1].samples[i]; if (bare(i)) inner1 += holds(s.pl[1]); outer1 += holds(s.pl[0]); }
    CHECK(inner0 == 0);
    CHECK(inner1 == 0);
    CHECK(outer0 > 15);  // a fill wall is at most 3 m now (answer B): the downhill side of the lower road holds a wall only where the 3 m wall plus slope daylights
    CHECK(outer1 > 30);
}


// Tunnel table and bore probes: the tunnel code is unchanged since the port; the case inputs still carry its expected table.
TEST_CASE("grading: tunnel table and bore probes match the prototype") {
    int tunnels = 0, probes_in = 0, probes_out = 0;
    for (const char* name : {"tunnel_curved_grade"}) {  // the other cases have no bore in the prototype output, and the plan may now propose one (over_height_cliff)
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const json& tj = c->g["tunnel"];
        const std::vector<TunnelVolume> vols = tunnel_volumes(c->roads, c->params);
        REQUIRE(vols.size() == tj["vols"].size());
        for (std::size_t i = 0; i < vols.size(); ++i) {
            CHECK(vols[i].road == tj["vols"][i]["road"].get<int>());
            CHECK(vols[i].a == tj["vols"][i]["a"].get<int>());
            CHECK(vols[i].b == tj["vols"][i]["b"].get<int>());
            CHECK(static_cast<int>(vols[i].st.size()) == tj["vols"][i]["n"].get<int>());
        }
        tunnels += static_cast<int>(vols.size());
        std::vector<float> data;
        const int rows = pack_tunnels(data, 64, vols, c->params);
        const int width = tunnel_table_width(c->params);
        CHECK(width == tj["width"].get<int>());
        REQUIRE(rows == tj["rows"].get<int>());
        const std::size_t cnt = static_cast<std::size_t>(rows) * static_cast<std::size_t>(width) * 4;
        REQUIRE(cnt == tj["data"].size());
        double worst = 0;
        for (std::size_t i = 0; i < cnt; ++i) worst = std::max(worst, std::abs(static_cast<double>(data[i]) - tj["data"][i].get<double>() * 1e-4));
        CHECK_MESSAGE(worst < 1e-4, "table differs by " << worst);
        int wrong = 0;
        for (const json& pj : tj["probes"]) {
            const bool got = in_bore(data.data(), width, rows, pj[0], pj[1], pj[2], c->params);
            wrong += got != (pj[3].get<int>() != 0);
            (got ? probes_in : probes_out)++;
        }
        CHECK_MESSAGE(wrong == 0, wrong << " bore probes differ");
    }
    CHECK(tunnels >= 1);
    CHECK(probes_in > 50);
    CHECK(probes_out > 50);
}

TEST_CASE("grading invariants: tunnel bore clear and step at the portal plane") {
    auto c = make_case("tunnel_curved_grade");
    const Graded g = grade_region(*c);
    const GradingParams& p = c->params;
    const std::vector<TunnelVolume> vols = tunnel_volumes(c->roads, p);
    REQUIRE(vols.size() == 1);
    std::vector<float> data;
    const int rows = pack_tunnels(data, 64, vols, p);
    const int width = tunnel_table_width(p);
    auto discard = [&](double x, double y, double up) { return in_bore(data.data(), width, rows, x, y, up, p); };
    const double off = p.tunnel.lining + p.tunnel.margin;
    Hit bore, step;
    for (const TunnelVolume& v : vols) {
        const TunnelProfile& pr = v.prof;
        const double W = pr.W, hw = c->roads[static_cast<std::size_t>(v.road)].half_width;
        // (a) the discard volume is complete along the bore (every station, between stations, curved bends)
        for (std::size_t k = 0; k + 1 < v.st.size(); ++k)
            for (const double f : {0.03, 0.25, 0.5, 0.75, 0.97}) {
                const TunnelStation &a = v.st[k], &b = v.st[k + 1];
                const double x = a.x + (b.x - a.x) * f, y = a.y + (b.y - a.y) * f, z = a.z + (b.z - a.z) * f;
                const double h = std::atan2(b.y - a.y, b.x - a.x), lx = -std::sin(h), ly = std::cos(h);
                for (const double q : {0.0, W * 0.5, W - 0.05, -(W - 0.05)})
                    for (const double rel : {0.05, tunnel_roof(pr, std::abs(q)) - 0.05}) {
                        ++bore.total;
                        if (!discard(x + lx * q, y + ly * q, z + rel)) bore.bad(1, "point inside the bore not discarded");
                    }
                ++bore.total;
                if (discard(x, y, z + tunnel_roof(pr, 0, off) + 0.3)) bore.bad(1, "discard reaches above the crown");
                ++bore.total;
                if (discard(x + lx * (W + off + 0.3), y + ly * (W + off + 0.3), z + 2)) bore.bad(1, "discard reaches beside the bore");
            }
        // (b) ground: every terrain point whose height lies inside the bore volume is discarded; none in front of the plane
        for (const PortalPlaneQ& q : portal_planes(v, hw)) {
            for (double al = -3; al <= 3; al += 0.25)
                for (double la = -(W + off + 1); la <= W + off + 1; la += 0.25) {
                    const double x = q.p->x + q.nx * al + q.lx * la, y = q.p->y + q.ny * al + q.ly * la, gg = g.at(x, y);
                    const double rel = gg - q.p->z, roof_o = tunnel_roof(pr, std::min(std::abs(la), W + off), off);
                    const bool inside = al > 0.1 && std::abs(la) <= W + off - 0.1 && rel >= -p.tunnel.floor_depth + 0.3 && rel <= roof_o - 0.3;
                    ++bore.total;
                    if (inside && !discard(x, y, gg)) bore.bad(1, "ground inside the bore left undiscarded");
                    else if (!inside && al < -0.05 && std::abs(la) <= W && discard(x, y, gg)) bore.bad(1, "discard reaches in front of the portal plane");
                }
        }
        // tunnel_step_at_portal: natural by planeC + one texel diagonal behind the plane; formation in front of it
        const double nat = 0.75 /* the portal plane overshoot, kPlaneOver in grading.cpp */ + std::sqrt(2.0) * 0.5 + 0.05;
        for (const PortalPlaneQ& q : portal_planes(v, hw)) {
            for (double la = -(hw + 1.5); la <= hw + 1.5 + 1e-9; la += 0.25) {
                for (double al = nat; al <= p.tunnel.head_t + 1e-9; al += 0.25) {
                    const double x = q.p->x + q.nx * al + q.lx * la, y = q.p->y + q.ny * al + q.ly * la;
                    ++step.total;
                    const double d = std::abs(g.at(x, y) - c->ground(x, y));
                    if (d > 0.3) step.bad(d, "ground not back at natural behind the portal plane");
                }
                if (std::abs(la) > hw) continue;
                for (double al = -4; al <= 0; al += 0.25) {
                    const double x = q.p->x + q.nx * al + q.lx * la, y = q.p->y + q.ny * al + q.ly * la;
                    ++step.total;
                    const double d = g.at(x, y) - (q.p->z - p.formation_drop);
                    if (std::abs(d) > 0.15) step.bad(std::abs(d), "ground off formation in front of the portal plane, al " + std::to_string(al) + " la " + std::to_string(la) + " at " + std::to_string(x) + "," + std::to_string(y) + " ground " + std::to_string(g.at(x, y)));
                }
            }
        }
    }
    CHECK_MESSAGE(bore.count == 0, "tunnel_bore_clear: " << bore.count << "/" << bore.total << " bad: " << bore.worst);
    CHECK_MESSAGE(step.count == 0, "tunnel_step_at_portal: " << step.count << "/" << step.total << " bad, worst " << step.worst_v << " " << step.worst);
    CHECK(bore.total > 1000);
    CHECK(step.total > 100);
}

// RoadGraph adapter
TEST_CASE("grading adapter: edge sampling follows the centreline, grade and structure spans") {
    Edge e;
    Clothoid c;
    c.heading0 = 0;
    c.k0 = 0;
    c.dk = 0;
    c.length = 200;
    e.horizontal.spans.push_back(c);
    e.vertical = VerticalProfile::build({0, 200}, {10, 14}, {});
    e.structure.push_back({61.3, 120.7, StructureKind::Tunnel});
    e.structure.push_back({150, 170, StructureKind::Bridge});
    const GradingParams p;
    const SampledRoad r = sample_edge_for_grading(e, "t", 5, false, 0, p);
    REQUIRE(r.samples.size() > 90);
    CHECK(r.samples.front().s == 0);
    CHECK(r.samples.back().s == doctest::Approx(200));
    double max_step = 0;
    for (std::size_t i = 1; i < r.samples.size(); ++i) {
        CHECK(r.samples[i].s > r.samples[i - 1].s);
        max_step = std::max(max_step, r.samples[i].s - r.samples[i - 1].s);
    }
    CHECK(max_step <= p.sample_step + 1e-9);
    for (const RoadSample& s : r.samples) {
        CHECK(s.x == doctest::Approx(s.s));
        CHECK(s.y == doctest::Approx(0).epsilon(1e-9));
        CHECK(s.z == doctest::Approx(10 + 0.02 * s.s));
        CHECK(s.br == (s.s >= 150 - 1e-6 && s.s <= 170 + 1e-6));
        CHECK(s.tu == (s.s >= 61.3 - 1e-6 && s.s <= 120.7 + 1e-6));
    }
    // stations sit exactly on the span boundaries, so portals are where the structure meshes put them
    bool a = false, b = false;
    for (const RoadSample& s : r.samples) { a = a || std::abs(s.s - 61.3) < 1e-9; b = b || std::abs(s.s - 120.7) < 1e-9; }
    CHECK(a);
    CHECK(b);
    // a bend: station spacing tightens so heading changes by at most about 0.05 rad per step
    Edge bend = e;
    bend.structure.clear();
    bend.horizontal.spans[0].k0 = 1.0 / 30;
    const SampledRoad rb = sample_edge_for_grading(bend, "t", 5, false, 0, p);
    for (std::size_t i = 1; i < rb.samples.size(); ++i) CHECK(std::abs(rb.samples[i].h - rb.samples[i - 1].h) <= 0.05 + 1e-9);
    CHECK(rb.samples.back().h == doctest::Approx(200.0 / 30));
}

TEST_CASE("grading adapter: graph roads grade with the region pack and honour authored structures") {
    auto pack = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(pack, pack.error);
    const GradingParams p = GradingParams::from_rules(pack->grading);
    CHECK(p.batter == doctest::Approx(2.0));
    CHECK(p.wall_start == doctest::Approx(12.0));
    CHECK(p.tunnel.clear_height == doctest::Approx(5.5));
    RoadGraph g;
    g.set_region(std::make_shared<RegionPack>(*pack));
    CommandStack<RoadGraph> st(g);
    DrawRoadSpec spec;
    spec.start.pos = {0, 0, 20};
    spec.end.pos = {240, 0, 20};
    spec.road_type = "b_road";
    REQUIRE(st.execute(make_draw_road(spec)));
    const EdgeId id = g.edges().begin()->first;
    REQUIRE(st.execute(make_set_structure_span(id, 100, 140, StructureKind::Bridge)));
    std::vector<SampledRoad> roads = sample_graph_for_grading(g, p);
    REQUIRE(roads.size() == 1);
    // half width = half of the lane cross-section: b_road one-way-less two-way = 2 x (3.25 + 0.15 + 2.0)
    CHECK(roads[0].half_width == doctest::Approx(5.4));
    CHECK(roads[0].type_id == "b_road");
    // gentle cross slope: left (y > 0) is up. Ground at the road is 20 + 0.1 y.
    auto ground = [](double, double y) { return 20 + 0.1 * y; };
    classify_road(roads[0], ground, p, StructureMode::Authored);
    int br = 0;
    for (const RoadSample& s : roads[0].samples) br += s.br;
    CHECK(br > 15);
    CHECK(roads[0].samples[10].pl[0].type != SectionType::WallSlope);
    // the road is ground-level: graded surface is the road's formation under the carriageway
    const std::vector<GradingRoad> prepared = prepare_grading_roads(roads, ground, p);
    REQUIRE(prepared.size() == 1);
    const TileSpec t{40, -20, 64, 64, 0.5};
    const GradedTile gt = grade_tile_smooth(prepared, p, t, GroundFn(ground));
    const std::size_t o = static_cast<std::size_t>(32 * 64 + 20);  // (x = 50, y = -4)... inside the carriageway
    CHECK(gt.footprint[o] == 1);
    CHECK(gt.height[o] == doctest::Approx(20 - p.formation_drop).epsilon(1e-6));
    // under the bridge the ground is natural, but never above the deck's underside (formation - under_deck): the ground here is level with the road, so it is cleared
    const TileSpec tb{110, -10, 40, 40, 0.5};
    const std::vector<float> nb = sample_natural_tile(GroundFn(ground), tb);
    const GradedTile gb = grade_tile_smooth(prepared, p, tb, GroundFn(ground));
    const std::size_t m = static_cast<std::size_t>(20 * 40 + 20);
    CHECK(gb.height[m] == doctest::Approx(std::min<double>(nb[m], 20 - p.formation_drop - p.under_deck)));
    // a graph without a region pack, or with unknown road types, yields no roads
    RoadGraph bare;
    CHECK(sample_graph_for_grading(bare, p).empty());
}


// grading.h, render_mesh.h and structure_mesh.h share cp::TileKey (tile_key.h): they must coexist in one translation unit.
#include "cp/render_mesh.h"
#include "cp/structure_mesh.h"
TEST_CASE("grading: shares cp::TileKey with render_mesh.h and structure_mesh.h; tile keys address 20 km+ maps") {
    const TileSpec t = tile_spec(TileKey{2, -3}, 128, 0.5);
    CHECK(t.x0 == 128.0);
    CHECK(t.y0 == -192.0);
    const TileSpec far = tile_spec({40000, -30000}, 128, 0.5);
    CHECK(far.x0 == 2560000.0);
    CHECK(far.y0 == -1920000.0);
    CHECK(far.nx == 128);
}

TEST_CASE("grading: no roads leaves natural ground untouched and the tile call is deterministic") {
    const TileSpec t{100, 200, 64, 48, 0.5};
    auto ground = [](double x, double y) { return 0.1 * x + 0.05 * y; };
    const std::vector<float> nat = sample_natural_tile(ground, t);
    const GradedTile a = grade_tile({}, GradingParams{}, t, nat);
    CHECK(a.height == nat);
    CHECK(std::count(a.footprint.begin(), a.footprint.end(), 1) == 0);
    auto c = make_case("tunnel_curved_grade");
    const TileSpec t2 = golden_tile(c->g["tiles"][0]);
    const std::vector<float> n2 = sample_natural_tile(c->ground, t2);
    CHECK(grade_tile(c->prepared, c->params, t2, n2).height == grade_tile(c->prepared, c->params, t2, n2).height);
}

TEST_CASE("grading: footprint mask covers the carriageway and nothing far from roads") {
    auto c = make_case("straight_crossfall");
    const Graded g = grade_region(*c);
    const SampledRoad& r = c->roads[0];
    for (std::size_t i = 4; i + 4 < r.samples.size(); i += 5) {
        const RoadSample& s = r.samples[i];
        const int ti = static_cast<int>(std::lround((s.x - g.t.x0) / 0.5)), tj = static_cast<int>(std::lround((s.y - g.t.y0) / 0.5));
        CHECK(g.fp[static_cast<std::size_t>(tj * g.t.nx + ti)] == 1);
    }
    CHECK(g.fp[0] == 0);
}

TEST_CASE("grading: performance of a 256 x 256 tile with 10 roads (informational)") {
    auto c = make_case("crossing_and_ends");
    std::vector<SampledRoad> roads;
    for (int k = 0; k < 5; ++k)
        for (const SampledRoad& r : c->roads) {
            SampledRoad q = r;
            for (RoadSample& s : q.samples) { s.x += 14.0 * k; s.y += 9.0 * k; }
            roads.push_back(std::move(q));
        }
    for (SampledRoad& r : roads) classify_road(r, c->ground, c->params, StructureMode::Auto);
    const auto t_plan0 = std::chrono::steady_clock::now();
    const std::vector<GradingRoad> prepared = prepare_grading_roads(roads, c->ground, c->params);
    const double plan_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_plan0).count();
    CHECK(roads.size() == 10);
    const TileSpec t{20, -30, 256, 256, 0.5};
    const std::vector<float> nat = sample_natural_tile(c->ground, t);
    std::vector<float> out(nat.size());
    std::vector<std::uint8_t> fp(nat.size());
    GradeWorkspace ws;
    grade_tile_into(prepared, c->params, t, nat.data(), out.data(), fp.data(), ws);  // warm up
    const int reps = 5;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; ++i) grade_tile_into(prepared, c->params, t, nat.data(), out.data(), fp.data(), ws);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / reps;
    std::fprintf(stderr, "[grading perf] 10 roads: plan %.1f ms; 256x256 tile raster %.2f ms\n", plan_ms, ms);
    CHECK(ms < 2000);
    CHECK(plan_ms < 20000);
    CHECK(std::count(fp.begin(), fp.end(), 1) > 1000);
}

TEST_CASE("grading: region pack carries and validates the round 10 grading rules") {
    auto pack = load_region_pack_by_id(CP_DATA_DIR, "uk");
    REQUIRE_MESSAGE(pack, pack.error);
    const GradingRules& g = pack->grading;
    CHECK(g.batter == doctest::Approx(2.0));
    CHECK(g.verge == doctest::Approx(1.5));
    CHECK(g.wall_thickness == doctest::Approx(1.5));
    CHECK(g.wall_max_height == doctest::Approx(3.0));  // photos 46, 05, 03, 53: 2 to 3 m
    CHECK(g.wall_min_height == doctest::Approx(1.0));
    CHECK(g.wall_end_rate == doctest::Approx(0.45));
    CHECK(g.rock_face_max == doctest::Approx(12.0));  // owner answer B: photos 04, 98, 100 show 9 to 12 m
    CHECK(g.toe_ditch_depth == doctest::Approx(0.4));
    const GradingParams p = GradingParams::from_rules(g);
    CHECK(p.wall_max_height == doctest::Approx(3.0));
    CHECK(p.tunnel.clear_height == doctest::Approx(5.5));
    const StructureRules& s = pack->structures;
    CHECK(s.wall_face_thickness == doctest::Approx(0.4));
    const GradingRules d;
    const std::string roads = R"({"road_types":[]})";
    auto plain = parse_region_pack(pack->lane_types, R"({"id":"t","driving_side":"left","speed_unit":"kph"})", roads);
    if (plain) CHECK(plain->grading.wall_cap == doctest::Approx(d.wall_cap));
    auto bad = parse_region_pack(pack->lane_types, R"({"id":"t","driving_side":"left","speed_unit":"kph","grading":{"batter":0}})", roads);
    CHECK_FALSE(bad);
    auto bad2 = parse_region_pack(pack->lane_types, R"({"id":"t","driving_side":"left","speed_unit":"kph","grading":{"wall_end_rate":0}})", roads);
    CHECK_FALSE(bad2);
}


// =============================================================================================
// Round 10 gates: the ground is the same for any tile or block size, on real fixtures; one rule across roads, whatever the list order
// =============================================================================================
#include "cp/layout_io.h"
#include "scene_fixture.h"

namespace {

// A graph fixture graded over its whole extent: the one-call build, and the same area in blocks of 32, 64, 128 and 256 m.
struct GraphGrade {
    std::vector<SampledRoad> roads;
    std::vector<GradingRoad> prepared;
    GradingParams p;
    TileSpec whole;
    std::vector<float> base, h;
    std::vector<std::uint8_t> fp;
};

GraphGrade grade_graph(const RoadGraph& g, const GroundFn& ground, double margin = 70) {
    GraphGrade r;
    r.p = GradingParams::from_rules(g.region()->grading);
    r.roads = sample_graph_for_grading(g, r.p);
    for (SampledRoad& s : r.roads) classify_road(s, ground, r.p, StructureMode::Authored);
    r.prepared = prepare_grading_roads(r.roads, ground, r.p);
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    for (const SampledRoad& s : r.roads)
        for (const RoadSample& q : s.samples) {
            x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y);
        }
    r.whole = {std::floor((x0 - margin) * 2) / 2, std::floor((y0 - margin) * 2) / 2, 0, 0, 0.5};
    r.whole.nx = static_cast<int>(std::ceil((x1 + margin - r.whole.x0) * 2)) + 1;
    r.whole.ny = static_cast<int>(std::ceil((y1 + margin - r.whole.y0) * 2)) + 1;
    r.base = sample_natural_tile(ground, r.whole);
    r.h.assign(r.base.size(), 0.f);
    r.fp.assign(r.base.size(), 0);
    GradeWorkspace ws;
    grade_tile_into(r.prepared, r.p, r.whole, r.base.data(), r.h.data(), r.fp.data(), ws);
    return r;
}

long long blocks_differ(const GraphGrade& r, const GroundFn& ground, int block_m, double* worst) {
    const int cells = static_cast<int>(block_m / r.whole.res);
    long long diff = 0;
    *worst = 0;
    for (int j0 = 0; j0 < r.whole.ny; j0 += cells)
        for (int i0 = 0; i0 < r.whole.nx; i0 += cells) {
            TileSpec ts = r.whole;
            ts.x0 = r.whole.x0 + i0 * r.whole.res;
            ts.y0 = r.whole.y0 + j0 * r.whole.res;
            ts.nx = std::min(cells, r.whole.nx - i0);
            ts.ny = std::min(cells, r.whole.ny - j0);
            const std::vector<float> nat = sample_natural_tile(ground, ts);
            std::vector<float> out(nat.size());
            std::vector<std::uint8_t> fp(nat.size());
            GradeWorkspace ws;
            grade_tile_into(r.prepared, r.p, ts, nat.data(), out.data(), fp.data(), ws);
            for (int j = 0; j < ts.ny; ++j)
                for (int i = 0; i < ts.nx; ++i) {
                    const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(ts.nx) + static_cast<std::size_t>(i);
                    const std::size_t w = static_cast<std::size_t>(j0 + j) * static_cast<std::size_t>(r.whole.nx) + static_cast<std::size_t>(i0 + i);
                    const double d = std::abs(static_cast<double>(out[o]) - r.h[w]);
                    diff += d != 0.0;
                    diff += fp[o] != r.fp[w];
                    *worst = std::max(*worst, d);
                }
        }
    return diff;
}

// Rolling hills and a cross slope: cuts and fills of several metres under the fixture roads, wherever they are (the fixtures are authored at z = 0 or a few metres).
double hills(double x, double y) { return 0.12 * y + 3.0 * std::sin(x / 41.0) + 2.5 * std::sin(y / 33.0 + 0.7) + 1.5; }

}  // namespace

TEST_CASE("grading gate: the ground is identical for any tile or block size on the interchange, the Watton roundabout and a dual carriageway end (max texel difference 0.000 m)") {
    std::string err;
    const GroundFn ground = hills;
    struct Item { std::string name; std::unique_ptr<tools::Scene> sc; std::unique_ptr<LoadedLayout> lay; };
    std::vector<Item> items;
    {
        Item it;
        it.name = "interchange";
        it.sc = tools::build_scene("interchange", CP_DATA_DIR, err);
        REQUIRE_MESSAGE(it.sc, err);
        items.push_back(std::move(it));
    }
    {
        Item it;
        it.name = "watton_thetford_road_roundabout";
        it.lay = load_layout_file(std::string(CP_DATA_DIR) + "/layouts/ref/watton_thetford_road_roundabout.json", CP_DATA_DIR, err);
        REQUIRE_MESSAGE(it.lay, err);
        items.push_back(std::move(it));
    }
    for (Item& it : items) {
        const RoadGraph& g = it.sc ? it.sc->graph : it.lay->graph;
        const GraphGrade r = grade_graph(g, ground);
        INFO("fixture " << it.name << ": " << r.roads.size() << " roads, " << r.whole.nx << " x " << r.whole.ny << " texels");
        long long changed = 0;
        for (std::size_t o = 0; o < r.h.size(); ++o) changed += r.h[o] != r.base[o];
        CHECK_MESSAGE(changed > 1000, it.name << ": the fixture changes ground (" << changed << " texels)");
        for (const int block : {32, 64, 128, 256}) {
            double worst = 0;
            const long long diff = blocks_differ(r, ground, block, &worst);
            CHECK_MESSAGE(diff == 0, it.name << " block " << block << " m: " << diff << " texels differ from the one-call build, worst " << worst << " m");
        }
    }
    // the dual carriageway end and a free road end on a slope are the golden cases dual_pair / embankment_end / side_hill_realistic (see the tile test above): same gate
}

// A plan is made per road cluster by whoever asks (the WorldCache prepares the roads near a block, not the whole world): the plan, the ground and the wall geometry of a block
// must not depend on which other roads were handed in beyond the block's neighbourhood. The roads near each block (their ribbon within 60 m of it) are classified and
// prepared on their own, with no shared prepared plan, and compared with the one-call build.
namespace {
struct FnSampler final : GroundSampler {
    GroundFn fn;
    explicit FnSampler(GroundFn f) : fn(std::move(f)) {}
    double height(double x, double y) const override { return fn(x, y); }
};
// triangle count and area of the retaining-wall meshes built from one road's wall runs
void wall_mesh_totals(const std::vector<WallRun>& runs, const GroundFn& ground, std::size_t& tris, double& area) {
    std::vector<StructureWallRun> in;
    for (const WallRun& a : runs) {
        StructureWallRun r;
        r.side = a.side;
        r.cut = a.cut;
        r.shared = a.shared;
        r.portal = a.portal;
        r.lo = a.lo;
        r.hi = a.hi;
        for (const WallPoint& q : a.pts) r.pts.push_back({q.x, q.y, q.zTop, q.zBot, q.top, q.h});
        in.push_back(std::move(r));
    }
    const FnSampler gs(ground);
    const StructureMeshes m = build_retaining_walls(in, gs);
    tris = 0;
    area = 0;
    for (const auto& kv : m.meshes) {
        const WorldMesh& w = kv.second;
        tris += w.indices.size() / 3;
        for (std::size_t i = 0; i + 2 < w.indices.size(); i += 3) {
            const Vec3 &a = w.positions[w.indices[i]], &b = w.positions[w.indices[i + 1]], &c = w.positions[w.indices[i + 2]];
            const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
            const double cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx;
            area += 0.5 * std::sqrt(cx * cx + cy * cy + cz * cz);
        }
    }
}
}  // namespace

TEST_CASE("grading gate: a plan made only from the roads near a block gives the same ground and the same wall geometry as the plan of the whole world") {
    std::string err;
    const GroundFn ground = hills;
    struct Item { std::string name; std::unique_ptr<tools::Scene> sc; std::unique_ptr<LoadedLayout> lay; };
    std::vector<Item> items;
    {
        Item it;
        it.name = "interchange";
        it.sc = tools::build_scene("interchange", CP_DATA_DIR, err);
        REQUIRE_MESSAGE(it.sc, err);
        items.push_back(std::move(it));
    }
    {
        Item it;
        it.name = "watton_thetford_road_roundabout";
        it.lay = load_layout_file(std::string(CP_DATA_DIR) + "/layouts/ref/watton_thetford_road_roundabout.json", CP_DATA_DIR, err);
        REQUIRE_MESSAGE(it.lay, err);
        items.push_back(std::move(it));
    }
    for (Item& it : items) {
        const RoadGraph& g = it.sc ? it.sc->graph : it.lay->graph;
        const GraphGrade r = grade_graph(g, ground);
        REQUIRE(r.prepared.size() == r.roads.size());
        std::vector<std::vector<WallRun>> full;
        for (const SampledRoad& s : r.roads) full.push_back(wall_runs(s, ground, r.p));
        const int cells = 128;  // 64 m blocks
        long long diff = 0, wall_diff = 0, blocks = 0, wall_pts = 0, mesh_diff = 0, mesh_roads = 0;
        double worst = 0;
        for (int j0 = 0; j0 < r.whole.ny; j0 += cells)
            for (int i0 = 0; i0 < r.whole.nx; i0 += cells) {
                TileSpec ts = r.whole;
                ts.x0 = r.whole.x0 + i0 * r.whole.res;
                ts.y0 = r.whole.y0 + j0 * r.whole.res;
                ts.nx = std::min(cells, r.whole.nx - i0);
                ts.ny = std::min(cells, r.whole.ny - j0);
                const double bx0 = ts.x0 - 60, by0 = ts.y0 - 60, bx1 = ts.x0 + ts.nx * ts.res + 60, by1 = ts.y0 + ts.ny * ts.res + 60;
                std::vector<std::size_t> pick;
                for (std::size_t ri = 0; ri < r.roads.size(); ++ri) {
                    const Box2& b = r.prepared[ri].bbox;
                    if (!(b.x1 < bx0 || b.x0 > bx1 || b.y1 < by0 || b.y0 > by1)) pick.push_back(ri);
                }
                if (pick.empty()) continue;
                {   // the plan is made per road cluster (roads whose corridors overlap, transitively): the roads near the block and every road their plans can depend on
                    std::vector<char> in(r.roads.size(), 0);
                    for (const std::size_t ri : pick) in[ri] = 1;
                    for (bool grown = true; grown;) {
                        grown = false;
                        for (std::size_t a = 0; a < r.roads.size(); ++a) {
                            if (!in[a]) continue;
                            for (std::size_t b2 = 0; b2 < r.roads.size(); ++b2) {
                                if (in[b2]) continue;
                                const Box2 &x = r.prepared[a].bbox, &y = r.prepared[b2].bbox;
                                if (!(y.x1 < x.x0 || y.x0 > x.x1 || y.y1 < x.y0 || y.y0 > x.y1)) { in[b2] = 1; pick.push_back(b2); grown = true; }
                            }
                        }
                    }
                    std::sort(pick.begin(), pick.end());
                }
                ++blocks;
                std::vector<SampledRoad> sub;
                for (const std::size_t ri : pick) sub.push_back(r.roads[ri]);
                for (SampledRoad& s : sub) classify_road(s, ground, r.p, StructureMode::Authored);
                const std::vector<GradingRoad> prep = prepare_grading_roads(sub, ground, r.p);
                const std::vector<float> nat = sample_natural_tile(ground, ts);
                std::vector<float> out(nat.size());
                std::vector<std::uint8_t> fp(nat.size());
                GradeWorkspace ws;
                grade_tile_into(prep, r.p, ts, nat.data(), out.data(), fp.data(), ws);
                for (int j = 0; j < ts.ny; ++j)
                    for (int i = 0; i < ts.nx; ++i) {
                        const std::size_t o = static_cast<std::size_t>(j) * static_cast<std::size_t>(ts.nx) + static_cast<std::size_t>(i);
                        const std::size_t w = static_cast<std::size_t>(j0 + j) * static_cast<std::size_t>(r.whole.nx) + static_cast<std::size_t>(i0 + i);
                        const double d = std::abs(static_cast<double>(out[o]) - r.h[w]);
                        diff += d != 0.0 || fp[o] != r.fp[w];

                        worst = std::max(worst, d);
                    }
                // wall geometry: every point of the block's own wall runs (with a 5 m margin) matches the whole-world plan's point at the same place
                for (std::size_t k = 0; k < pick.size(); ++k) {
                    const std::vector<WallRun> runs = wall_runs(sub[k], ground, r.p);
                    for (const WallRun& a : runs)
                        for (const WallPoint& pa : a.pts) {
                            if (pa.x < ts.x0 - 5 || pa.x > ts.x0 + ts.nx * ts.res + 5 || pa.y < ts.y0 - 5 || pa.y > ts.y0 + ts.ny * ts.res + 5) continue;
                            ++wall_pts;
                            bool found = false;
                            for (const WallRun& f : full[pick[k]])
                                for (const WallPoint& pf : f.pts)
                                    if (pf.x == pa.x && pf.y == pa.y && pf.zTop == pa.zTop && pf.zBot == pa.zBot && pf.top == pa.top) found = true;
                            if (!found) ++wall_diff;
                        }
                    // the wall MESH of the road built from the block's plan: the same triangles and the same area as from the whole-world plan (round 14: walls per tile equal the one-call build)
                    std::size_t t1 = 0, t2 = 0;
                    double a1 = 0, a2 = 0;
                    wall_mesh_totals(runs, ground, t1, a1);
                    wall_mesh_totals(full[pick[k]], ground, t2, a2);
                    ++mesh_roads;
                    if (t1 != t2 || std::abs(a1 - a2) > 1e-6) ++mesh_diff;
                }
            }
        CHECK_MESSAGE(blocks > 3, it.name << ": " << blocks << " blocks");
        CHECK_MESSAGE(diff == 0, it.name << ": " << diff << " texels differ between the plan made for a block and the plan of the whole world, worst " << worst << " m");
        CHECK_MESSAGE(wall_diff == 0, it.name << ": " << wall_diff << " of " << wall_pts << " wall points differ");
        CHECK(mesh_roads > 3);
        CHECK_MESSAGE(mesh_diff == 0, it.name << ": " << mesh_diff << " of " << mesh_roads << " road wall meshes differ in triangle count or area");
    }
}

TEST_CASE("grading gate: one rule across roads: the plan, the ground and the walls do not depend on the order of the road list") {
    for (const char* name : {"adjacent_levels", "dual_pair", "steep_pair", "crossing_and_ends"}) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const Graded fwd = grade_region(*c);
        auto d = make_case(name);
        std::reverse(d->roads.begin(), d->roads.end());
        d->prepared = prepare_grading_roads(d->roads, d->ground, d->params);
        const Graded rev = grade_region(*d);
        REQUIRE(fwd.h.size() == rev.h.size());
        long long diff = 0;
        for (std::size_t o = 0; o < fwd.h.size(); ++o) diff += fwd.h[o] != rev.h[o];
        CHECK_MESSAGE(diff == 0, name << ": " << diff << " texels differ when the road list is reversed");
        const std::size_t n = c->roads.size();
        for (std::size_t ri = 0; ri < n; ++ri) {
            const auto wa = wall_runs(c->roads[ri], c->ground, c->params), wb = wall_runs(d->roads[n - 1 - ri], d->ground, d->params);
            REQUIRE(wa.size() == wb.size());
            for (std::size_t k = 0; k < wa.size(); ++k) {
                CHECK(wa[k].shared == wb[k].shared);
                REQUIRE(wa[k].pts.size() == wb[k].pts.size());
                for (std::size_t q = 0; q < wa[k].pts.size(); ++q) {  // every wall point: position and heights, not only the count
                    const WallPoint &pa = wa[k].pts[q], &pb = wb[k].pts[q];
                    CHECK(pa.x == pb.x);
                    CHECK(pa.y == pb.y);
                    CHECK(pa.zTop == pb.zTop);
                    CHECK(pa.zBot == pb.zBot);
                    CHECK(pa.top == pb.top);
                }
            }
        }
    }
}

TEST_CASE("grading case 3: no wall, headwall or wing runs past a free road end plane (strict, round 13: the end is a 1:2 batter, nothing stands past the plane)") {
    for (const char* name : kCases) {
        auto c = make_case(name);
        INFO("case " << std::string(name));
        const GradingParams& p = c->params;
        double worst = 0;
        std::string where;
        for (std::size_t ri = 0; ri < c->roads.size(); ++ri) {
            const SampledRoad& r = c->roads[ri];
            for (const bool back : {false, true}) {
                const RoadSample& E = back ? r.samples.back() : r.samples.front();
                if (E.br || E.tu) continue;
                const double dx = std::cos(E.h) * (back ? 1 : -1), dy = std::sin(E.h) * (back ? 1 : -1);  // outward, past the end plane
                for (const WallRun& wr : wall_runs(r, c->ground, p)) {
                    for (const WallPoint& q : wr.pts) {
                        const double lat = -(q.x - E.x) * dy + (q.y - E.y) * dx;
                        if (std::abs(lat) > r.half_width + 25) continue;
                        const double past = (q.x - E.x) * dx + (q.y - E.y) * dy;
                        if (past > worst) { worst = past; where = std::string(name) + " road " + std::to_string(ri) + " wall point " + std::to_string(past) + " m past the end plane at " + std::to_string(q.x) + "," + std::to_string(q.y); }
                    }
                }
            }
        }
        if (std::getenv("CP_DUMP_RUNS")) std::fprintf(stderr, "PAST %s worst %.2f\n", name, worst);
        CHECK_MESSAGE(worst <= 0.0, name << ": " << where);
    }
}

TEST_CASE("grading case 2: a portal headwall wing stands in the portal plane wherever the portal meets a cut face; its mesh top is the retained ground behind it plus the parapet from region data (round 14d)") {
    // Rule (docs/progress/grade-r14/HANDOFF.md, photos 20, 21, 28, 29: a portal headwall is the retained cut, its top follows the ground behind it plus a parapet).
    // Wing points are the wall points that lie in a portal plane beside the carriageway: |along| < 0.3 m of the portal station, further out than the road's half width.
    int wing_pts = 0, portals_seen = 0;
    double worst_over = 0, worst_under = 0, worst_parapet = 0;
    int not_flagged = 0;
    for (const char* name : kCases) {
        auto c = make_case(name);
        for (const SampledRoad& r : c->roads) {
            const auto runs = wall_runs(r, c->ground, c->params);
            for (const int pi : r.portals) {
                const RoadSample& s = r.samples[static_cast<std::size_t>(pi)];
                const std::size_t nb = static_cast<std::size_t>(pi > 0 && r.samples[static_cast<std::size_t>(pi - 1)].tu ? pi - 1 : pi + 1);
                if (nb >= r.samples.size()) continue;
                const RoadSample& b = r.samples[nb];
                const double ol = std::hypot(s.x - b.x, s.y - b.y);
                if (ol < 1e-6) continue;
                const double ox = (s.x - b.x) / ol, oy = (s.y - b.y) / ol;
                ++portals_seen;
                for (const WallRun& run : runs)
                    for (const WallPoint& w : run.pts) {
                        const double al = (w.x - s.x) * ox + (w.y - s.y) * oy, lat = std::abs((w.x - s.x) * -oy + (w.y - s.y) * ox);
                        if (std::abs(al) > 0.3 || lat <= r.half_width) continue;
                        ++wing_pts;
                        if (!run.portal) ++not_flagged;
                        worst_parapet = std::max(worst_parapet, std::abs(w.top - w.zTop - c->params.wall_parapet));  // every wing point, the closing one too: top = retained ground + parapet
                        const double T = c->params.wall_thickness;
                        const double g0 = c->ground(w.x, w.y), g1 = c->ground(w.x - ox * T / 2, w.y - oy * T / 2), g2 = c->ground(w.x - ox * T, w.y - oy * T);
                        const double nat_behind = std::max({g0, g1, g2});
                        if (w.zTop - w.zBot > 0.05) worst_over = std::max(worst_over, w.zTop - nat_behind);   // top above the retained ground behind it (a zero-height closing point is the wall end tying into the graded ground, not a standing wall)
                        worst_under = std::max(worst_under, g1 - w.zTop - 0.3);   // top below the ground behind it (retain_bad's 0.3 m)
                    }
            }
        }
    }
    std::fprintf(stderr, "[count] portals %d wing_pts %d worst_over %.3f worst_under %.3f\n", portals_seen, wing_pts, worst_over, worst_under);
    std::fprintf(stderr, "[count] wing top - retained ground - parapet: worst %.6f, wing points not in a portal run %d%c", worst_parapet, not_flagged, 10);
    CHECK(wing_pts > 0);
    CHECK(not_flagged == 0);
    CHECK(worst_parapet <= 1e-6);
    CHECK(worst_over <= 1e-3);
    CHECK(worst_under <= 1e-3);
}

// An authored pair of bridges on a 0.62 side hill: a hill steeper than the 1:2 fill batter cannot be held by a 3 m wall, so beyond the authored spans the fill side needs
// a structure. The planner must propose it (or refuse with a reason); here it proposes. Whatever it chooses the ground is clean: the strict invariant tests run this case.
TEST_CASE("grading: an authored bridge pair on a steep side hill gets the structure the hill needs, or a refusal") {
    auto c = make_case("short_run_between_bridges");
    const SampledRoad& r = c->roads[0];
    CHECK(c->proposed_stations > 20);  // the proposal covers the hill beyond the authored pair
    for (int i = 10; i <= 20; ++i) CHECK(r.samples[static_cast<std::size_t>(i)].br);  // the player's own spans stay
    for (int i = 22; i <= 40; ++i) CHECK(r.samples[static_cast<std::size_t>(i)].br);
    int unresolved = 0, refused = 0;
    for (const RoadSample& s : r.samples)
        for (const SidePlan& pl : s.pl) {
            if (pl.type == SectionType::Refuse) ++refused;
            if (pl.type == SectionType::Structure && !s.br && !s.tu) ++unresolved;  // a fill side that needs a structure where there is none
        }
    std::fprintf(stderr, "[count] short_run proposed %d refused %d unresolved %d%c", c->proposed_stations, refused, unresolved, 10);
    CHECK(unresolved == 0);
    CHECK(refused == 0);  // no refusal needed here: a bridge fits (the hill is 0.62, the bridge is under 2.5 wall caps)
}
