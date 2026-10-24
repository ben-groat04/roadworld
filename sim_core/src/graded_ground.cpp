#include "cp/graded_ground.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

#include "cp/lanes.h"

namespace cp {

namespace {

// How far beyond a road's grading box a tile still counts as touched: the smoothing pass reaches this far (its halo is relax_iters / 2
// + relax_margin + 1 m = 13 m with the UK rules; grading.h GradingParams).
constexpr double kReachMarginM = 16.0;
// How far a rebuilt road-surface chunk can matter to the imprint: the blend and ceiling reach (about 6 m) plus a triangle that overhangs
// its chunk.
constexpr double kImprintReachM = 16.0;
// Spatial index cell (a grading box is tens to a few hundred metres wide).
constexpr double kIndexCellM = 128.0;
// Neighbour queries grow the boxes by this much: the road boxes prepare_grading_roads compares are recomputed from the classified
// roads (terraced wall plans widen a box after the walls are planned), so the index must find every road prepare could pair.
constexpr double kBoxSlackM = 24.0;
// Roads prepared together are batched by the 512 m cell their box centre is in (a one-road edit is one batch).
constexpr double kBatchCellM = 512.0;

using Clock = std::chrono::steady_clock;
double ms_since(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }

bool overlaps(const Box2& b, double x0, double y0, double x1, double y1, double margin) {
    return !(b.x1 + margin < x0 || b.x0 - margin > x1 || b.y1 + margin < y0 || b.y0 - margin > y1);
}
bool boxes_overlap(const Box2& a, const Box2& b) { return !(b.x1 < a.x0 || b.x0 > a.x1 || b.y1 < a.y0 || b.y0 > a.y1); }

// Do the coarse segment boxes of any road reach the block (grown by margin)?
bool block_near(const std::vector<GradingRoad>& roads, double x0, double y0, double x1, double y1, double margin) {
    for (const GradingRoad& r : roads) {
        if (r.seg_boxes.empty()) {
            if (overlaps(r.bbox, x0, y0, x1, y1, margin)) return true;
            continue;
        }
        for (const Box2& b : r.seg_boxes)
            if (overlaps(b, x0, y0, x1, y1, margin)) return true;
    }
    return false;
}

bool same_tier(const TierSet& a, const TierSet& b) {
    if (a.n != b.n || a.cut != b.cut || a.plat != b.plat || a.nat != b.nat) return false;
    for (int k = 0; k < kMaxWallTiers; ++k)
        if (a.a[k] != b.a[k] || a.z[k] != b.z[k]) return false;
    return true;
}

bool same_plan(const WallPlan& a, const WallPlan& b) {
    return a.present == b.present && a.sup == b.sup && a.cut == b.cut && a.full == b.full && a.wing == b.wing && a.over == b.over && a.fw == b.fw && same_tier(a.t, b.t) && a.has_base == b.has_base &&
           same_tier(a.base, b.base) && a.base_stairs == b.base_stairs && a.base_h == b.base_h && a.base_mt == b.base_mt && a.base_kind == b.base_kind && a.stairs == b.stairs && a.mt == b.mt &&
           a.kind == b.kind && a.own == b.own && a.rock == b.rock && a.needs == b.needs && a.h == b.h && a.n_stairs == b.n_stairs && a.reach_e == b.reach_e && a.along_max == b.along_max &&
           a.has_alt == b.has_alt && same_tier(a.alt, b.alt) && a.sw == b.sw;
}

bool same_sample(const GradingSample& a, const GradingSample& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.wwL == b.wwL && a.wwR == b.wwR && a.wL == b.wL && a.wR == b.wR && a.br == b.br && a.tu == b.tu && a.supL == b.supL && a.supR == b.supR &&
           a.fwL == b.fwL && a.fwR == b.fwR && same_plan(a.pL, b.pL) && same_plan(a.pR, b.pR);
}

// Two sampled roads that grade identically: the same type and width and the same stations (the input fields; classification follows from them and the ground).
bool same_input_road(const SampledRoad& a, const SampledRoad& b) {
    if (a.type_id != b.type_id || a.half_width != b.half_width || a.dual != b.dual || a.median_gap != b.median_gap || a.samples.size() != b.samples.size()) return false;
    for (std::size_t k = 0; k < a.samples.size(); ++k) {
        const RoadSample &p = a.samples[k], &q = b.samples[k];
        if (p.s != q.s || p.x != q.x || p.y != q.y || p.z != q.z || p.h != q.h || p.br != q.br || p.tu != q.tu) return false;
    }
    return true;
}

// Where a prepared road can change the ground: its samples (in runs, so a long or diagonal road is not one big box) grown by the reach its grading really
// has (GradingRoad::reach, or the run-out beyond a free end) and the smoothing halo; not the worst-case cap road_box uses.
void tight_boxes(const SampledRoad& road, const GradingRoad& g, double slack, std::vector<Box2>& out) {
    const std::vector<RoadSample>& S = road.samples;
    const double m = std::max(g.reach, g.end_ext) + slack;
    constexpr std::size_t kRun = 6;
    for (std::size_t i = 0; i < S.size(); i += kRun - 1) {
        Box2 b{1e18, 1e18, -1e18, -1e18};
        for (std::size_t k = i; k < std::min(S.size(), i + kRun); ++k) {
            b.x0 = std::min(b.x0, S[k].x); b.x1 = std::max(b.x1, S[k].x);
            b.y0 = std::min(b.y0, S[k].y); b.y1 = std::max(b.y1, S[k].y);
        }
        out.push_back(Box2{b.x0 - m, b.y0 - m, b.x1 + m, b.y1 + m});
        if (i + kRun >= S.size()) break;
    }
}

bool same_box(const Box2& a, const Box2& b) { return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1; }

// Every road-wide field of a prepared road (everything but the stations): a change here can change the road's ground anywhere along it.
bool same_road_wide(const GradingRoad& a, const GradingRoad& b) {
    if (a.half_width != b.half_width || a.reach != b.reach || a.end_ext != b.end_ext || a.samples.size() != b.samples.size() || a.planes.size() != b.planes.size() || !same_box(a.bbox, b.bbox) ||
        !same_box(a.core, b.core) || a.seg_boxes.size() != b.seg_boxes.size())
        return false;
    for (std::size_t k = 0; k < a.planes.size(); ++k) {
        const PortalPlane &p = a.planes[k], &q = b.planes[k];
        if (p.k0 != q.k0 || p.k1 != q.k1 || p.x != q.x || p.y != q.y || p.nx != q.nx || p.ny != q.ny) return false;
    }
    return true;
}

Box2 grow(const Box2& b, double m) { return Box2{b.x0 - m, b.y0 - m, b.x1 + m, b.y1 + m}; }
// Tiles kept by the executor for block-wise regrades (about 0.5 MB each).
constexpr std::size_t kTileCacheMax = 128;
// The imprint of a vertex reads graded ground and surfaces within ~6 m: the vertices around the regraded blocks it recomputes.
constexpr int kImprintRingVerts = 8;

}  // namespace

GradedGround::GradedGround(const Heightfield& terrain, const RoadGraph& graph, GradedGroundParams params)
    : hf_(terrain), graph_(graph), params_(std::move(params)) {
    const double c = hf_.cell();
    const double per = c / params_.mesh_res;
    // Whole numbers of mesh steps per cell: the mesh and the half-metre texels stay aligned to the cell corners.
    enabled_ = params_.tile_cells > 0 && params_.mesh_res > 0 && c >= params_.mesh_res && std::abs(per - std::round(per)) < 1e-9 && graph_.region() != nullptr &&
               !hf_.empty() && hf_.nx() > 1 && hf_.ny() > 1;
    natural_ = ground_fn(hf_);
    if (graph_.region()) {
        if (params_.imprint_from_region) {
            const ImprintParams from = ImprintParams::from_rules(graph_.region()->render);
            params_.imprint_params.rise_slope = from.rise_slope;
            params_.imprint_params.max_ceiling_correction = from.max_ceiling_correction;
        }
        gp_ = GradingParams::from_rules(graph_.region()->grading);
        gp_.formation_drop = params_.imprint_params.formation_drop;
        gp_.chunk_neighbours = params_.chunked_neighbours;
    }
}

bool GradedGround::tile_extent(int i, int j, double& x0, double& y0, int& nx, int& ny) const {
    const int cells_x = std::min(params_.tile_cells, (hf_.nx() - 1) - i * params_.tile_cells);
    const int cells_y = std::min(params_.tile_cells, (hf_.ny() - 1) - j * params_.tile_cells);
    if (i < 0 || j < 0 || cells_x <= 0 || cells_y <= 0) return false;
    x0 = hf_.origin().x + i * params_.tile_cells * hf_.cell();
    y0 = hf_.origin().y + j * params_.tile_cells * hf_.cell();
    nx = static_cast<int>(std::lround(cells_x * hf_.cell() / params_.mesh_res));
    ny = static_cast<int>(std::lround(cells_y * hf_.cell() / params_.mesh_res));
    return true;
}

const GroundTile* GradedGround::tile(TileKey key) const {
    const auto it = tiles_.find(key);
    return it == tiles_.end() ? nullptr : &it->second;
}

bool GradedGround::graded(double x, double y) const {
    const double tm = params_.tile_cells * hf_.cell();
    const TileKey k{static_cast<std::int64_t>(std::floor((x - hf_.origin().x) / tm)), static_cast<std::int64_t>(std::floor((y - hf_.origin().y) / tm))};
    return tiles_.count(k) != 0;
}

double GradedGround::height(double x, double y) const {
    const double tm = params_.tile_cells * hf_.cell();
    const TileKey k{static_cast<std::int64_t>(std::floor((x - hf_.origin().x) / tm)), static_cast<std::int64_t>(std::floor((y - hf_.origin().y) / tm))};
    const auto it = tiles_.find(k);
    if (it == tiles_.end()) return natural_height(x, y);
    const GroundTile& t = it->second;
    // clamp to the tile proper (the halo is only there for normals)
    const double cx = std::clamp(x, t.x0, t.x0 + t.nx * params_.mesh_res), cy = std::clamp(y, t.y0, t.y0 + t.ny * params_.mesh_res);
    return triangulated_height(t.grid, cx, cy);
}

double GradedGround::slope(double x, double y) const {
    constexpr double h = 3.0;
    const double gx = (height(x + h, y) - height(x - h, y)) / (2 * h), gy = (height(x, y + h) - height(x, y - h)) / (2 * h);
    return std::sqrt(gx * gx + gy * gy);
}

bool GradedGround::resample(const Edge& e, Rec& out) {
    const RegionPack* region = graph_.region();
    if (!region) return false;
    const RoadType* rt = region->road_type(e.road_type);
    if (!rt) return false;
    const double hw = cross_section_width(instantiate_lanes(e, *rt, region->driving_side)) / 2;
    out.road = sample_edge_for_grading(e, rt->id, hw, rt->dual, rt->median_gap, gp_);
    if (out.road.samples.size() < 2) return false;
    classify_road(out.road, natural_, gp_, StructureMode::Authored);
    out.box = road_box(out.road, gp_);
    if (params_.chunked_neighbours) out.chunks = road_chunk_boxes(out.road, gp_);
    else out.chunks = {out.box};
    footprint_of(out, out.footprint);
    return true;
}

void GradedGround::footprint_of(Rec& r, std::vector<TileKey>& out) const {
    out.clear();
    Box2 sb{1e18, 1e18, -1e18, -1e18};
    for (const RoadSample& s : r.road.samples) {
        sb.x0 = std::min(sb.x0, s.x);
        sb.x1 = std::max(sb.x1, s.x);
        sb.y0 = std::min(sb.y0, s.y);
        sb.y1 = std::max(sb.y1, s.y);
    }
    // the box margin (wall-start reach and more) beyond the samples, plus the smoothing halo
    const double margin = std::max({r.box.x1 - sb.x1, sb.x0 - r.box.x0, r.box.y1 - sb.y1, sb.y0 - r.box.y0, 0.0}) + kReachMarginM;
    const double tm = params_.tile_cells * hf_.cell();
    r.margin = margin;
    std::set<TileKey> seen;
    for (const RoadSample& s : r.road.samples) {
        const int i0 = static_cast<int>(std::floor((s.x - margin - hf_.origin().x) / tm)), i1 = static_cast<int>(std::floor((s.x + margin - hf_.origin().x) / tm));
        const int j0 = static_cast<int>(std::floor((s.y - margin - hf_.origin().y) / tm)), j1 = static_cast<int>(std::floor((s.y + margin - hf_.origin().y) / tm));
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                double x0, y0;
                int nx, ny;
                if (tile_extent(i, j, x0, y0, nx, ny)) seen.insert({i, j});
            }
    }
    out.assign(seen.begin(), seen.end());
}

