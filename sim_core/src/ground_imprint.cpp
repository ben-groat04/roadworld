#include "cp/ground_imprint.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace cp {

double triangulated_height(double h00, double h10, double h11, double h01, double fx, double fy) {
    return fx >= fy ? h00 + fx * (h10 - h00) + fy * (h11 - h10) : h00 + fx * (h11 - h01) + fy * (h01 - h00);
}

double triangulated_height(const HeightGrid& g, double x, double y) {
    if (g.nx < 2 || g.ny < 2) return g.h.empty() ? 0.0 : static_cast<double>(g.h[0]);
    const double u = std::clamp((x - g.x0) / g.res, 0.0, static_cast<double>(g.nx - 1));
    const double v = std::clamp((y - g.y0) / g.res, 0.0, static_cast<double>(g.ny - 1));
    const int i = std::min(static_cast<int>(std::floor(u)), g.nx - 2), j = std::min(static_cast<int>(std::floor(v)), g.ny - 2);
    return triangulated_height(g.at(i, j), g.at(i + 1, j), g.at(i + 1, j + 1), g.at(i, j + 1), u - i, v - j);
}

double triangulated_height(const Heightfield& hf, double x, double y) {
    if (hf.nx() < 2 || hf.ny() < 2) return hf.empty() ? 0.0 : static_cast<double>(hf.at(0, 0));
    const double c = hf.cell();
    const double u = std::clamp((x - hf.origin().x) / c, 0.0, static_cast<double>(hf.nx() - 1));
    const double v = std::clamp((y - hf.origin().y) / c, 0.0, static_cast<double>(hf.ny() - 1));
    const int i = std::min(static_cast<int>(std::floor(u)), hf.nx() - 2), j = std::min(static_cast<int>(std::floor(v)), hf.ny() - 2);
    return triangulated_height(hf.at(i, j), hf.at(i + 1, j), hf.at(i + 1, j + 1), hf.at(i, j + 1), u - i, v - j);
}

namespace {

// Plan distance from (px, py) to the triangle (0 inside) and the height of the triangle at the NEAREST point of it (inside: the plane
// at the point itself; outside: the height on the boundary where it is nearest, not an extrapolated plane).
struct TriHit {
    double dist = 1e30, z = 0, qx = 0, qy = 0;
};

TriHit triangle_hit(double px, double py, const double* xs, const double* ys, const double* zs, double den) {
    const double l0 = ((ys[1] - ys[2]) * (px - xs[2]) + (xs[2] - xs[1]) * (py - ys[2])) / den;
    const double l1 = ((ys[2] - ys[0]) * (px - xs[2]) + (xs[0] - xs[2]) * (py - ys[2])) / den;
    const double l2 = 1.0 - l0 - l1;
    TriHit h;
    if (l0 >= -1e-9 && l1 >= -1e-9 && l2 >= -1e-9) {
        h.dist = 0;
        h.z = l0 * zs[0] + l1 * zs[1] + l2 * zs[2];
        h.qx = px;
        h.qy = py;
        return h;
    }
    for (int e = 0; e < 3; ++e) {
        const int f = (e + 1) % 3;
        const double dx = xs[f] - xs[e], dy = ys[f] - ys[e], len2 = dx * dx + dy * dy;
        const double u = len2 > 0 ? std::clamp(((px - xs[e]) * dx + (py - ys[e]) * dy) / len2, 0.0, 1.0) : 0.0;
        const double d = std::hypot(px - (xs[e] + u * dx), py - (ys[e] + u * dy));
        if (d < h.dist) {
            h.dist = d;
            h.z = zs[e] + u * (zs[f] - zs[e]);
            h.qx = xs[e] + u * dx;
            h.qy = ys[e] + u * dy;
        }
    }
    return h;
}

// Nearest triangle per vertex; where several cover the vertex (distance 0) the lowest.
struct Nearest {
    std::vector<float> dist, z;
    std::vector<double> qx, qy;   // the nearest point (only kept when asked)
    explicit Nearest(std::size_t n, bool keep_point = false) : dist(n, 1e30f), z(n, 0.0f) {
        if (keep_point) {
            qx.assign(n, 0.0);
            qy.assign(n, 0.0);
        }
    }
    void offer(std::size_t n, const TriHit& h) {
        if (h.dist < static_cast<double>(dist[n]) - 1e-9 || (h.dist < 1e-9 && dist[n] < 1e-9f && h.z < static_cast<double>(z[n]))) {
            dist[n] = static_cast<float>(h.dist);
            z[n] = static_cast<float>(h.z);
            if (!qx.empty()) {
                qx[n] = h.qx;
                qy[n] = h.qy;
            }
        }
    }
};

double smooth_fade(double d, double blend) {
    if (d <= 0) return 1.0;
    if (blend <= 0 || d >= blend) return 0.0;
    const double t = d / blend;
    return 1.0 - t * t * (3.0 - 2.0 * t);
}

}  // namespace

