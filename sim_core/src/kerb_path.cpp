#include "cp/kerb_path.h"

#include <algorithm>
#include <cmath>

#include "cp/geom.h"

namespace cp {

namespace {

constexpr double kStraight = 1e-12;  // |k| below this is a straight

Vec2 dir(double h) { return {std::cos(h), std::sin(h)}; }
Vec2 left(double h) { return {-std::sin(h), std::cos(h)}; }

Vec2 seg_point(const KerbSeg& g, double t, double lateral) {
    const Vec2 n = left(g.h + g.k * t);
    if (std::fabs(g.k) < kStraight) return g.p + dir(g.h) * t + n * lateral;
    return g.p + Vec2{(std::sin(g.h + g.k * t) - std::sin(g.h)) / g.k, -(std::cos(g.h + g.k * t) - std::cos(g.h)) / g.k} + n * lateral;
}

const KerbSeg* seg_at(const std::vector<KerbSeg>& segs, double& s) {
    for (std::size_t i = 0; i < segs.size(); ++i) {
        if (s <= segs[i].len || i + 1 == segs.size()) return &segs[i];
        s -= segs[i].len;
    }
    return nullptr;
}

}  // namespace

KerbPath& KerbPath::line(double len) { return arc(0.0, len); }

KerbPath& KerbPath::arc(double curvature, double len) {
    if (segs_.empty()) {
        segs_.push_back({start_, heading_, len, curvature});
    } else {
        const KerbSeg& l = segs_.back();
        const KerbSeg next{seg_point(l, l.len, 0), l.h + l.k * l.len, len, curvature};
        segs_.push_back(next);
    }
    return *this;
}

double KerbPath::length() const {
    double s = 0;
    for (const KerbSeg& g : segs_) s += g.len;
    return s;
}

Vec2 KerbPath::point(double s, double lateral) const {
    const KerbSeg* g = seg_at(segs_, s);
    return g ? seg_point(*g, s, lateral) : start_;
}

double KerbPath::heading(double s) const {
    const KerbSeg* g = seg_at(segs_, s);
    return g ? g->h + g->k * s : heading_;
}

double KerbPath::curvature(double s) const {
    const KerbSeg* g = seg_at(segs_, s);
    return g ? g->k : 0.0;
}

std::vector<Vec2> KerbPath::sample(double lateral, double max_turn) const {
    std::vector<Vec2> out;
    for (const KerbSeg& g : segs_) {
        const int n = std::fabs(g.k) < kStraight ? 1 : std::max(1, static_cast<int>(std::ceil(std::fabs(g.k * g.len) / max_turn)));
        for (int i = (out.empty() ? 0 : 1); i <= n; ++i) out.push_back(seg_point(g, g.len * i / n, lateral));
    }
    return out;
}

double KerbPath::distance(Vec2 p) const {
    double best = 1e300;
    for (const KerbSeg& g : segs_) {
        double d;
        if (std::fabs(g.k) < kStraight) {
            const Vec2 v = dir(g.h);
            d = (p - (g.p + v * std::clamp((p - g.p).dot(v), 0.0, g.len))).length();
        } else {
            const Vec2 c = g.p + left(g.h) * (1.0 / g.k);
            const double a0 = std::atan2(g.p.y - c.y, g.p.x - c.x), sweep = g.k * g.len;
            const double t = wrap_angle(std::atan2(p.y - c.y, p.x - c.x) - a0);  // angle from the start, (-pi, pi]
            const bool inside = sweep >= 0 ? (t >= 0 && t <= sweep) : (t <= 0 && t >= sweep);
            if (inside) d = std::fabs((p - c).length() - std::fabs(1.0 / g.k));
            else d = std::min((p - seg_point(g, 0, 0)).length(), (p - seg_point(g, g.len, 0)).length());
        }
        best = std::min(best, d);
    }
    return best;
}

TangentArc tangent_arc(const LocalCurve& a, int side_a, const LocalCurve& b, int side_b, double r, Vec2 hint) {
    TangentArc out;
    if (!(r > 0)) {
        out.reason = "radius must be positive";
        return out;
    }
    // The arc centre lies on the offset curve of each input: a parallel line, or a circle about the input circle's centre.
    struct Locus {
        bool circle;
        Vec2 p;  // a point of the line, or the centre
        Vec2 d;  // line direction
        double radius = 0;
    };
    const auto locus = [&](const LocalCurve& c, int side) {
        if (std::fabs(c.k) < kStraight) return Locus{false, c.p + left(c.h) * (side * r), dir(c.h), 0.0};
        const Vec2 cc = c.p + left(c.h) * (1.0 / c.k);
        return Locus{true, cc, {}, std::fabs(side * r - 1.0 / c.k)};
    };
    const Locus A = locus(a, side_a), B = locus(b, side_b);
    Vec2 cand[2];
    int n = 0;
    if (!A.circle && !B.circle) {
        const double den = A.d.cross(B.d);
        if (std::fabs(den) < 1e-9) {
            out.reason = "the two kerbs are parallel";
            return out;
        }
        cand[n++] = A.p + A.d * ((B.p - A.p).cross(B.d) / den);
    } else if (A.circle != B.circle) {
        const Locus& L = A.circle ? B : A;
        const Locus& C = A.circle ? A : B;
        const double t0 = (C.p - L.p).dot(L.d);
        const double h = (L.p + L.d * t0 - C.p).length();
        if (h > C.radius) {
            out.reason = "the arc of this radius does not reach the second kerb";
            return out;
        }
        const double w = std::sqrt(C.radius * C.radius - h * h);
        cand[n++] = L.p + L.d * (t0 - w);
        cand[n++] = L.p + L.d * (t0 + w);
    } else {
        const Vec2 d = B.p - A.p;
        const double D = d.length();
        if (D < 1e-9) {
            out.reason = "the two kerbs are concentric";
            return out;
        }
        const double x = (D * D + A.radius * A.radius - B.radius * B.radius) / (2 * D), h2 = A.radius * A.radius - x * x;
        if (h2 < 0) {
            out.reason = "the arc of this radius does not reach the second kerb";
            return out;
        }
        const Vec2 u = d * (1.0 / D), m = A.p + u * x, nrm = left(std::atan2(u.y, u.x)) * std::sqrt(h2);
        cand[n++] = m + nrm;
        cand[n++] = m - nrm;
    }
    out.centre = cand[0];
    if (n == 2 && (cand[1] - hint).length() < (cand[0] - hint).length()) out.centre = cand[1];
    out.radius = r;
    // Tangent points: the foot on a line; on a circle, the point on the line from its centre through the arc centre.
    const auto touch = [&](const LocalCurve& c) {
        if (std::fabs(c.k) < kStraight) return c.p + dir(c.h) * (out.centre - c.p).dot(dir(c.h));
        const Vec2 cc = c.p + left(c.h) * (1.0 / c.k);
        const Vec2 v = out.centre - cc;
        return cc + v * (std::fabs(1.0 / c.k) / v.length());
    };
    out.p0 = touch(a);
    out.p1 = touch(b);
    out.a0 = std::atan2(out.p0.y - out.centre.y, out.p0.x - out.centre.x);
    out.sweep = wrap_angle(std::atan2(out.p1.y - out.centre.y, out.p1.x - out.centre.x) - out.a0);
    out.ok = true;
    return out;
}

}  // namespace cp