void GradedGround::index_add(EdgeId id, const std::vector<Box2>& chunks) {
    for (const Box2& box : chunks) {
        const std::int64_t i0 = static_cast<std::int64_t>(std::floor(box.x0 / kIndexCellM)), i1 = static_cast<std::int64_t>(std::floor(box.x1 / kIndexCellM));
        const std::int64_t j0 = static_cast<std::int64_t>(std::floor(box.y0 / kIndexCellM)), j1 = static_cast<std::int64_t>(std::floor(box.y1 / kIndexCellM));
        for (std::int64_t j = j0; j <= j1; ++j)
            for (std::int64_t i = i0; i <= i1; ++i) {
                std::vector<EdgeId>& v = index_[{i, j}];
                if (std::find(v.begin(), v.end(), id) == v.end()) v.push_back(id);
            }
    }
}
void GradedGround::index_remove(EdgeId id, const std::vector<Box2>& chunks) {
    for (const Box2& box : chunks) {
        const std::int64_t i0 = static_cast<std::int64_t>(std::floor(box.x0 / kIndexCellM)), i1 = static_cast<std::int64_t>(std::floor(box.x1 / kIndexCellM));
        const std::int64_t j0 = static_cast<std::int64_t>(std::floor(box.y0 / kIndexCellM)), j1 = static_cast<std::int64_t>(std::floor(box.y1 / kIndexCellM));
        for (std::int64_t j = j0; j <= j1; ++j)
            for (std::int64_t i = i0; i <= i1; ++i) {
                const auto it = index_.find({i, j});
                if (it == index_.end()) continue;
                std::vector<EdgeId>& v = it->second;
                v.erase(std::remove(v.begin(), v.end(), id), v.end());
                if (v.empty()) index_.erase(it);
            }
    }
}
void GradedGround::query_boxes(const Box2& box, double margin, std::set<EdgeId>& out) const {
    const Box2 q{box.x0 - margin, box.y0 - margin, box.x1 + margin, box.y1 + margin};
    const std::int64_t i0 = static_cast<std::int64_t>(std::floor(q.x0 / kIndexCellM)), i1 = static_cast<std::int64_t>(std::floor(q.x1 / kIndexCellM));
    const std::int64_t j0 = static_cast<std::int64_t>(std::floor(q.y0 / kIndexCellM)), j1 = static_cast<std::int64_t>(std::floor(q.y1 / kIndexCellM));
    for (std::int64_t j = j0; j <= j1; ++j)
        for (std::int64_t i = i0; i <= i1; ++i) {
            const auto it = index_.find({i, j});
            if (it == index_.end()) continue;
            for (const EdgeId& id : it->second) {
                if (out.count(id)) continue;
                const auto r = recs_.find(id);
                if (r == recs_.end()) continue;
                for (const Box2& c : r->second.chunks)
                    if (boxes_overlap(c, q)) {
                        out.insert(id);
                        break;
                    }
            }
        }
}
void GradedGround::query_road(EdgeId id, double margin, std::set<EdgeId>& out) const {
    for (const Box2& c : recs_.at(id).chunks) query_boxes(c, margin, out);
}

