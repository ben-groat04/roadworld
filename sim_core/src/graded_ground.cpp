#include "cp/graded_ground.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

#include "cp/lanes.h"

namespace cp {

namespace {

// How far beyond a road's grading box a tile still counts as touched: the smoothing pass reaches this far.
constexpr double kReachMarginM = 16.0;
// A changed junction node dirties the tiles within this distance (junction trims and the blend around them stay inside it).
constexpr double kNodeRadiusM = 80.0;
// How far along a neighbouring road a change reaches (wall runs, ramps, padding and shared-structure weights are local: tens of metres).
constexpr double kInteractM = 100.0;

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
        gp_ = GradingParams::from_rules(graph_.region()->grading);
        gp_.formation_drop = params_.imprint_params.formation_drop;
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
    out.stamp = ++stamp_;
    footprint_of(out, out.footprint);
    return true;
}

void GradedGround::footprint_of(const Rec& r, std::vector<TileKey>& out) const {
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

void GradedGround::build_clusters() {
    // Roads whose grading boxes overlap interact (walls, medians, shared structures): one cluster per transitive overlap.
    cluster_of_.clear();
    clusters_.clear();
    std::vector<EdgeId> ids;
    std::vector<const Rec*> rs;
    for (const auto& [id, r] : recs_) {
        ids.push_back(id);
        rs.push_back(&r);
    }
    std::vector<int> parent(ids.size());
    for (std::size_t i = 0; i < parent.size(); ++i) parent[i] = static_cast<int>(i);
    auto find = [&](int a) {
        while (parent[static_cast<std::size_t>(a)] != a) {
            parent[static_cast<std::size_t>(a)] = parent[static_cast<std::size_t>(parent[static_cast<std::size_t>(a)])];
            a = parent[static_cast<std::size_t>(a)];
        }
        return a;
    };
    for (std::size_t a = 0; a < ids.size(); ++a)
        for (std::size_t b = a + 1; b < ids.size(); ++b)
            if (boxes_overlap(rs[a]->box, rs[b]->box)) parent[static_cast<std::size_t>(find(static_cast<int>(a)))] = find(static_cast<int>(b));
    std::map<int, int> root_to_cluster;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const int root = find(static_cast<int>(i));
        auto it = root_to_cluster.find(root);
        if (it == root_to_cluster.end()) {
            it = root_to_cluster.emplace(root, static_cast<int>(clusters_.size())).first;
            clusters_.emplace_back();
        }
        clusters_[static_cast<std::size_t>(it->second)].push_back(ids[i]);
        cluster_of_[ids[i]] = it->second;
    }
}

const GradedGround::Prepared& GradedGround::prepared_cluster(const std::vector<EdgeId>& members, GradedGroundUpdate& stat) {
    ClusterKey key;
    for (const EdgeId& id : members) key.emplace_back(id.value, recs_.at(id).stamp);
    auto it = prep_.find(key);
    if (it == prep_.end()) {
        const auto t0 = Clock::now();
        Prepared p;
        for (const EdgeId& id : members) p.roads.push_back(recs_.at(id).road);
        p.graded = prepare_grading_roads(p.roads, natural_, gp_);
        it = prep_.emplace(std::move(key), std::move(p)).first;
        stat.ms_prepare += ms_since(t0);
    }
    it->second.last_used = update_no_;
    return it->second;
}

void GradedGround::make_job(const TileKey& key, GradedGroundUpdate& stat, Job& job) {
    double x0 = 0, y0 = 0;
    int nx = 0, ny = 0;
    tile_extent(static_cast<int>(key.i), static_cast<int>(key.j), x0, y0, nx, ny);
    const double res = params_.mesh_res;
    // The roads that can reach the tile: every cluster with a road whose box overlaps it, concatenated (nbr indices shifted).
    std::set<int> cl;
    for (const auto& [id, r] : recs_)
        if (overlaps(r.box, x0 - 1, y0 - 1, x0 + nx * res + 1, y0 + ny * res + 1, kReachMarginM)) cl.insert(cluster_of_.at(id));
    for (const int c : cl) {
        const Prepared& p = prepared_cluster(clusters_[static_cast<std::size_t>(c)], stat);
        const int base = static_cast<int>(job.roads.size());
        for (const GradingRoad& g : p.graded) {
            job.roads.push_back(g);
            for (int& n : job.roads.back().nbr) n += base;
        }
    }
    job.tile.key = key;
    job.tile.x0 = x0;
    job.tile.y0 = y0;
    job.tile.nx = nx;
    job.tile.ny = ny;
    job.tile.grid = HeightGrid(x0 - res, y0 - res, res, nx + 3, ny + 3, 0.0f);
    const int V = nx + 3, W = ny + 3;
    const int bv = std::max(8, params_.block_verts);
    for (int b0 = 0; b0 < W; b0 += bv)
        for (int a0 = 0; a0 < V; a0 += bv) job.blocks.push_back({a0, std::min(a0 + bv - 1, V - 1), b0, std::min(b0 + bv - 1, W - 1)});
}

void GradedGround::grade_block(Job& job, const Block& blk, GradeWorkspace& ws, std::vector<float>& scratch) const {
    HeightGrid& grid = job.tile.grid;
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

void GradedGround::run_parallel(std::size_t n, const std::function<void(std::size_t, std::size_t)>& fn) const {
    if (n == 0) return;
    const std::size_t threads = std::min(thread_count(), n);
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
    GradedGroundUpdate stat;
    if (!enabled_) return stat;
    const auto t_all = Clock::now();
    ++update_no_;
    std::set<EdgeId> dirty;
    std::set<NodeId> dnodes;
    bool all = !initialised_;
    for (const LayerChanges& l : changes.layers) {
        if (l.objects.everything) all = true;
        dirty.insert(l.objects.edges.begin(), l.objects.edges.end());
        dnodes.insert(l.objects.nodes.begin(), l.objects.nodes.end());
    }
    if (all) {
        for (const auto& [id, e] : graph_.edges()) dirty.insert(id);
        for (const auto& [id, r] : recs_) dirty.insert(id);
        for (const auto& [id, n] : graph_.nodes()) dnodes.insert(id);
        for (const auto& [id, p] : node_pos_) dnodes.insert(id);
    }
    initialised_ = true;

    std::set<TileKey> dirty_tiles;
    std::vector<Box2> changed_boxes;
    const auto t_sample = Clock::now();
    for (const EdgeId& id : dirty) {
        const auto old = recs_.find(id);
        if (old != recs_.end()) {
            for (const TileKey& k : old->second.footprint) {
                dirty_tiles.insert(k);
                if (--refs_[k] <= 0) refs_.erase(k);
            }
            changed_boxes.push_back(old->second.box);
            recs_.erase(old);
        }
        if (const Edge* e = graph_.edge(id)) {
            Rec r;
            if (resample(*e, r)) {
                ++stat.roads_resampled;
                for (const TileKey& k : r.footprint) {
                    dirty_tiles.insert(k);
                    ++refs_[k];
                }
                changed_boxes.push_back(r.box);
                recs_[id] = std::move(r);
            }
        }
    }
    stat.ms_sample = ms_since(t_sample);
    for (const NodeId& id : dnodes) {
        Vec2 pos;
        bool have = false;
        if (const Node* n = graph_.node(id)) {
            pos = {n->pos.x, n->pos.y};
            node_pos_[id] = pos;
            have = true;
        } else {
            const auto it = node_pos_.find(id);
            if (it != node_pos_.end()) {
                pos = it->second;
                node_pos_.erase(it);
                have = true;
            }
        }
        if (!have) continue;
        const double tm = params_.tile_cells * hf_.cell();
        const int i0 = static_cast<int>(std::floor((pos.x - kNodeRadiusM - hf_.origin().x) / tm)), i1 = static_cast<int>(std::floor((pos.x + kNodeRadiusM - hf_.origin().x) / tm));
        const int j0 = static_cast<int>(std::floor((pos.y - kNodeRadiusM - hf_.origin().y) / tm)), j1 = static_cast<int>(std::floor((pos.y + kNodeRadiusM - hf_.origin().y) / tm));
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                double x0, y0;
                int nx, ny;
                if (tile_extent(i, j, x0, y0, nx, ny)) dirty_tiles.insert({i, j});
            }
    }
    // Roads whose grading boxes overlap a changed road interact with it (walls, medians, shared structures). Their ground changes only
    // near the change: the tiles of their footprint within kInteractM of the changed box are regraded, not their whole footprint.
    for (const Box2& fb : changed_boxes) {
        for (const auto& [id, r] : recs_) {
            if (!boxes_overlap(r.box, fb)) continue;
            for (const TileKey& k : r.footprint) {
                double x0, y0;
                int nx, ny;
                if (tile_extent(static_cast<int>(k.i), static_cast<int>(k.j), x0, y0, nx, ny) && overlaps(fb, x0, y0, x0 + nx * params_.mesh_res, y0 + ny * params_.mesh_res, kInteractM))
                    dirty_tiles.insert(k);
            }
        }
    }

    // Phase 1 (serial): which dirty tiles to grade, with their roads. Phase 2 (parallel): grade every block of every tile. Phase 3
    // (parallel): imprint the road surfaces. Phase 4 (serial): keep what changed.
    std::vector<Job> jobs;
    {
        bool clusters_built = false;
        for (const TileKey& k : dirty_tiles) {
            if (refs_.count(k)) {
                if (!clusters_built) {
                    build_clusters();
                    clusters_built = true;
                }
                jobs.emplace_back();
                make_job(k, stat, jobs.back());
            } else if (tiles_.erase(k)) {
                stat.restored.push_back(k);
            }
        }
    }
    {
        const auto t0 = Clock::now();
        std::vector<std::pair<std::size_t, std::size_t>> blocks;   // (job, block)
        for (std::size_t j = 0; j < jobs.size(); ++j)
            for (std::size_t b = 0; b < jobs[j].blocks.size(); ++b) blocks.emplace_back(j, b);
        const std::size_t nthreads = thread_count();
        if (ws_pool_.size() < nthreads) ws_pool_.resize(nthreads);
        std::vector<std::vector<float>> scratch(nthreads);
        run_parallel(blocks.size(), [&](std::size_t i, std::size_t t) { grade_block(jobs[blocks[i].first], jobs[blocks[i].first].blocks[blocks[i].second], ws_pool_[t], scratch[t]); });
        stat.ms_grade += ms_since(t0);
    }
    if (params_.imprint) {
        const auto t0 = Clock::now();
        run_parallel(jobs.size(), [&](std::size_t i, std::size_t) { imprint_road_surfaces(jobs[i].tile.grid, cache, params_.imprint_params); });
        stat.ms_imprint += ms_since(t0);
    }
    for (Job& job : jobs) {
        ++stat.tiles_graded;
        const TileKey key = job.tile.key;
        const auto old = tiles_.find(key);
        if (old == tiles_.end() || old->second.grid.h != job.tile.grid.h) {
            tiles_[key] = std::move(job.tile);
            stat.rebuilt.push_back(key);
        }
    }
    if (prep_.size() > 48) {
        for (auto it = prep_.begin(); it != prep_.end();) it = it->second.last_used < update_no_ ? prep_.erase(it) : std::next(it);
    }
    stat.ms_total = ms_since(t_all);
    return stat;
}

}  // namespace cp
