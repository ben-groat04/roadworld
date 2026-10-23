#pragma once
// Helpers for the photo-trace tests: build a photo-matched roundabout fixture, take the outline of the rendered asphalt
// (union of every asphalt triangle of the scene), and measure traced polylines against it.
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "cp/render_mesh.h"
#include "scene_fixture.h"

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4702)
#endif
#include "clipper2/clipper.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace cptest {

using cp::Vec2;

struct Seg {
    Vec2 a, b;
};

inline double dist_to_seg(Vec2 p, const Seg& s) {
    const Vec2 d = s.b - s.a;
    const double L2 = d.dot(d);
    double t = L2 > 1e-18 ? (p - s.a).dot(d) / L2 : 0.0;
    t = std::max(0.0, std::min(1.0, t));
    return (p - (s.a + d * t)).length();
}

// Points every `step` metres along a polyline (including both ends).
inline std::vector<Vec2> stations(const std::vector<Vec2>& pl, double step = 1.0) {
    std::vector<Vec2> out;
    if (pl.empty()) return out;
    out.push_back(pl.front());
    double carry = 0;
    for (std::size_t i = 0; i + 1 < pl.size(); ++i) {
        const Vec2 d = pl[i + 1] - pl[i];
        const double L = d.length();
        if (L < 1e-12) continue;
        double s = step - carry;
        for (; s <= L; s += step) out.push_back(pl[i] + d * (s / L));
        carry = L - (s - step);
    }
    return out;
}

struct TraceScene {
    std::unique_ptr<cp::tools::Scene> sc;
    cp::JunctionSet js;
    cp::RoundaboutResult rr;
    cp::tools::PhotoRoundabout trace;
    std::vector<Seg> outline;  // boundary of the union of the asphalt triangles: outer kerb lines and island holes

    // True when `name` is a photo-matched fixture ("photo_<trace id>") that built.
    bool build(const std::string& scene_name, const char* data_dir, std::string& err) {
        sc = cp::tools::build_scene(scene_name, data_dir, err);
        if (!sc) return false;
        auto tr = cp::tools::load_photo_roundabout(data_dir, scene_name.substr(6), err);
        if (!tr) return false;
        trace = *tr;
        js = cp::tools::scene_junctions(*sc, &rr);
        cp::WorldMeshSet all;
        for (const auto& [id, e] : sc->graph.edges()) append_mesh(all, build_edge_mesh(sc->graph, *sc->region, id, js));
        for (const auto& [n, j] : js.junctions) append_mesh(all, build_junction_mesh(sc->graph, *sc->region, j));
        for (const auto& l : rr.layouts) append_mesh(all, build_roundabout_mesh(sc->graph, *sc->region, l));
        if (!all.count("asphalt")) {
            err = "no asphalt mesh";
            return false;
        }
        const cp::WorldMesh& m = all.at("asphalt");
        Clipper2Lib::PathsD tris;
        for (std::size_t i = 0; i + 2 < m.indices.size(); i += 3) {
            Clipper2Lib::PathD p;
            for (int k = 0; k < 3; ++k) p.emplace_back(m.positions[m.indices[i + k]].x, m.positions[m.indices[i + k]].y);
            const double area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
            if (std::fabs(area) < 1e-9) continue;
            if (area < 0) std::swap(p[1], p[2]);
            tris.push_back(std::move(p));
        }
        const Clipper2Lib::PathsD uni = Clipper2Lib::Union(tris, Clipper2Lib::FillRule::NonZero, 6);
        for (const auto& path : uni)
            for (std::size_t i = 0; i < path.size(); ++i) {
                const auto& a = path[i];
                const auto& b = path[(i + 1) % path.size()];
                outline.push_back({{a.x, a.y}, {b.x, b.y}});
            }
        return true;
    }

    double dist_to_outline(Vec2 p) const {
        double best = std::numeric_limits<double>::max();
        for (const Seg& s : outline) best = std::min(best, dist_to_seg(p, s));
        return best;
    }
};

}  // namespace cptest

namespace cptest {

// First hit of the ray o + u*dir (u > u_min) with a set of segments: the distance, or 0 when none.
inline double ray_hit(Vec2 o, Vec2 dir, const std::vector<Seg>& segs, double u_min = 0.2) {
    double best = 1e18;
    for (const Seg& s : segs) {
        const Vec2 e = s.b - s.a;
        const double den = dir.cross(e);
        if (std::fabs(den) < 1e-9) continue;
        const Vec2 w = s.a - o;
        const double u = w.cross(e) / den, v = w.cross(dir) / den;
        if (u > u_min && v >= 0 && v <= 1) best = std::min(best, u);
    }
    return best > 1e17 ? 0.0 : best;
}

inline std::vector<Seg> polyline_segs(const std::vector<Vec2>& p, bool closed) {
    std::vector<Seg> out;
    for (std::size_t i = 0; i + 1 < p.size(); ++i) out.push_back({p[i], p[i + 1]});
    if (closed && p.size() > 2) out.push_back({p.back(), p.front()});
    return out;
}

// Frame of a traced arm at its island: origin = first centreline point (the island's base on the ring's outer edge), d = the arm's
// direction away from the ring, n = d turned left.
struct IslandFrame {
    Vec2 c0, d, n;
    double length = 0;  // the island's extent along d
};

inline IslandFrame island_frame(const cp::tools::PhotoArm& a) {
    IslandFrame f;
    f.c0 = a.centreline[0];
    const Vec2 v = a.centreline[1] - a.centreline[0];
    f.d = v * (1.0 / v.length());
    f.n = {-f.d.y, f.d.x};
    for (const Vec2& p : a.island) f.length = std::max(f.length, (p - f.c0).dot(f.d));
    return f;
}

}  // namespace cptest