void GradedGround::mark_box_tiles(const Box2& box, DirtyMap& dirty_tiles) const {
    const double tm = params_.tile_cells * hf_.cell();
    const int i0 = static_cast<int>(std::floor((box.x0 - hf_.origin().x) / tm)), i1 = static_cast<int>(std::floor((box.x1 - hf_.origin().x) / tm));
    const int j0 = static_cast<int>(std::floor((box.y0 - hf_.origin().y) / tm)), j1 = static_cast<int>(std::floor((box.y1 - hf_.origin().y) / tm));
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) {
            double x0, y0;
            int nx, ny;
            if (tile_extent(i, j, x0, y0, nx, ny)) dirty_tiles[{i, j}].boxes.push_back(box);
        }
}

void GradedGround::mark_tile_whole(const TileKey& key, DirtyMap& dirty_tiles) const { dirty_tiles[key].whole = true; }

void GradedGround::mark_prepared_change(const Rec& r, const GradingRoad* old, DirtyMap& dirty_tiles) const {
    if (!old || !same_road_wide(*old, r.graded)) {   // new, or something that applies along the whole road changed: all of its reach (not whole tiles)
        for (const TileKey& k : r.footprint) dirty_tiles[k];
        std::vector<Box2> tb;
        tight_boxes(r.road, r.graded, kReachMarginM + 8.0, tb);
        if (old) tight_boxes(r.road, *old, kReachMarginM + 8.0, tb);
        for (const Box2& c : tb) mark_box_tiles(c, dirty_tiles);
        return;
    }
    // Only stations changed: the tiles within the road's reach of each changed station (and of its neighbours along the road).
    const std::vector<GradingSample>& a = old->samples;
    const std::vector<GradingSample>& b = r.graded.samples;
    for (std::size_t i = 0; i < b.size(); ++i) {
        if (same_sample(a[i], b[i])) continue;
        const std::size_t lo = i > 0 ? i - 1 : 0, hi = std::min(i + 1, b.size() - 1);
        for (std::size_t k = lo; k <= hi; ++k) {
            const double m = r.margin;
            mark_box_tiles(Box2{b[k].x - m, b[k].y - m, b[k].x + m, b[k].y + m}, dirty_tiles);
        }
    }
}