namespace {
void imprint_impl(HeightGrid& grid, const HeightGrid& graded, const std::vector<ImprintSurface>& surfaces, const ImprintParams& p, int ra0, int ra1, int rb0, int rb1) {
    if (grid.nx < 1 || grid.ny < 1 || surfaces.empty()) return;
    ra0 = std::max(ra0, 0); rb0 = std::max(rb0, 0); ra1 = std::min(ra1, grid.nx - 1); rb1 = std::min(rb1, grid.ny - 1);
    if (ra0 > ra1 || rb0 > rb1) return;
    const std::size_t count = grid.h.size();
    Nearest asphalt(count), other(count), any(count, true);   // (graded: sim_core's ground, read at the nearest surface points)
    const double gx1 = grid.x0 + (grid.nx - 1) * grid.res, gy1 = grid.y0 + (grid.ny - 1) * grid.res;
    // How far a triangle can matter: the fade ends at blend; the ceiling beside asphalt stops binding where it clears any target that
    // is within max_ceiling_correction of the asphalt (rise_slope per metre beyond the slack).
    const double ceiling_reach = p.rise_slope > 0 ? p.ceiling_slack + p.max_ceiling_correction / p.rise_slope : p.ceiling_slack;
    for (const ImprintSurface& s : surfaces) {
        if (!s.mesh) continue;
        const double reach = s.asphalt ? std::max(p.blend, ceiling_reach) : p.blend;
        const MeshBuffers& b = *s.mesh;
        for (std::size_t k = 0; k + 2 < b.indices.size(); k += 3) {
            double xs[3], ys[3], zs[3];
            for (int c = 0; c < 3; ++c) {
                const Float3& q = b.positions[b.indices[k + static_cast<std::size_t>(c)]];
                xs[c] = s.origin.x + q.x;
                ys[c] = s.origin.y + q.y;
                zs[c] = s.origin.z + q.z;
            }
            const double den = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2]);
            if (std::abs(den) < 1e-9) continue;  // vertical faces (kerb sides) have no plan area
            const double minx = std::min({xs[0], xs[1], xs[2]}) - reach, maxx = std::max({xs[0], xs[1], xs[2]}) + reach;
            const double miny = std::min({ys[0], ys[1], ys[2]}) - reach, maxy = std::max({ys[0], ys[1], ys[2]}) + reach;
            if (maxx < grid.x0 || minx > gx1 || maxy < grid.y0 || miny > gy1) continue;
            const int a0 = std::max(ra0, static_cast<int>(std::ceil((minx - grid.x0) / grid.res)));
            const int a1 = std::min(ra1, static_cast<int>(std::floor((maxx - grid.x0) / grid.res)));
            const int b0 = std::max(rb0, static_cast<int>(std::ceil((miny - grid.y0) / grid.res)));
            const int b1 = std::min(rb1, static_cast<int>(std::floor((maxy - grid.y0) / grid.res)));
            for (int bb = b0; bb <= b1; ++bb) {
                for (int aa = a0; aa <= a1; ++aa) {
                    const TriHit h = triangle_hit(grid.x(aa), grid.y(bb), xs, ys, zs, den);
                    if (h.dist > reach) continue;
                    const std::size_t n = grid.index(aa, bb);
                    (s.asphalt ? asphalt : other).offer(n, h);
                    if (h.dist <= p.blend) any.offer(n, h);
                }
            }
        }
    }
    for (int bb = rb0; bb <= rb1; ++bb)
      for (int aa = ra0; aa <= ra1; ++aa) {
        const std::size_t n = grid.index(aa, bb);
        const double da = asphalt.dist[n] < 1e29f ? static_cast<double>(asphalt.dist[n]) : 1e30;
        const double dany = any.dist[n] < 1e29f ? static_cast<double>(any.dist[n]) : 1e30;
        const double g = static_cast<double>(graded.h[n]);
        double delta, w = 1.0;
        if (da < 1e-9) {
            delta = static_cast<double>(asphalt.z[n]) - p.formation_drop - g;  // under the carriageway: exactly the drop below it
        } else if (other.dist[n] < 1e-9f) {
            // Under the kerb or footway: the surface minus the drop, but level with the asphalt beside it for ceiling_slack and rising at
            // most rise_slope per metre beyond (the 1 m mesh cannot follow a kerb step; the footway above hides the terrain below it).
            const double ceiling = da < 1e29 ? static_cast<double>(asphalt.z[n]) - p.formation_drop + p.rise_slope * std::max(0.0, da - p.ceiling_slack) : 1e30;
            delta = std::min(static_cast<double>(other.z[n]) - p.formation_drop, ceiling) - g;
        } else if (dany < p.blend) {
            // Outside every surface: the CORRECTION the nearest surface point needs (surface minus drop minus graded ground there),
            // faded out with distance. A correction, not a re-targeting: a batter that rises beside the road is never pulled down.
            const double gq = triangulated_height(graded, any.qx[n], any.qy[n]);
            delta = static_cast<double>(any.z[n]) - p.formation_drop - gq;
            if (da < 1e29) {
                // beside asphalt (the end of a road, a gap in the footway) the same ceiling as under the footway, as a bounded correction
                const double ceiling = static_cast<double>(asphalt.z[n]) - p.formation_drop + p.rise_slope * std::max(0.0, da - p.ceiling_slack);
                delta = std::min(delta, std::max(ceiling - g, -p.max_ceiling_correction));
            }
            w = smooth_fade(dany, p.blend);
        } else {
            continue;
        }
        // A structure keeps the graded ground. Between max_step / 2 and max_step the correction falls back to nothing (a tent), so the terrain meets a
        // vertex the imprint leaves alone without a step (the imprint is 1-Lipschitz in the gap: the terrain never changes faster than the
        // surface does, at every bridge or tunnel end and ramp).
        const double gap = std::abs(delta);
        if (gap >= p.max_step) continue;
        const double applied = std::copysign(std::min(gap, p.max_step - gap), delta);   // a tent: follows the gap up to max_step / 2, then falls back at the same slope
        grid.h[n] = static_cast<float>(g + w * applied);
    }
}
}  // namespace

