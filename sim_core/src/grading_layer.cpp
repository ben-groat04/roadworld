// The "graded_ground" WorldCache layer (cp/grading_layer.h): wraps grading.h through its public functions only.
//
// Data flow per update:
//   dirty edges (+ edges at dirty nodes) -> re-sample + classify_road each (own state only)
//   -> cluster closure over the roads' dependency boxes D -> prepare_grading_roads(cluster) -> influence boxes
//   -> dirty blocks (boxes grown by the smoothing halo) -> grade_tile_smooth_into per dirty block -> tiles.
// Everything a block contains is a pure function of (all prepared roads, natural ground, block position), so the
// block results do not depend on the order they are built in or on how the world is cut into blocks.
#include "cp/grading_layer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <utility>

#include "cp/lanes.h"

namespace cp {
namespace {

double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

// ------------------------------------------------------------------ boxes

bool box_valid(const Box2& b) { return b.x0 <= b.x1 && b.y0 <= b.y1; }
constexpr Box2 kNoBox{1e18, 1e18, -1e18, -1e18};

bool overlap(const Box2& a, const Box2& b) {
    return box_valid(a) && box_valid(b) && !(b.x1 < a.x0 || b.x0 > a.x1 || b.y1 < a.y0 || b.y0 > a.y1);
}
Box2 merge(const Box2& a, const Box2& b) {
    if (!box_valid(a)) return b;
    if (!box_valid(b)) return a;
    return {std::min(a.x0, b.x0), std::min(a.y0, b.y0), std::max(a.x1, b.x1), std::max(a.y1, b.y1)};
}

// Where one road can change ground (before the smoothing halo): the coarse reach boxes grade tiles are culled with,
// plus both run-out ends (reach already includes the end run-out; end_ext the terraced one).
std::vector<Box2> influence_boxes(const GradingRoad& g) {
    std::vector<Box2> v = g.seg_boxes;
    if (g.samples.empty()) return v;
    if (v.empty()) v.push_back(g.bbox);
    const double m = g.reach + g.end_ext + 1.0;
    for (const GradingSample* s : {&g.samples.front(), &g.samples.back()}) v.push_back({s->x - m, s->y - m, s->x + m, s->y + m});
    return v;
}

// The union of the three boxes road_box() takes of a road during prepare_grading_roads (before: after the per-road
// classification; after the walls: wL = wL0; final). Two roads can only influence each other through overlapping
// boxes of the same phase, so overlapping unions are a superset of the dependency.
Box2 dependency_box(const SampledRoad& base, const SampledRoad& fin, const GradingParams& p) {
    if (fin.samples.size() < 2) return kNoBox;
    Box2 b = road_box(base, p);
    SampledRoad t = fin;
    for (RoadSample& s : t.samples) {
        s.wL = s.wL0;
        s.wR = s.wR0;
    }
    b = merge(b, road_box(t, p));
    return merge(b, road_box(fin, p));
}

// ---- equality of prepared roads (everything grade_tile reads except the neighbour list, which is compared through the boxes).
// WallPlan / TierSet are compared field by field; the size guards below fail to compile when either struct changes, so a
// new field cannot be forgotten silently (add it here, then update the number).
bool same_tier(const TierSet& a, const TierSet& b) {
    if (a.n != b.n || a.cut != b.cut || a.plat != b.plat || a.nat != b.nat) return false;
    for (int i = 0; i < kMaxWallTiers; ++i)
        if (a.a[i] != b.a[i] || a.z[i] != b.z[i]) return false;
    return true;
}
bool same_plan(const WallPlan& a, const WallPlan& b) {
    return a.present == b.present && a.sup == b.sup && a.cut == b.cut && a.full == b.full && a.wing == b.wing && a.over == b.over && a.fw == b.fw &&
           same_tier(a.t, b.t) && a.has_base == b.has_base && same_tier(a.base, b.base) && a.base_stairs == b.base_stairs && a.base_h == b.base_h &&
           a.base_mt == b.base_mt && a.base_kind == b.base_kind && a.stairs == b.stairs && a.mt == b.mt && a.kind == b.kind && a.own == b.own &&
           a.rock == b.rock && a.needs == b.needs && a.h == b.h && a.n_stairs == b.n_stairs && a.reach_e == b.reach_e && a.along_max == b.along_max &&
           a.has_alt == b.has_alt && same_tier(a.alt, b.alt) && a.sw == b.sw;
}
static_assert(sizeof(WallPlan) == 360 && sizeof(TierSet) == 80 && sizeof(GradingSample) == 800 && sizeof(PortalPlane) == 40,
              "a grading struct changed: update same_plan / same_tier / same_grading_road in grading_layer.cpp, then these sizes");
bool same_box(const Box2& a, const Box2& b) { return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1; }
bool same_grading_road(const GradingRoad& a, const GradingRoad& b) {
    if (a.half_width != b.half_width || a.reach != b.reach || !same_box(a.bbox, b.bbox) || !same_box(a.core, b.core) || a.end_ext != b.end_ext ||
        a.samples.size() != b.samples.size() || a.seg_boxes.size() != b.seg_boxes.size() || a.planes.size() != b.planes.size())
        return false;
    for (std::size_t i = 0; i < a.samples.size(); ++i) {
        const GradingSample &x = a.samples[i], &y = b.samples[i];
        if (x.x != y.x || x.y != y.y || x.z != y.z || x.wwL != y.wwL || x.wwR != y.wwR || x.wL != y.wL || x.wR != y.wR || x.br != y.br || x.tu != y.tu ||
            x.supL != y.supL || x.supR != y.supR || x.fwL != y.fwL || x.fwR != y.fwR || !same_plan(x.pL, y.pL) || !same_plan(x.pR, y.pR))
            return false;
    }
    for (std::size_t i = 0; i < a.seg_boxes.size(); ++i)
        if (!same_box(a.seg_boxes[i], b.seg_boxes[i])) return false;
    for (std::size_t i = 0; i < a.planes.size(); ++i) {
        const PortalPlane &x = a.planes[i], &y = b.planes[i];
        if (x.k0 != y.k0 || x.k1 != y.k1 || x.x != y.x || x.y != y.y || x.nx != y.nx || x.ny != y.ny) return false;
    }
    return true;
}

bool same_raw(const SampledRoad& a, const SampledRoad& b) {
    if (a.type_id != b.type_id || a.half_width != b.half_width || a.dual != b.dual || a.median_gap != b.median_gap ||
        a.samples.size() != b.samples.size())
        return false;
    for (std::size_t i = 0; i < a.samples.size(); ++i) {
        const RoadSample &x = a.samples[i], &y = b.samples[i];
        if (x.s != y.s || x.x != y.x || x.y != y.y || x.z != y.z || x.h != y.h || x.br != y.br || x.tu != y.tu) return false;
    }
    return true;
}

template <class V>
bool same_bytes(const std::vector<V>& a, const std::vector<V>& b) {
    return a.size() == b.size() && (a.empty() || std::memcmp(a.data(), b.data(), a.size() * sizeof(V)) == 0);
}

bool same_bore(const GradedBore& a, const GradedBore& b) {
    const TunnelProfile &p = a.volume.prof, &q = b.volume.prof;
    if (a.edge != b.edge || a.volume.a != b.volume.a || a.volume.b != b.volume.b || p.W != q.W || p.Hs != q.Hs || p.Hc != q.Hc ||
        p.R != q.R || p.zc != q.zc || p.rise != q.rise || a.volume.st.size() != b.volume.st.size())
        return false;
    for (std::size_t i = 0; i < a.volume.st.size(); ++i) {
        const TunnelStation &x = a.volume.st[i], &y = b.volume.st[i];
        if (x.x != y.x || x.y != y.y || x.z != y.z || x.h != y.h || x.s != y.s) return false;
    }
    return true;
}

std::int64_t floor_div(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

struct BlockId {
    std::int64_t i = 0, j = 0;
    friend constexpr auto operator<=>(const BlockId&, const BlockId&) = default;
};

// ------------------------------------------------------------------ the layer

class GradedGroundLayer final : public WorldLayer {
public:
    GradedGroundLayer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size, int n, int nb)
        : cfg_(std::move(cfg)), ts_(tile_size), N_(n), nb_(nb) {
        res_ = ts_ / N_;
        bs_ = static_cast<double>(cfg_->block_cells) * res_;
        state_.store = &store_;
        state_.tile_size = ts_;
        state_.res = res_;
    }

    std::string_view name() const override { return kLayerGradedGround; }
    const void* state() const override { return &state_; }
    std::vector<TileKey> tiles() const override {
        std::vector<TileKey> t;
        for (const auto& [k, e] : store_.entries()) t.push_back(k);
        return t;
    }
    std::shared_ptr<const void> tile_data(TileKey t) const override { return store_.get(t); }
    std::uint64_t tile_version(TileKey t) const override { return store_.version(t); }

    void rebuild_all(const LayerContext& ctx, LayerChanges& out) override {
        init_params(ctx);
        recs_.clear();
        state_.roads.clear();
        all_.clear();
        hot_.clear();
        std::set<EdgeId> changed;
        for (const auto& [id, e] : ctx.graph().edges())
            if (auto r = sample_road(ctx, e)) {
                Rec& rec = recs_[id];
                rec.raw = *r;
                rec.base = *r;
                classify_road(rec.base, state_.natural, gp_, StructureMode::Authored);
                changed.insert(id);
            }
        reset_run();
        state_.everything = true;
        const double t0 = now_ms();
        Gone gone;
        run_cluster(changed, gone);
        state_.stats.prepare_ms = now_ms() - t0;
        // Every block of every tile with a hot block is built from scratch.
        std::map<TileKey, GradedGround> next;
        std::set<BlockId> all_blocks;
        for (const auto& [b, c] : hot_) all_blocks.insert(b);
        const double t1 = now_ms();
        build_tiles(all_blocks, nullptr, false, next);
        state_.stats.tiles_ms = now_ms() - t1;
        store_.commit_all(next, ctx.world_version(), out, [](const GradedGround& a, const GradedGround& b) { return same_content(a, b); });
        for (const auto& [id, rec] : recs_) out.objects.edges.insert(id);
    }

    void update(const LayerContext& ctx, const ObjectChanges& gr, LayerChanges& out) override {
        if (gr.everything) return rebuild_all(ctx, out);
        const RoadGraph& g = ctx.graph();
        reset_run();
        const double t0 = now_ms();
        std::set<EdgeId> cand(gr.edges.begin(), gr.edges.end());
        for (NodeId n : gr.nodes)
            for (EdgeId e : g.edges_at(n)) cand.insert(e);

        std::set<EdgeId> changed, removed;
        Gone gone;
        for (EdgeId id : cand) {
            const Edge* e = g.edge(id);
            std::optional<SampledRoad> nr;
            if (e) nr = sample_road(ctx, *e);
            const auto it = recs_.find(id);
            if (!nr) {
                if (it != recs_.end()) removed.insert(id);
                continue;
            }
            if (it != recs_.end() && same_raw(it->second.raw, *nr)) continue;
            Rec& rec = it != recs_.end() ? it->second : recs_[id];
            rec.raw = *nr;
            rec.base = std::move(*nr);
            classify_road(rec.base, state_.natural, gp_, StructureMode::Authored);
            changed.insert(id);
        }
        for (EdgeId id : removed) {
            Rec& rec = recs_[id];
            gone.infl.insert(gone.infl.end(), rec.infl.begin(), rec.infl.end());
            if (box_valid(rec.bbox)) gone.foot.push_back({rec.bbox, rec.core});
            if (box_valid(rec.dep)) gone.dep.push_back(rec.dep);
            unhot(rec);
            recs_.erase(id);
            state_.roads.erase(id);
        }
        state_.removed = removed;
        if (changed.empty() && removed.empty()) return;

        run_cluster(changed, gone);
        state_.stats.prepare_ms = now_ms() - t0;
        const double t1 = now_ms();

        std::set<BlockId> dirty;
        for (const Box2& b : state_.influence_dirty) blocks_of(b, dirty);
        std::map<TileKey, GradedGround> next;
        std::set<TileKey> cand_tiles;
        for (const BlockId& b : dirty) cand_tiles.insert(tile_of_block(b));
        build_tiles(dirty, &cand_tiles, true, next);
        store_.commit(cand_tiles, next, ctx.world_version(), out, [](const GradedGround& a, const GradedGround& b) { return same_content(a, b); });
        state_.stats.tiles_ms = now_ms() - t1;
        out.objects.edges = state_.cluster;
        out.objects.edges.insert(removed.begin(), removed.end());
    }

private:
    struct Rec {
        SampledRoad raw, base;
        Box2 dep = kNoBox;
        Box2 bbox = kNoBox;  // GradingRoad::bbox of the prepared road
        Box2 core = kNoBox;  // GradingRoad::core
        bool has_prep = false;
        std::vector<Box2> infl;
        std::vector<GradedBore> bores;
        std::size_t pos = 0;  // index into all_ (valid when has_prep)
    };

    void init_params(const LayerContext& ctx) {
        gp_ = cfg_->grading ? *cfg_->grading : GradingParams::from_rules(ctx.region().grading);
        state_.params = &gp_;
        state_.natural = ground_fn(*cfg_->natural);
        state_.halo_m = grading_halo_m(gp_, res_);
    }

    void reset_run() {
        state_.everything = false;
        state_.cluster.clear();
        state_.removed.clear();
        state_.influence_dirty.clear();
        state_.changed_rects.clear();
        state_.stats = {};
    }

    std::optional<SampledRoad> sample_road(const LayerContext& ctx, const Edge& e) const {
        const RoadType* rt = ctx.region().road_type(e.road_type);
        if (!rt) return std::nullopt;
        const double hw = cross_section_width(instantiate_lanes(e, *rt, ctx.region().driving_side)) / 2;
        return sample_edge_for_grading(e, rt->id, hw, rt->dual, rt->median_gap, gp_);
    }

    // ---- hot blocks: blocks (global grid) whose halo-grown rectangle overlaps an influence box of some road
    void blocks_of(const Box2& b, std::set<BlockId>& out) const {
        if (!box_valid(b)) return;
        const double g = state_.halo_m + res_;
        const auto lo = [&](double v) { return static_cast<std::int64_t>(std::ceil((v - g) / bs_)) - 1; };
        const auto hi = [&](double v) { return static_cast<std::int64_t>(std::floor((v + g) / bs_)); };
        for (std::int64_t i = lo(b.x0); i <= hi(b.x1); ++i)
            for (std::int64_t j = lo(b.y0); j <= hi(b.y1); ++j) out.insert({i, j});
    }
    void hot_add(const Rec& rec, int sign) {
        std::set<BlockId> bl;
        for (const Box2& b : rec.infl) blocks_of(b, bl);
        for (const BlockId& b : bl) {
            int& c = hot_[b];
            c += sign;
            if (c <= 0) hot_.erase(b);
        }
    }
    void unhot(const Rec& rec) { hot_add(rec, -1); }

    TileKey tile_of_block(const BlockId& b) const { return {floor_div(b.i, nb_), floor_div(b.j, nb_)}; }

    // What removed roads covered (their dependency box, influence boxes and box), for the dirty region and the closure.
    struct Foot {
        Box2 bbox, core;
    };
    struct Gone {
        std::vector<Box2> infl, dep;
        std::vector<Foot> foot;
    };
    // Snapshot of a cluster road before this update touched it.
    struct Before {
        bool had = false;
        std::size_t pos = 0;
        Box2 bbox = kNoBox, core = kNoBox;
        std::vector<Box2> infl;
    };

    // ---- the cluster: re-prepares the edited roads and everything they can influence or be influenced by, then works
    // out which of those roads really changed (their influence boxes, old and new, are the dirty region).
    void run_cluster(const std::set<EdgeId>& edited, const Gone& gone) {
        std::set<EdgeId> S = edited;
        std::vector<Box2> hot_dep = gone.dep;
        std::map<EdgeId, Before> before;
        const auto join = [&](EdgeId id) {  // a road enters the cluster: remember and release what it covered
            Rec& r = recs_[id];
            Before b;
            b.had = r.has_prep;
            b.pos = r.pos;
            b.bbox = r.bbox;
            b.core = r.core;
            b.infl = r.infl;
            before[id] = std::move(b);
            if (box_valid(r.dep)) hot_dep.push_back(r.dep);
            unhot(r);
            r.infl.clear();
        };
        for (EdgeId id : S) join(id);
        bool prepared = false;
        std::map<EdgeId, GradingRoad> fresh;
        for (;;) {
            bool grew = false;
            for (auto& [id, r] : recs_) {
                if (S.count(id) || !r.has_prep) continue;
                for (const Box2& h : hot_dep)
                    if (overlap(r.dep, h)) {
                        S.insert(id);
                        join(id);
                        grew = true;
                        break;
                    }
                if (grew) break;
            }
            if (grew) {
                prepared = false;
                continue;
            }
            if (prepared) break;
            fresh = prepare(S);
            prepared = true;
            for (EdgeId id : S)
                if (recs_[id].has_prep) hot_dep.push_back(recs_[id].dep);
        }
        state_.cluster = S;
        state_.stats.cluster_roads = S.size();

        // Which cluster roads changed: edited ones, and those whose prepared data differs from before.
        std::set<EdgeId> chg;
        std::vector<Foot> chg_foot = gone.foot;
        for (EdgeId id : S) {
            const Rec& r = recs_[id];
            const Before& b = before[id];
            bool diff = edited.count(id) != 0 || b.had != r.has_prep;
            if (!diff && r.has_prep) diff = !same_grading_road(all_[b.pos], fresh[id]);
            if (!diff) continue;
            chg.insert(id);
            if (b.had) chg_foot.push_back({b.bbox, b.core});
            if (r.has_prep) chg_foot.push_back({fresh[id].bbox, fresh[id].core});
        }

        // Assemble all_ in edge-id order; fresh roads replace the old ones.
        std::vector<GradingRoad> next_all;
        next_all.reserve(recs_.size());
        for (auto& [id, r] : recs_) {
            if (!r.has_prep) continue;
            const auto f = fresh.find(id);
            if (f != fresh.end()) next_all.push_back(std::move(f->second));
            else next_all.push_back(std::move(all_[r.pos]));
            r.pos = next_all.size() - 1;
        }
        all_ = std::move(next_all);
        for (GradingRoad& a : all_) a.nbr.clear();
        for (std::size_t a = 0; a < all_.size(); ++a)
            for (std::size_t b = 0; b < all_.size(); ++b) {
                if (a == b) continue;
                const Box2 &x = all_[a].bbox, &y = all_[b].bbox;
                if (!(y.x1 < x.x0 || y.x0 > x.x1 || y.y1 < x.y0 || y.y0 > x.y1)) all_[a].nbr.push_back(static_cast<int>(b));
            }

        // New coverage. The dirty region is the old and new influence of every road that changed or touches a changed
        // one (a neighbour footprint blocks slopes, and its list of neighbours changes with the changed road box).
        for (EdgeId id : S) {
            Rec& r = recs_[id];
            r.infl.clear();
            r.bbox = r.core = kNoBox;
            if (r.has_prep) {
                r.infl = influence_boxes(all_[r.pos]);
                r.bbox = all_[r.pos].bbox;
                r.core = all_[r.pos].core;
            }
            hot_add(r, +1);
            const Before& b = before[id];
            if (chg.count(id)) {
                state_.influence_dirty.insert(state_.influence_dirty.end(), r.infl.begin(), r.infl.end());
                state_.influence_dirty.insert(state_.influence_dirty.end(), b.infl.begin(), b.infl.end());
            } else if (r.has_prep) {
                // Unchanged road: its slopes stop at a neighbour footprint (the core of a road whose box overlaps its own), so
                // only ground within its reach of a changed neighbour core can differ.
                const double m = all_[r.pos].reach + 2.0;
                for (const Foot& c : chg_foot)
                    if (overlap(r.bbox, c.bbox)) state_.influence_dirty.push_back({c.core.x0 - m, c.core.y0 - m, c.core.x1 + m, c.core.y1 + m});
            }
        }
        state_.influence_dirty.insert(state_.influence_dirty.end(), gone.infl.begin(), gone.infl.end());
    }

    // prepare_grading_roads on the cluster; fills each member's final sampled road, dependency box and bores.
    std::map<EdgeId, GradingRoad> prepare(const std::set<EdgeId>& S) {
        std::vector<EdgeId> ids(S.begin(), S.end());
        std::vector<SampledRoad> v;
        v.reserve(ids.size());
        for (EdgeId id : ids) v.push_back(recs_[id].base);
        std::vector<GradingRoad> prep = prepare_grading_roads(v, state_.natural, gp_);
        std::map<EdgeId, GradingRoad> out;
        std::size_t k = 0;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            Rec& r = recs_[ids[i]];
            r.has_prep = v[i].samples.size() >= 2;
            r.dep = dependency_box(r.base, v[i], gp_);
            r.bores.clear();
            if (r.has_prep) {
                std::vector<SampledRoad> one{v[i]};
                for (TunnelVolume& tv : tunnel_volumes(one, gp_)) r.bores.push_back({ids[i], std::move(tv)});
                out[ids[i]] = std::move(prep[k++]);
            }
            state_.roads[ids[i]] = std::move(v[i]);
        }
        return out;
    }