void GradedGround::prepare_batch(const std::vector<EdgeId>& members, GradedGroundUpdate& stat, DirtyMap& dirty_tiles) {
    const auto t0 = Clock::now();
    // One prepare call over `active` roads with the roads `context_of` reaches (their direct neighbours) as geometry-only context.
    // Returns the prepared roads of `active` in ascending id order and, per active road, whether it has shared-structure samples.
    auto run = [&](const std::vector<EdgeId>& active, int extra_hops, std::vector<GradingRoad>& graded, std::vector<char>& sup, const std::vector<EdgeId>* also_active) {
        std::set<EdgeId> act(active.begin(), active.end());
        if (also_active) act.insert(also_active->begin(), also_active->end());
        std::set<EdgeId> ctx = act;
        std::set<EdgeId> frontier = act;
        for (int h = 0; h <= extra_hops; ++h) {
            std::set<EdgeId> next;
            for (const EdgeId& id : frontier) query_road(id, kBoxSlackM, next);
            frontier.clear();
            for (const EdgeId& id : next)
                if (ctx.insert(id).second) frontier.insert(id);
        }
        std::vector<EdgeId> ids(ctx.begin(), ctx.end());   // ascending: the order a from-scratch prepare of every road sees them in
        std::vector<SampledRoad> roads;
        roads.reserve(ids.size());
        std::vector<char> mask(ids.size(), 0);
        for (std::size_t k = 0; k < ids.size(); ++k) {
            roads.push_back(recs_.at(ids[k]).road);
            mask[k] = act.count(ids[k]) ? 1 : 0;
        }
        std::vector<WallMemo*> memos(ids.size(), nullptr);
        for (std::size_t k = 0; k < ids.size(); ++k)
            if (mask[k]) {
                Rec& rc = recs_.at(ids[k]);
                if (!rc.memo) rc.memo = std::make_unique<WallMemo>();
                memos[k] = rc.memo.get();
            }
        std::vector<GradingRoad> out = prepare_grading_roads(roads, natural_, gp_, &mask, exec_threads_, &memos);   // out follows the active roads in order
        for (WallMemo* m : memos)
            if (m) {
                stat.samples_planned += static_cast<long>(m->computed);
                stat.samples_reused += static_cast<long>(m->reused);
                m->computed = m->reused = 0;
            }
        graded.clear();
        sup.clear();
        std::size_t o = 0;
        std::vector<EdgeId> order;
        for (std::size_t k = 0; k < ids.size(); ++k) {
            if (!mask[k]) continue;
            order.push_back(ids[k]);
            bool s = false;
            for (const RoadSample& q : roads[k].samples) s = s || q.sL || q.sR;
            sup.push_back(s ? 1 : 0);
            graded.push_back(std::move(out[o++]));
        }
        stat.roads_in_prepare += static_cast<int>(ids.size());
        return order;
    };
    std::vector<GradingRoad> g1;
    std::vector<char> sup1;
    const std::vector<EdgeId> order1 = run(members, 0, g1, sup1, nullptr);
    std::vector<EdgeId> supers;
    std::map<EdgeId, GradingRoad> before;   // the prepared forms being replaced (for the change marks)
    std::set<EdgeId> had;
    for (std::size_t k = 0; k < order1.size(); ++k) {
        Rec& r = recs_.at(order1[k]);
        if (r.prepared) {
            before.emplace(order1[k], std::move(r.graded));
            had.insert(order1[k]);
        }
        r.graded = std::move(g1[k]);
        r.graded.nbr.clear();
        r.prepared = true;
        r.has_sup = sup1[k] != 0;
        if (r.has_sup) supers.push_back(order1[k]);
    }
    if (!supers.empty()) {
        // A shared structure reads the neighbours' final walls: prepare those too (their own walls need their neighbours' geometry:
        // one more hop of context) and take the result for the shared-structure roads only.
        std::set<EdgeId> nb;
        for (const EdgeId& id : supers) query_road(id, kBoxSlackM, nb);
        const std::vector<EdgeId> nbv(nb.begin(), nb.end());
        std::vector<GradingRoad> g2;
        std::vector<char> sup2;
        const std::vector<EdgeId> order2 = run(supers, 0, g2, sup2, &nbv);
        for (std::size_t k = 0; k < order2.size(); ++k)
            if (std::binary_search(supers.begin(), supers.end(), order2[k])) {
                Rec& r = recs_.at(order2[k]);
                r.graded = std::move(g2[k]);
                r.graded.nbr.clear();
            }
    }
    for (const EdgeId& id : order1) {
        const Rec& r = recs_.at(id);
        const auto it = before.find(id);
        mark_prepared_change(r, it == before.end() ? nullptr : &it->second, dirty_tiles);
    }
    stat.roads_reprepared += static_cast<int>(members.size());
    stat.ms_prepare += ms_since(t0);
}

