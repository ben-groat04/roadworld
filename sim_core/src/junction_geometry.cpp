// [B] Junction geometry: trims (the contract with A), kerb fillets, carriageway and pavement
// polygons, crossings. See docs/junctions.md.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "clipper2/clipper.h"
#include "cp/geom.h"
#include "cp/junction.h"
#include "cp/kerb_path.h"

namespace cp {
namespace {

constexpr double kFilletStep = 0.1;       // rad, max angle per arc segment
constexpr double kNoCornerAngle = kPi - 0.01;
constexpr double kCrossingGap = 2.0;      // m from the trim line to the crossing centre
constexpr double kMinArea = 1e-3;         // m^2, smaller polygons (and holes) are dropped

Vec2 left_normal(double h) { return {-std::sin(h), std::cos(h)}; }

// Points of the arm at lateral offset `lat` from s0 to s1 (either direction), following the
// stored centreline so curved arms are traced, not chorded.
void run(const JunctionArm& arm, double s0, double s1, double lat, std::vector<Vec3>& out) {
    // `lat` is the unflared lateral of a kerb line (+ left); a flared arm moves it out by the spread at each
    // station, so extra stations are added along the taper to keep it smooth.
    const auto at = [&](double s) { return arm_point(arm, s, flared_lateral(arm, s, lat)).pos; };
    out.push_back(at(s0));
    const double lo = std::min(s0, s1), hi = std::max(s0, s1);
    std::vector<double> mid;
    for (const EdgeSample& c : arm.centreline)
        if (c.s > lo + 1e-6 && c.s < hi - 1e-6) mid.push_back(c.s);
    if (arm.flare.active())
        for (double s = std::ceil(arm.flare.full); s < arm.flare.length; s += 1.0)
            if (s > lo + 1e-6 && s < hi - 1e-6) mid.push_back(s);
    std::sort(mid.begin(), mid.end());
    if (s1 < s0) std::reverse(mid.begin(), mid.end());
    for (double s : mid) out.push_back(at(s));
    out.push_back(at(s1));
}

struct Corner {
    bool fillet = false;
    double angle = 0, radius = 0;
    double sp = 0, sq = 0;     // s of the tangent points on arm k (left kerb) and arm j (right kerb)
    Vec3 p, q;                 // those points
    Vec2 centre;
    double a0 = 0, sweep = 0;  // arc start angle and signed sweep about `centre`
    std::vector<Vec3> kerb;    // fillet polyline P..Q (empty when sharp or no corner)
};

Vec3 arc_point(const Corner& c, double r, int i, int n) {
    const double t = static_cast<double>(i) / n;
    const double a = c.a0 + c.sweep * t;
    return {c.centre.x + r * std::cos(a), c.centre.y + r * std::sin(a), c.p.z + (c.q.z - c.p.z) * t};
}

int arc_segments(double sweep) { return std::max(2, static_cast<int>(std::ceil(std::fabs(sweep) / kFilletStep))); }

int sgn(double v) { return v > 1e-9 ? 1 : (v < -1e-9 ? -1 : 0); }

bool within_box(Vec2 a, Vec2 b, Vec2 p) {
    return p.x >= std::min(a.x, b.x) - 1e-9 && p.x <= std::max(a.x, b.x) + 1e-9 &&
           p.y >= std::min(a.y, b.y) - 1e-9 && p.y <= std::max(a.y, b.y) + 1e-9;
}

// Closed segments ab and cd share a point (proper crossing, touching, or collinear overlap).
bool segments_meet(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    const int o1 = sgn((b - a).cross(c - a)), o2 = sgn((b - a).cross(d - a));
    const int o3 = sgn((d - c).cross(a - c)), o4 = sgn((d - c).cross(b - c));
    if (o1 * o2 < 0 && o3 * o4 < 0) return true;
    return (o1 == 0 && within_box(a, b, c)) || (o2 == 0 && within_box(a, b, d)) ||
           (o3 == 0 && within_box(c, d, a)) || (o4 == 0 && within_box(c, d, b));
}

// True when two non-adjacent edges share any point (crossing, pinch or overlap): such a ring is
// not a simple polygon and goes through the Clipper union instead of being used as drawn.
bool ring_self_intersects(const std::vector<Vec2>& r) {
    const std::size_t n = r.size();
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t k = i + 2; k < n; ++k) {
            if (i == 0 && k == n - 1) continue;
            if (segments_meet(r[i], r[(i + 1) % n], r[k], r[(k + 1) % n])) return true;
        }
    return false;
}

bool ring_contains(const std::vector<Vec2>& r, Vec2 p) {
    bool in = false;
    for (std::size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
        if ((r[i].y > p.y) != (r[j].y > p.y) && p.x < (r[j].x - r[i].x) * (p.y - r[i].y) / (r[j].y - r[i].y) + r[i].x)
            in = !in;
    return in;
}

// Clipper output to the PolygonSet convention: each outer ring (CCW) is followed by its holes
// (CW). Rings and holes under kMinArea are dropped; a hole outside every outer ring is dropped.
void append_polygons(PolygonSet& out, const Clipper2Lib::PathsD& paths) {
    std::vector<std::vector<Vec2>> outers, holes;
    for (const Clipper2Lib::PathD& m : paths) {
        std::vector<Vec2> ring;
        for (const auto& pt : m) ring.push_back({pt.x, pt.y});
        if (ring.size() < 3) continue;
        const double a = signed_area(ring);
        if (std::fabs(a) <= kMinArea) continue;
        (a > 0 ? outers : holes).push_back(std::move(ring));
    }
    std::vector<std::vector<std::vector<Vec2>>> mine(outers.size());
    for (auto& h : holes) {
        Vec2 c{0, 0};
        for (const Vec2& p : h) c = c + p * (1.0 / static_cast<double>(h.size()));
        const Vec2 probe = h[0] + (c - h[0]) * 0.05;
        int best = -1;
        for (std::size_t o = 0; o < outers.size(); ++o)
            if (ring_contains(outers[o], probe) && (best < 0 || signed_area(outers[o]) < signed_area(outers[static_cast<std::size_t>(best)])))
                best = static_cast<int>(o);
        if (best >= 0) mine[static_cast<std::size_t>(best)].push_back(std::move(h));
    }
    for (std::size_t o = 0; o < outers.size(); ++o) {
        out.push_back(std::move(outers[o]));
        for (auto& h : mine[o]) out.push_back(std::move(h));
    }
}

void flag_degraded(Junction& j, const std::string& why) {
    if (!j.degraded) j.degraded_reason = why;
    j.degraded = true;
}


// ---- corner fitting: the arc of the requested radius tangent to two kerbs, closed form (cp::tangent_arc).
// Each kerb is replaced by its local primitive (a straight, or the circle of the offset curve's curvature) at the
// station where the arc touches it; the touching station is moved until the tangent point sits at the station
// the primitive was taken at (a few fixed-point steps; one for a straight kerb, so exact there).

// Curvature of the arm centreline at station s (1/m, + = left of heading_out).
double arm_curvature(const JunctionArm& arm, double s) {
    const auto& c = arm.centreline;
    if (c.empty()) return 0;
    std::size_t i = 0;
    while (i + 1 < c.size() && c[i + 1].s < s) ++i;
    if (i + 1 >= c.size()) return c[i].curvature;
    const double span = c[i + 1].s - c[i].s, t = span > 0 ? std::clamp((s - c[i].s) / span, 0.0, 1.0) : 0.0;
    return c[i].curvature + (c[i + 1].curvature - c[i].curvature) * t;
}

// The kerb of `arm` at lateral `lat` (+ left), as the curve through its point at station s.
LocalCurve local_kerb(const JunctionArm& arm, double s, double lat) {
    const ArmPoint p = arm_point(arm, s, lat);
    const double k = arm_curvature(arm, s), f = 1 - lat * k;
    return {p.pos.xy(), p.heading_out, f > 0.05 ? k / f : 0.0};
}

// Metres along the curve c from its anchor to p (p on the curve).
double advance(const LocalCurve& c, Vec2 p) {
    if (std::fabs(c.k) < 1e-12) return (p - c.p).dot({std::cos(c.h), std::sin(c.h)});
    const Vec2 cc = c.p + left_normal(c.h) * (1.0 / c.k);
    return wrap_angle(std::atan2(p.y - cc.y, p.x - cc.x) - std::atan2(c.p.y - cc.y, c.p.x - cc.x)) / c.k;
}

struct Fit {
    TangentArc arc;
    double sp = 0, sq = 0;  // arm stations of the tangent points (left kerb of arm k, right kerb of arm j)
};

// Arc of radius r between the left kerb of `ak` (lateral a) and the right kerb of `aj` (lateral -b), from the
// straight-kerb estimate (sp, sq). false (and `why`) when the arc does not exist or a tangent point lies behind the node.
bool fit_corner(const JunctionArm& ak, const JunctionArm& aj, double a, double b, double r, double sp, double sq, Fit& out,
                std::string* why) {
    const Vec2 hint = arm_point(ak, sp, a + r).pos.xy();
    for (int it = 0; it < 12; ++it) {
        const LocalCurve ca = local_kerb(ak, sp, a), cb = local_kerb(aj, sq, -b);
        out.arc = tangent_arc(ca, +1, cb, -1, std::max(r, 1e-6), hint);
        if (!out.arc.ok) {
            if (why) *why = out.arc.reason;
            return false;
        }
        const double nsp = sp + advance(ca, out.arc.p0) / (1 - a * arm_curvature(ak, sp));
        const double nsq = sq + advance(cb, out.arc.p1) / (1 + b * arm_curvature(aj, sq));
        const bool done = std::fabs(nsp - sp) < 1e-9 && std::fabs(nsq - sq) < 1e-9;
        sp = nsp;
        sq = nsq;
        if (done) break;
    }
    out.sp = sp;
    out.sq = sq;
    if (sp < -1e-6 || sq < -1e-6) {
        if (why) *why = "a tangent point lies behind the node";
        return false;
    }
    return true;
}

// Straight-kerb estimate of the tangent stations (kerb offsets a, b, corner angle theta, radius r).
void estimate_stations(double a, double b, double theta, double r, double& sp, double& sq) {
    const double sn = std::sin(theta), cot = std::cos(theta) / sn, fillet = r / std::tan(theta / 2);
    sp = a * cot + b / sn + fillet;
    sq = a / sn + b * cot + fillet;
}

}  // namespace

std::vector<double> compute_trims(const std::vector<JunctionArm>& arms, const std::vector<double>& radii) {
    const std::size_t n = arms.size();
    if (radii.size() != n) return {};
    std::vector<double> trims(n, 0.0);
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t j = (k + 1) % n;
        double theta = arms[j].heading_out - arms[k].heading_out;
        if (theta <= 0) theta += 2 * kPi;
        if (theta >= kNoCornerAngle) continue;  // straight or reflex: no corner
        const double a = arms[k].kerb_left + arms[k].flare.spread_left, b = arms[j].kerb_right + arms[j].flare.spread_right;
        double sp, sq;
        estimate_stations(a, b, theta, radii[k], sp, sq);
        Fit f;
        if (fit_corner(arms[k], arms[j], a, b, radii[k], sp, sq, f, nullptr)) sp = f.sp, sq = f.sq;
        trims[k] = std::max(trims[k], sp);
        trims[j] = std::max(trims[j], sq);
    }
    for (std::size_t i = 0; i < n; ++i)
        trims[i] = std::clamp(trims[i], 0.0, std::min(arms[i].edge_length / 2, kArmSampleLength));
    return trims;
}