    // ---- tiles
    // Builds the tiles that contain any block of `blocks` (restricted to `only` when given). A tile with an old snapshot
    // keeps its other blocks; a tile without one is built whole.
    void build_tiles(const std::set<BlockId>& blocks, const std::set<TileKey>* only, bool use_old, std::map<TileKey, GradedGround>& next) {
        std::map<TileKey, std::vector<BlockId>> by_tile;
        for (const BlockId& b : blocks) {
            const TileKey t = tile_of_block(b);
            if (only && !only->count(t)) continue;
            by_tile[t].push_back(b);
        }
        std::set<TileKey> tiles;
        for (const auto& [t, v] : by_tile) tiles.insert(t);
        GradeWorkspace ws;
        for (const TileKey& t : tiles) {
            bool exists = false;
            for (std::int64_t bj = 0; bj < nb_ && !exists; ++bj)
                for (std::int64_t bi = 0; bi < nb_ && !exists; ++bi) exists = hot_.count({t.i * nb_ + bi, t.j * nb_ + bj}) != 0;
            if (!exists) {  // absent from `next` = removed; its ground goes back to natural
                if (store_.get(t))
                    for (const BlockId& b : by_tile[t])
                        state_.changed_rects.push_back({static_cast<double>(b.i) * bs_, static_cast<double>(b.j) * bs_,
                                                        static_cast<double>(b.i) * bs_ + bs_, static_cast<double>(b.j) * bs_ + bs_});
                continue;
            }
            const std::shared_ptr<const GradedGround> old = use_old ? store_.get(t) : nullptr;
            GradedGround g;
            std::vector<BlockId> todo;
            if (old) {
                g = *old;
                todo = by_tile[t];
            } else {
                init_tile(g, t);
                for (std::int64_t bj = 0; bj < nb_; ++bj)
                    for (std::int64_t bi = 0; bi < nb_; ++bi) todo.push_back({t.i * nb_ + bi, t.j * nb_ + bj});
            }
            for (const BlockId& b : todo) compute_block(b, g, old.get(), ws);
            g.bores = bores_of(t);
            next[t] = std::move(g);
        }
    }