void GradedGround::make_job(const TileKey& key, const GradingPlan& plan, Job& job, const TileDirty& dirty) {
    double x0 = 0, y0 = 0;
    int nx = 0, ny = 0;
    tile_extent(static_cast<int>(key.i), static_cast<int>(key.j), x0, y0, nx, ny);
    const double res = params_.mesh_res;
    // The roads that can reach the tile, and their direct neighbours (a slope never reaches across a neighbour: nbr), ascending by id.
    std::set<EdgeId> reach, ids;
    query_boxes(Box2{x0 - 1, y0 - 1, x0 + nx * res + 1, y0 + ny * res + 1}, kReachMarginM, reach);
    ids = reach;
    for (const EdgeId& id : reach) query_road(id, kBoxSlackM, ids);
    for (const EdgeId& id : ids) job.roads.push_back(recs_.at(id).graded);
    for (std::size_t a = 0; a < job.roads.size(); ++a)
        for (std::size_t b = 0; b < job.roads.size(); ++b)
            {
                if (a == b) continue;
                bool hit = false;
                for (const Box2& x : job.roads[a].chunks) {
                    for (const Box2& y : job.roads[b].chunks)
                        if (boxes_overlap(x, y)) { hit = true; break; }
                    if (hit) break;
                }
                if (hit) job.roads[a].nbr.push_back(static_cast<int>(b));
            }
    job.tile.key = key;
    job.tile.x0 = x0;
    job.tile.y0 = y0;
    job.tile.nx = nx;
    job.tile.ny = ny;
    job.tile.grid = HeightGrid(x0 - res, y0 - res, res, nx + 3, ny + 3, 0.0f);
    if (params_.imprint)
        job.sources = collect_imprint_surfaces(job.tile.grid, plan.mesh_tile_size, [this](TileKey k) { const auto it = mesh_.find(k); return it == mesh_.end() ? std::shared_ptr<const MeshChunk>() : it->second; }, params_.imprint_params);
    const int V = nx + 3, W = ny + 3;
    const int bv = std::max(8, params_.block_verts);
    // Block-wise regrade: with the tile's previous result at hand (same grid) a block no dirty box reaches is copied, not graded.
    const auto pit = tcache_.find(key);
    if (pit != tcache_.end() && !dirty.whole && pit->second->graded.nx == V && pit->second->graded.ny == W && pit->second->final_.nx == V && pit->second->final_.ny == W) job.prev = pit->second;
    int da0 = V, da1 = -1, db0 = W, db1 = -1;
    for (int b0 = 0; b0 < W; b0 += bv)
        for (int a0 = 0; a0 < V; a0 += bv) {
            Block blk{a0, std::min(a0 + bv - 1, V - 1), b0, std::min(b0 + bv - 1, W - 1), false};
            if (job.prev) {
                const Box2 bb{job.tile.grid.x(blk.a0), job.tile.grid.y(blk.b0), job.tile.grid.x(blk.a1), job.tile.grid.y(blk.b1)};
                bool hit = false;
                for (const Box2& d : dirty.boxes)
                    if (boxes_overlap(bb, d)) { hit = true; break; }
                blk.copy = !hit;
                if (hit) { da0 = std::min(da0, blk.a0); da1 = std::max(da1, blk.a1); db0 = std::min(db0, blk.b0); db1 = std::max(db1, blk.b1); }
            }
            job.blocks.push_back(blk);
        }
    if (job.prev) {   // the imprint recomputes the dirty blocks and a ring around them; elsewhere the previous final heights stay
        job.ra0 = std::max(0, da0 - kImprintRingVerts); job.ra1 = std::min(V - 1, da1 + kImprintRingVerts);
        job.rb0 = std::max(0, db0 - kImprintRingVerts); job.rb1 = std::min(W - 1, db1 + kImprintRingVerts);
    }
}