void imprint_road_surfaces(HeightGrid& grid, const std::vector<ImprintSurface>& surfaces, const ImprintParams& p) {
    if (grid.nx < 1 || grid.ny < 1 || surfaces.empty()) return;
    const HeightGrid graded = grid;
    imprint_impl(grid, graded, surfaces, p, 0, grid.nx - 1, 0, grid.ny - 1);
}

void imprint_road_surfaces_region(HeightGrid& grid, const HeightGrid& graded, const ImprintSources& sources, const ImprintParams& p, int a0, int a1, int b0, int b1) {
    imprint_impl(grid, graded, sources.surfaces, p, a0, a1, b0, b1);
}

ImprintSources collect_imprint_surfaces(const HeightGrid& grid, const WorldCache& cache, const ImprintParams& p) {
    return collect_imprint_surfaces(grid, cache.params().tile_size, [&cache](TileKey k) { return cache.road_mesh(k); }, p);
}

ImprintSources collect_imprint_surfaces(const HeightGrid& grid, double tile, const std::function<std::shared_ptr<const MeshChunk>(TileKey)>& road_mesh, const ImprintParams& p) {
    ImprintSources out;
    if (grid.nx < 1 || grid.ny < 1) return out;
    const double ceiling_reach = p.rise_slope > 0 ? p.ceiling_slack + p.max_ceiling_correction / p.rise_slope : p.ceiling_slack;
    const double margin = std::max(p.blend, ceiling_reach);
    const TileKey k0 = tile_of({grid.x0 - margin, grid.y0 - margin}, tile);
    const TileKey k1 = tile_of({grid.x(grid.nx - 1) + margin, grid.y(grid.ny - 1) + margin}, tile);
    for (std::int64_t j = k0.j; j <= k1.j; ++j) {
        for (std::int64_t i = k0.i; i <= k1.i; ++i) {
            std::shared_ptr<const MeshChunk> chunk = road_mesh({i, j});
            if (!chunk) continue;
            out.held.push_back(chunk);
            for (const auto& [cls, buf] : chunk->surfaces) out.surfaces.push_back({chunk->origin, &buf, cls == "asphalt"});
        }
    }
    return out;
}

void imprint_road_surfaces(HeightGrid& grid, const ImprintSources& sources, const ImprintParams& p) { imprint_road_surfaces(grid, sources.surfaces, p); }

void imprint_road_surfaces(HeightGrid& grid, const WorldCache& cache, const ImprintParams& p) {
    const ImprintSources sources = collect_imprint_surfaces(grid, cache, p);
    imprint_road_surfaces(grid, sources.surfaces, p);
}

}  // namespace cp