void generate_geometry(Junction& junction, const RoadGraph&, const RegionPack&, const JunctionOverrides& overrides) {
    junction.corners.clear();
    junction.carriageway.clear();
    junction.pavements.clear();
    junction.crossings.clear();
    const std::vector<JunctionArm>& arms = junction.arms;
    const std::size_t n = arms.size();
    if (n < 2) return;
    if (junction.corner_radii.size() != n) junction.corner_radii = resolve_corner_radii(junction.node, arms, overrides);
    if (junction.trims.size() != n) junction.trims = compute_trims(arms, junction.corner_radii);
    const std::vector<double>& trims = junction.trims;

    // ---- corners: one closed-form arc of the requested radius per corner, or a sharp corner and a degraded reason
    // when it does not fit (the radius is never silently made smaller)
    std::vector<Corner> corners(n);
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t j = (k + 1) % n;
        const JunctionArm &ak = arms[k], &aj = arms[j];
        Corner& c = corners[k];
        double theta = aj.heading_out - ak.heading_out;
        if (theta <= 0) theta += 2 * kPi;
        c.angle = theta;
        const double a = ak.kerb_left + ak.flare.spread_left, b = aj.kerb_right + aj.flare.spread_right;
        c.fillet = theta < kNoCornerAngle;
        const double requested = std::max(0.0, junction.corner_radii[k]);
        Fit fit;
        if (c.fillet) {
            const std::string name = "corner " + std::to_string(k);
            const auto fits = [&](double r, std::string* why) {
                double sp, sq;
                estimate_stations(a, b, theta, r, sp, sq);
                if (!fit_corner(ak, aj, a, b, r, sp, sq, fit, why)) return false;
                if (fit.sp <= trims[k] + 1e-6 && fit.sq <= trims[j] + 1e-6) return true;
                if (why) *why = "the tangent points lie beyond the trim lines";
                return false;
            };
            std::string why;
            c.radius = requested;
            bool ok = fits(requested, &why);
            if (!ok && requested > 1e-9) {
                flag_degraded(junction, name + ": kerb radius " + std::to_string(requested) + " m does not fit (" + why + ")");
                c.radius = 0;
                ok = fits(0.0, &why);
            }
            if (!ok) {  // not even the sharp kerb meeting lies between the trims: a chord between the trim-line kerb points
                c.radius = 0;
                fit.arc = TangentArc{};
                double sp, sq;
                estimate_stations(a, b, theta, 0.0, sp, sq);
                fit.sp = std::min(sp, trims[k]);
                fit.sq = std::min(sq, trims[j]);
                flag_degraded(junction, name + ": kerb intersection lies beyond the trim line");
            }
            c.sp = fit.sp;
            c.sq = fit.sq;
        }
        c.p = arm_point(ak, c.sp, a).pos;
        c.q = arm_point(aj, c.sq, -b).pos;
        if (c.fillet && fit.arc.ok) {
            c.p = {fit.arc.p0.x, fit.arc.p0.y, c.p.z};
            c.q = {fit.arc.p1.x, fit.arc.p1.y, c.q.z};
            c.centre = fit.arc.centre;
            c.a0 = fit.arc.a0;
            c.sweep = fit.arc.sweep;
            if (c.radius > 1e-9) {
                const int segs = arc_segments(c.sweep);
                for (int i = 0; i <= segs; ++i) c.kerb.push_back(arc_point(c, c.radius, i, segs));
                c.kerb.front() = c.p;
                c.kerb.back() = c.q;
            }
        }
        CornerCurve cc;
        cc.arm_right = static_cast<int>(k);
        cc.arm_left = static_cast<int>(j);
        cc.edge_r = ak.edge;
        cc.edge_l = aj.edge;
        cc.angle = theta;
        cc.radius = c.radius;
        cc.requested_radius = requested;
        cc.overridden = overrides.corner_radius.count(CornerKey{junction.node, aj.edge, ak.edge}) > 0;
        cc.kerb = c.kerb;
        if (c.radius > 1e-9 && fit.arc.ok) {
            // The kerb as one KerbPath, travelling in from arm k: straight tail, the arc, straight tail out along arm j.
            // Straight tails are exact for straight arms (the shaped approaches).
            const double hk = arm_point(ak, c.sp, 0).heading_out;
            const double tk = std::max(trims[k] - c.sp, 0.0), tj = std::max(trims[j] - c.sq, 0.0);
            KerbPath path(c.p.xy() + Vec2{std::cos(hk), std::sin(hk)} * tk, hk + kPi);
            path.line(tk).arc(c.sweep < 0 ? -1.0 / c.radius : 1.0 / c.radius, std::fabs(c.sweep) * c.radius).line(tj);
            cc.path = std::move(path);
        }
        junction.corners.push_back(std::move(cc));
    }

    // ---- carriageway: the outline kerb to kerb, then a Clipper union to normalise it
    std::vector<Vec3> outline;
    for (std::size_t i = 0; i < n; ++i) {
        const JunctionArm& arm = arms[i];
        const Corner& prev = corners[(i + n - 1) % n];
        const Corner& next = corners[i];
        const double t = trims[i];
        run(arm, std::min(prev.sq, t), t, -arm.kerb_right, outline);
        run(arm, t, std::min(next.sp, t), arm.kerb_left, outline);
        if (next.fillet && !next.kerb.empty()) outline.insert(outline.end(), next.kerb.begin(), next.kerb.end());
        else {
            outline.push_back(next.p);
            outline.push_back(next.q);
        }
    }
    Clipper2Lib::PathD path;
    for (const Vec3& p : outline) path.emplace_back(p.x, p.y);
    const Clipper2Lib::PathsD merged = Clipper2Lib::Union(Clipper2Lib::PathsD{path}, Clipper2Lib::FillRule::NonZero, 3);
    append_polygons(junction.carriageway, merged);
    if (junction.carriageway.empty()) {  // failure: leave the junction without geometry
        junction.corners.clear();
        flag_degraded(junction, "carriageway outline produced no polygon");
        return;
    }

    // ---- pavements: a band outside the kerb of each corner (also across straight kerbs)
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t j = (k + 1) % n;
        const JunctionArm &ak = arms[k], &aj = arms[j];
        const double wk = ak.half_width_left - ak.kerb_left, wj = aj.half_width_right - aj.kerb_right;
        const double w = std::max(wk, wj);
        if (w < 1e-3) continue;
        const Corner& c = corners[k];
        std::vector<Vec3> band;
        const double s_end_k = std::min(c.sp, trims[k]), s_end_j = std::min(c.sq, trims[j]);
        run(ak, trims[k], s_end_k, ak.kerb_left, band);
        if (c.fillet && !c.kerb.empty()) band.insert(band.end(), c.kerb.begin(), c.kerb.end());
        else {
            band.push_back(c.p);
            band.push_back(c.q);
        }
        run(aj, s_end_j, trims[j], -aj.kerb_right, band);
        // Outer edge, back from arm j to arm k. The pavement lies on the fillet centre's side of
        // the kerb arc, so its outer arc has radius r - w; when that vanishes the offset lines meet
        // in a mitre.
        double sk_out = s_end_k, sj_out = s_end_j;
        std::vector<Vec3> mid;
        if (c.fillet && c.radius > w + 1e-6) {
            const int segs = arc_segments(c.sweep);
            for (int i = segs; i >= 0; --i) mid.push_back(arc_point(c, c.radius - w, i, segs));
        } else if (c.fillet) {
            const ArmPoint o1 = arm_point(ak, c.sp, flared_lateral(ak, c.sp, ak.kerb_left + w)), o2 = arm_point(aj, c.sq, flared_lateral(aj, c.sq, -(aj.kerb_right + w)));
            const Vec2 hk{std::cos(o1.heading_out), std::sin(o1.heading_out)};
            const Vec2 hj{std::cos(o2.heading_out), std::sin(o2.heading_out)};
            const double den = hk.cross(hj);
            if (std::fabs(den) > 1e-9) {
                const Vec2 d = o2.pos.xy() - o1.pos.xy();
                const double t = d.cross(hj) / den, u = d.cross(hk) / den;
                sk_out = std::min(c.sp + t, trims[k]);
                sj_out = std::min(c.sq + u, trims[j]);
                mid.push_back({o1.pos.x + hk.x * t, o1.pos.y + hk.y * t, o1.pos.z});
            }
        } else {
            mid.push_back(arm_point(aj, 0, flared_lateral(aj, 0, -(aj.kerb_right + w))).pos);
            mid.push_back(arm_point(ak, 0, flared_lateral(ak, 0, ak.kerb_left + w)).pos);
        }
        run(aj, trims[j], sj_out, -(aj.kerb_right + w), band);
        band.insert(band.end(), mid.begin(), mid.end());
        run(ak, sk_out, trims[k], ak.kerb_left + w, band);
        // Straight bands are kept as drawn; one that crosses itself (curved arms, tight fillets)
        // goes through a Clipper union to normalise it.
        std::vector<Vec2> raw;
        for (const Vec3& p : band)
            if (raw.empty() || (raw.back() - p.xy()).length() > 1e-9) raw.push_back(p.xy());
        while (raw.size() > 1 && (raw.front() - raw.back()).length() <= 1e-9) raw.pop_back();
        if (raw.size() < 3) continue;
        if (!ring_self_intersects(raw)) {
            const double ar = signed_area(raw);
            if (std::fabs(ar) <= kMinArea) continue;
            if (ar < 0) std::reverse(raw.begin(), raw.end());
            junction.pavements.push_back(std::move(raw));
            continue;
        }
        Clipper2Lib::PathD bp;
        for (const Vec2& p : raw) bp.emplace_back(p.x, p.y);
        append_polygons(junction.pavements, Clipper2Lib::Union(Clipper2Lib::PathsD{bp}, Clipper2Lib::FillRule::NonZero, 3));
    }

    // ---- crossings: one per arm, just outside the trim line
    for (std::size_t i = 0; i < n; ++i) {
        const JunctionArm& arm = arms[i];
        const double s = trims[i] + kCrossingGap;
        const ArmPoint ap = arm_point(arm, s, 0);
        CrossingSpot cs;
        cs.arm = static_cast<int>(i);
        cs.s = s;
        cs.centre = ap.pos;
        cs.heading = wrap_angle(ap.heading_out + kPi / 2);
        cs.length = arm.kerb_left + arm.kerb_right;
        junction.crossings.push_back(cs);
    }
}

}  // namespace cp