void GradedGround::grade_block(Job& job, const Block& blk, GradeWorkspace& ws, std::vector<float>& scratch) const {
    HeightGrid& grid = job.tile.grid;
    if (blk.copy) {
        for (int b = blk.b0; b <= blk.b1; ++b)
            for (int a = blk.a0; a <= blk.a1; ++a) grid.at(a, b) = job.prev->graded.at(a, b);
        return;
    }
    const double res = params_.mesh_res;
    const double bx0 = grid.x(blk.a0), bx1 = grid.x(blk.a1), by0 = grid.y(blk.b0), by1 = grid.y(blk.b1);
    if (!block_near(job.roads, bx0, by0, bx1, by1, kReachMarginM)) {
        for (int b = blk.b0; b <= blk.b1; ++b)
            for (int a = blk.a0; a <= blk.a1; ++a) grid.at(a, b) = static_cast<float>(triangulated_height(hf_, grid.x(a), grid.y(b)));
        return;
    }
    // grade at half-metre texels, keep every second one
    const int tx = 2 * (blk.a1 - blk.a0) + 1, ty = 2 * (blk.b1 - blk.b0) + 1;
    scratch.assign(static_cast<std::size_t>(tx) * static_cast<std::size_t>(ty), 0.0f);
    grade_tile_smooth_into(job.roads, gp_, TileSpec{bx0, by0, tx, ty, res * 0.5}, natural_, scratch.data(), nullptr, ws);
    for (int b = blk.b0; b <= blk.b1; ++b)
        for (int a = blk.a0; a <= blk.a1; ++a)
            grid.at(a, b) = scratch[static_cast<std::size_t>(2 * (b - blk.b0)) * static_cast<std::size_t>(tx) + static_cast<std::size_t>(2 * (a - blk.a0))];
}

std::size_t GradedGround::thread_count() const {
    if (params_.threads > 0) return static_cast<std::size_t>(params_.threads);
    return std::max<std::size_t>(1, std::min<std::size_t>(12, std::thread::hardware_concurrency()));
}

void GradedGround::run_parallel(std::size_t max_threads, std::size_t n, const std::function<void(std::size_t, std::size_t)>& fn) {
    if (n == 0) return;
    const std::size_t threads = std::min(max_threads, n);
    if (threads <= 1) {
        for (std::size_t i = 0; i < n; ++i) fn(i, 0);
        return;
    }
    std::atomic<std::size_t> next{0};
    auto worker = [&](std::size_t id) {
        for (std::size_t i = next.fetch_add(1); i < n; i = next.fetch_add(1)) fn(i, id);
    };
    std::vector<std::thread> pool;
    for (std::size_t t = 1; t < threads; ++t) pool.emplace_back(worker, t);
    worker(0);
    for (std::thread& t : pool) t.join();
}

GradedGroundUpdate GradedGround::update(const WorldCache& cache, const ChangeList& changes) {
    GradedGroundUpdate out;
    if (!enabled_) return out;
    const auto t_all = Clock::now();
    const std::shared_ptr<GradingPlan> plan = plan_update(cache, changes);
    execute(*plan);
    publish(*plan);
    out = plan->stat;
    for (std::size_t k = 0; k < plan->jobs.size(); ++k) apply_job(*plan, k, out);
    for (std::size_t k = 0; k < plan->restores.size(); ++k) apply_restore(*plan, k, out);
    out.ms_total = ms_since(t_all);
    return out;
}

std::shared_ptr<GradingPlan> GradedGround::plan_update(const WorldCache& cache, const ChangeList& changes) {
    auto plan = std::make_shared<GradingPlan>();
    if (!enabled_) return plan;
    ++update_no_;
    plan->seq = ++plan_seq_;
    plan->threads = static_cast<int>(thread_count());
    plan->mesh_tile_size = cache.params().tile_size;
    std::set<EdgeId> dirty;
    bool all = !initialised_;
    for (const LayerChanges& l : changes.layers) {
        if (l.objects.everything) all = true;
        dirty.insert(l.objects.edges.begin(), l.objects.edges.end());
    }
    initialised_ = true;
    plan->all = all;
    if (all) {
        for (const auto& [id, e] : graph_.edges()) plan->edges.push_back({id, true, e});
    } else {
        for (const EdgeId& id : dirty) {
            const Edge* e = graph_.edge(id);
            if (e) plan->edges.push_back({id, true, *e});
            else plan->edges.push_back({id, false, Edge{}});
        }
    }
    // The road surfaces the imprint reads: everything on the first plan, else the chunks the cache rebuilt.
    if (all) {
        plan->mesh_reset = true;
        for (const TileKey& k : cache.tiles(kLayerRoadMesh)) plan->mesh.emplace_back(k, cache.road_mesh(k));
    } else if (const LayerChanges* mesh = changes.find(kLayerRoadMesh)) {
        for (const TileVersion& v : mesh->added) plan->mesh.emplace_back(v.tile, cache.road_mesh(v.tile));
        for (const TileVersion& v : mesh->changed) plan->mesh.emplace_back(v.tile, cache.road_mesh(v.tile));
        for (const TileKey& k : mesh->removed) plan->mesh.emplace_back(k, std::shared_ptr<const MeshChunk>());
        for (const auto& [k, c] : plan->mesh) plan->mesh_tiles.push_back(k);
    }
    return plan;
}