    void init_tile(GradedGround& g, TileKey t) const {
        g.tile = t;
        g.origin = tile_origin(t, ts_);
        g.nx = g.ny = N_ + 1;
        g.res = res_;
        g.height.assign(static_cast<std::size_t>(g.nx) * static_cast<std::size_t>(g.ny), 0.0f);
        g.footprint.assign(g.height.size(), 0);
    }

    void compute_block(const BlockId& b, GradedGround& g, const GradedGround* old, GradeWorkspace& ws) {
        const int B = cfg_->block_cells, W = B + 1;
        const std::int64_t lbi = b.i - g.tile.i * nb_, lbj = b.j - g.tile.j * nb_;
        TileSpec spec;
        spec.x0 = static_cast<double>(b.i) * bs_;
        spec.y0 = static_cast<double>(b.j) * bs_;
        spec.nx = spec.ny = W;
        spec.res = res_;
        std::vector<float> h(static_cast<std::size_t>(W) * static_cast<std::size_t>(W));
        std::vector<std::uint8_t> fp(h.size(), 0);
        if (hot_.count(b)) {
            ++state_.stats.blocks_graded;
            grade_tile_smooth_into(all_, gp_, spec, state_.natural, h.data(), fp.data(), ws);
        } else {  // no road within the halo: the ground is natural (exactly what the smoothing returns there)
            ++state_.stats.blocks_natural;
            h = sample_natural_tile(state_.natural, spec);
        }
        bool differs = !old;
        for (int j = 0; j < W; ++j) {
            const std::size_t dst = static_cast<std::size_t>(lbj * B + j) * static_cast<std::size_t>(g.nx) + static_cast<std::size_t>(lbi * B);
            const std::size_t src = static_cast<std::size_t>(j) * static_cast<std::size_t>(W);
            if (!differs && (std::memcmp(&g.height[dst], &h[src], sizeof(float) * static_cast<std::size_t>(W)) != 0 ||
                             std::memcmp(&g.footprint[dst], &fp[src], static_cast<std::size_t>(W)) != 0))
                differs = true;
            std::memcpy(&g.height[dst], &h[src], sizeof(float) * static_cast<std::size_t>(W));
            std::memcpy(&g.footprint[dst], &fp[src], static_cast<std::size_t>(W));
        }
        if (differs) state_.changed_rects.push_back({spec.x0, spec.y0, spec.x0 + B * res_, spec.y0 + B * res_});
    }