void GradedGround::plan_tiles(GradingPlan& plan) {
    GradedGroundUpdate& stat = plan.stat;
    const auto t_all = Clock::now();
    exec_threads_ = std::max(1, plan.threads);
    if (plan.mesh_reset) mesh_.clear();
    for (const auto& [k, c] : plan.mesh) {
        if (c) mesh_[k] = c;
        else mesh_.erase(k);
    }
    std::set<EdgeId> dirty;
    std::map<EdgeId, const Edge*> now;   // the edges as they are after this plan's edits
    for (const GradingPlan::EdgeIn& in : plan.edges) {
        dirty.insert(in.id);
        if (in.present) now[in.id] = &in.edge;
    }
    if (plan.all)
        for (const auto& [id, r] : recs_) dirty.insert(id);   // roads the graph no longer has

    DirtyMap dirty_tiles;
    std::vector<Box2> changed_boxes, old_tight;   // changed_boxes: worst-case boxes (who is a neighbour); old_tight: where the old roads really reached
    const auto t_sample = Clock::now();
    for (const EdgeId& id : dirty) {
        const auto old = recs_.find(id);
        const auto e = now.find(id);
        Rec nr;
        bool have_new = false;
        if (e != now.end()) have_new = resample(*e->second, nr);
        // An edge the cache reported (it sits in a rebuilt mesh chunk) whose stations did not change grades as before: nothing of it is redone.
        if (have_new && old != recs_.end() && old->second.prepared && same_input_road(old->second.road, nr.road)) {
            ++stat.roads_unchanged;
            continue;
        }
        if (old != recs_.end()) {
            for (const TileKey& k : old->second.footprint) {
                dirty_tiles[k];
                if (--refs_[k] <= 0) {
                    refs_.erase(k);
                    mark_tile_whole(k, dirty_tiles);   // no road reaches it any more: it goes back to the natural terrain
                }
            }
            changed_boxes.insert(changed_boxes.end(), old->second.chunks.begin(), old->second.chunks.end());
            if (old->second.prepared) tight_boxes(old->second.road, old->second.graded, kReachMarginM + 8.0, old_tight);
            else for (const Box2& c : old->second.chunks) old_tight.push_back(grow(c, kReachMarginM + 8.0));
            index_remove(id, old->second.chunks);
            recs_.erase(old);
        }
        if (have_new) {
            ++stat.roads_resampled;
            for (const TileKey& k : nr.footprint) {
                dirty_tiles[k];
                ++refs_[k];
            }
            changed_boxes.insert(changed_boxes.end(), nr.chunks.begin(), nr.chunks.end());
            index_add(id, nr.chunks);
            recs_[id] = std::move(nr);
        }
    }
    stat.ms_sample = ms_since(t_sample);
    // The roads that changed reach as far as their (old and new) grading boxes plus the smoothing halo: the blocks there are regraded.
    // The imprint follows the drawn road surfaces: the surfaces the cache redrew belong to the changed roads (their boxes cover the junction
    // and kerb work around them), and when only road-surface chunks were rebuilt (no edge changed) the whole chunks are marked.
    for (const Box2& cb : old_tight) mark_box_tiles(cb, dirty_tiles);   // (the new roads are marked from their prepared form, in prepare_batch)
    if (!plan.all && changed_boxes.empty()) {
        const double ts = plan.mesh_tile_size;
        for (const TileKey& k : plan.mesh_tiles)
            mark_box_tiles(Box2{k.i * ts - kImprintReachM, k.j * ts - kImprintReachM, (k.i + 1) * ts + kImprintReachM, (k.j + 1) * ts + kImprintReachM}, dirty_tiles);
    }
    {   // A road's remembered wall answers hold only while the roads around its samples are as they were: forget the samples near any changed box.
        std::set<EdgeId> near;
        for (const Box2& cb : changed_boxes) query_boxes(cb, 2 * kBoxSlackM + 32.0, near);
        for (const EdgeId& id : near) {
            Rec& rc = recs_.at(id);
            if (rc.memo) rc.memo->invalidate_near(rc.road.samples, wall_window(rc.road.half_width, gp_), changed_boxes);
        }
    }
    // Roads whose grading boxes overlap a changed road interact with it (walls, medians): hop 1, re-prepared. A road two hops away is
    // affected only through a shared structure (its `has_sup` samples read hop 1's final walls): re-prepared when it has any.
    // The tiles that can change with them are marked from the difference between their old and new prepared forms (prepare_batch).
    std::set<EdgeId> hop1, redo;
    for (const EdgeId& id : dirty)
        if (recs_.count(id)) redo.insert(id);
    for (const Box2& fb : changed_boxes) query_boxes(fb, kBoxSlackM, hop1);
    redo.insert(hop1.begin(), hop1.end());
    {
        std::set<EdgeId> hop2;
        for (const EdgeId& id : hop1) query_road(id, kBoxSlackM, hop2);
        for (const EdgeId& id : hop2)
            if (recs_.at(id).has_sup) redo.insert(id);
    }
    for (const auto& [id, r] : recs_)
        if (!r.prepared) redo.insert(id);   // (only ever the roads just resampled: they are in `dirty` already)
    {   // prepare, batched by the 512 m cell of the box centre
        std::map<TileKey, std::vector<EdgeId>> batches;
        for (const EdgeId& id : redo) {
            const Box2& bx = recs_.at(id).box;
            batches[{static_cast<std::int64_t>(std::floor(0.5 * (bx.x0 + bx.x1) / kBatchCellM)), static_cast<std::int64_t>(std::floor(0.5 * (bx.y0 + bx.y1) / kBatchCellM))}].push_back(id);
        }
        for (const auto& [cell, members] : batches) prepare_batch(members, stat, dirty_tiles);
    }

    // The dirty tiles a road still reaches are graded (with the roads that reach them); the others go back to the natural terrain.
    if (plan.all)
        for (auto& [k, td] : dirty_tiles) td.whole = true;   // everything is graded again from scratch
    for (const auto& [k, td] : dirty_tiles) {
        if (refs_.count(k)) {
            plan.jobs.emplace_back();
            make_job(k, plan, plan.jobs.back(), td);
        } else {
            plan.restores.push_back(k);
            tcache_.erase(k);
            tcache_use_.erase(k);
        }
    }
    stat.ms_plan = ms_since(t_all);
}