    std::vector<GradedBore> bores_of(TileKey t) const {
        std::vector<GradedBore> out;
        const double x0 = static_cast<double>(t.i) * ts_, y0 = static_cast<double>(t.j) * ts_;
        for (const auto& [id, r] : recs_)
            for (const GradedBore& b : r.bores) {
                Box2 bb = kNoBox;
                for (const TunnelStation& s : b.volume.st) bb = merge(bb, {s.x, s.y, s.x, s.y});
                const double m = b.volume.prof.W + 10.0;
                if (box_valid(bb) && !(bb.x1 + m < x0 || bb.x0 - m > x0 + ts_ || bb.y1 + m < y0 || bb.y0 - m > y0 + ts_)) out.push_back(b);
            }
        return out;
    }

    std::shared_ptr<const GroundLayerConfig> cfg_;
    double ts_, res_ = 0.5, bs_ = 64;
    int N_, nb_;
    GradingParams gp_;
    GradingState state_;
    TileStore<GradedGround> store_;
    std::map<EdgeId, Rec> recs_;
    std::vector<GradingRoad> all_;
    std::map<BlockId, int> hot_;
};

}  // namespace

// ------------------------------------------------------------------ public helpers

double grading_halo_m(const GradingParams& p, double res) {
    if (p.relax_iters <= 0) return 0.0;
    const int m_tex = static_cast<int>(std::ceil(p.relax_margin / res));
    return static_cast<double>(p.relax_iters + m_tex + 2) * res;
}

double GradedGround::sample(double x, double y) const {
    if (nx < 2 || ny < 2) return 0;
    const double fx = std::clamp((x - origin.x) / res, 0.0, nx - 1.0), fy = std::clamp((y - origin.y) / res, 0.0, ny - 1.0);
    const int i = std::min(static_cast<int>(fx), nx - 2), j = std::min(static_cast<int>(fy), ny - 2);
    const double u = fx - i, v = fy - j;
    const auto at = [&](int a, int b) { return static_cast<double>(height[static_cast<std::size_t>(b) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(a)]); };
    return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v;
}

bool same_content(const GradedGround& a, const GradedGround& b) {
    if (a.tile != b.tile || a.origin.x != b.origin.x || a.origin.y != b.origin.y || a.nx != b.nx || a.ny != b.ny || a.res != b.res ||
        !same_bytes(a.height, b.height) || !same_bytes(a.footprint, b.footprint) || a.bores.size() != b.bores.size())
        return false;
    for (std::size_t i = 0; i < a.bores.size(); ++i)
        if (!same_bore(a.bores[i], b.bores[i])) return false;
    return true;
}

std::shared_ptr<const GradedGround> GradingState::tile(TileKey t) const { return store ? store->get(t) : nullptr; }

const SampledRoad* GradingState::sampled(EdgeId e) const {
    const auto it = roads.find(e);
    return it == roads.end() ? nullptr : &it->second;
}

double LayerGround::height(double x, double y) const {
    const TileKey t = tile_of({x, y}, st_->tile_size);
    if (t != last_) {
        last_ = t;
        last_tile_ = st_->tile(t);
    }
    return last_tile_ ? last_tile_->sample(x, y) : hf_->height(x, y);
}

std::unique_ptr<WorldLayer> make_graded_ground_layer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size, std::string* error) {
    const auto fail = [&](const char* m) -> std::unique_ptr<WorldLayer> {
        if (error) *error = m;
        return nullptr;
    };
    if (!cfg || !cfg->natural || cfg->natural->empty()) return fail("ground layer: natural heightfield missing");
    if (!(cfg->res > 0) || !(tile_size > 0)) return fail("ground layer: res and tile_size must be positive");
    const double nf = tile_size / cfg->res;
    const int n = static_cast<int>(std::lround(nf));
    if (n < 2 || std::abs(nf - n) > 1e-9) return fail("ground layer: tile_size must be a whole number of texels");
    if (cfg->block_cells < 2 || n % cfg->block_cells != 0) return fail("ground layer: block_cells must divide tile_size / res");
    return std::make_unique<GradedGroundLayer>(std::move(cfg), tile_size, n, n / cfg->block_cells);
}

}  // namespace cp