void GradedGround::execute(GradingPlan& plan) {
    if (!enabled_) return;
    plan_tiles(plan);
    std::vector<Job>& jobs = plan.jobs;
    GradedGroundUpdate& stat = plan.stat;
    const std::size_t nthreads = static_cast<std::size_t>(std::max(1, plan.threads));
    {
        const auto t0 = Clock::now();
        std::vector<std::pair<std::size_t, std::size_t>> blocks;   // (job, block)
        for (std::size_t j = 0; j < jobs.size(); ++j)
            for (std::size_t b = 0; b < jobs[j].blocks.size(); ++b) {
                blocks.emplace_back(j, b);
                (jobs[j].blocks[b].copy ? stat.blocks_copied : stat.blocks_graded) += 1;
            }
        if (ws_pool_.size() < nthreads) ws_pool_.resize(nthreads);
        std::vector<std::vector<float>> scratch(nthreads);
        run_parallel(nthreads, blocks.size(), [&](std::size_t i, std::size_t t) { grade_block(jobs[blocks[i].first], jobs[blocks[i].first].blocks[blocks[i].second], ws_pool_[t], scratch[t]); });
        stat.ms_grade += ms_since(t0);
    }
    // The grid so far is the graded ground (clean blocks copied from the tile's last result). Keep it for the tile cache, then imprint: the whole grid, or
    // with a previous result only the dirty blocks and a ring around them (the other vertices keep their previous final heights).
    {
        const auto t0 = Clock::now();
        run_parallel(nthreads, jobs.size(), [&](std::size_t i, std::size_t) {
            Job& j = jobs[i];
            j.graded = j.tile.grid;
            if (!params_.imprint) return;
            if (!j.prev) {
                imprint_road_surfaces(j.tile.grid, j.sources, params_.imprint_params);
                return;
            }
            HeightGrid& g = j.tile.grid;
            g.h = j.prev->final_.h;   // previous final heights everywhere, the graded ground inside the imprint region
            for (int b = j.rb0; b <= j.rb1; ++b)
                for (int a = j.ra0; a <= j.ra1; ++a) g.at(a, b) = j.graded.at(a, b);
            imprint_road_surfaces_region(g, j.graded, j.sources, params_.imprint_params, j.ra0, j.ra1, j.rb0, j.rb1);
        });
        stat.ms_imprint += ms_since(t0);
    }
    for (Job& j : jobs) {   // remember the tiles for the next block-wise regrade (the most recent kTileCacheMax)
        auto tc = std::make_shared<TileCache>();
        tc->graded = std::move(j.graded);
        tc->final_ = j.tile.grid;
        tcache_[j.tile.key] = std::move(tc);
        tcache_use_[j.tile.key] = ++tcache_clock_;
        j.prev.reset();
    }
    while (tcache_.size() > kTileCacheMax) {
        auto oldest = tcache_use_.begin();
        for (auto it = tcache_use_.begin(); it != tcache_use_.end(); ++it)
            if (it->second < oldest->second) oldest = it;
        tcache_.erase(oldest->first);
        tcache_use_.erase(oldest);
    }
    stat.tiles_graded = static_cast<int>(jobs.size());
}

void GradedGround::publish(const GradingPlan& plan) {
    for (const Job& j : plan.jobs) tile_seq_[j.tile.key] = plan.seq;
    for (const TileKey& k : plan.restores) tile_seq_[k] = plan.seq;
}

bool GradedGround::apply_job(GradingPlan& plan, std::size_t k, GradedGroundUpdate& out) {
    Job& job = plan.jobs.at(k);
    const TileKey key = job.tile.key;
    const auto seq = tile_seq_.find(key);
    if (seq != tile_seq_.end() && seq->second > plan.seq) return false;   // a later published plan regrades or restores this tile
    const auto old = tiles_.find(key);
    if (old != tiles_.end() && old->second.grid.h == job.tile.grid.h) return false;
    tiles_[key] = std::move(job.tile);
    out.rebuilt.push_back(key);
    return true;
}

bool GradedGround::apply_restore(GradingPlan& plan, std::size_t k, GradedGroundUpdate& out) {
    const TileKey key = plan.restores.at(k);
    const auto seq = tile_seq_.find(key);
    if (seq != tile_seq_.end() && seq->second > plan.seq) return false;
    if (tiles_.erase(key) == 0) return false;
    out.restored.push_back(key);
    return true;
}

}  // namespace cp
