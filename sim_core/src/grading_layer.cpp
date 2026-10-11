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
#include <cmath>
#include <cstring>
#include <utility>

#include "cp/lanes.h"

namespace cp {
namespace {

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
        std::vector<Box2> old_infl;
        run_cluster(changed, old_infl, std::vector<Box2>{});
        // Every block of every tile with a hot block is built from scratch.
        std::map<TileKey, GradedGround> next;
        std::set<BlockId> all_blocks;
        for (const auto& [b, c] : hot_) all_blocks.insert(b);
        build_tiles(all_blocks, nullptr, false, next);
        store_.commit_all(next, ctx.world_version(), out, [](const GradedGround& a, const GradedGround& b) { return same_content(a, b); });
        for (const auto& [id, rec] : recs_) out.objects.edges.insert(id);
    }

    void update(const LayerContext& ctx, const ObjectChanges& gr, LayerChanges& out) override {
        if (gr.everything) return rebuild_all(ctx, out);
        const RoadGraph& g = ctx.graph();
        reset_run();
        std::set<EdgeId> cand(gr.edges.begin(), gr.edges.end());
        for (NodeId n : gr.nodes)
            for (EdgeId e : g.edges_at(n)) cand.insert(e);

        std::set<EdgeId> changed, removed;
        std::vector<Box2> old_infl, hot_dep;  // old influence boxes / old dependency boxes of roads that change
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
            if (it != recs_.end()) take_old(rec, old_infl, hot_dep);
            rec.raw = *nr;
            rec.base = std::move(*nr);
            classify_road(rec.base, state_.natural, gp_, StructureMode::Authored);
            changed.insert(id);
        }
        for (EdgeId id : removed) {
            take_old(recs_[id], old_infl, hot_dep);
            unhot(recs_[id]);
            recs_.erase(id);
            state_.roads.erase(id);
        }
        state_.removed = removed;
        if (changed.empty() && removed.empty()) return;

        std::set<BlockId> dirty;
        for (const Box2& b : old_infl) blocks_of(b, dirty);
        run_cluster(changed, old_infl, hot_dep, &dirty);

        std::map<TileKey, GradedGround> next;
        std::set<TileKey> cand_tiles;
        for (const BlockId& b : dirty) cand_tiles.insert(tile_of_block(b));
        build_tiles(dirty, &cand_tiles, true, next);
        store_.commit(cand_tiles, next, ctx.world_version(), out, [](const GradedGround& a, const GradedGround& b) { return same_content(a, b); });
        out.objects.edges = state_.cluster;
        out.objects.edges.insert(removed.begin(), removed.end());
    }

private:
    struct Rec {
        SampledRoad raw, base;
        Box2 dep = kNoBox;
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
    }

    std::optional<SampledRoad> sample_road(const LayerContext& ctx, const Edge& e) const {
        const RoadType* rt = ctx.region().road_type(e.road_type);
        if (!rt) return std::nullopt;
        const double hw = cross_section_width(instantiate_lanes(e, *rt, ctx.region().driving_side)) / 2;
        return sample_edge_for_grading(e, rt->id, hw, rt->dual, rt->median_gap, gp_);
    }

    // Remembers what a road used to cover before it is replaced.
    void take_old(const Rec& rec, std::vector<Box2>& old_infl, std::vector<Box2>& hot_dep) const {
        old_infl.insert(old_infl.end(), rec.infl.begin(), rec.infl.end());
        if (box_valid(rec.dep)) hot_dep.push_back(rec.dep);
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

    // ---- the cluster: prepare + bookkeeping. `dirty` (optional) collects the blocks of old and new influence boxes.
    void run_cluster(const std::set<EdgeId>& changed, std::vector<Box2>& old_infl, std::vector<Box2> hot_dep, std::set<BlockId>* dirty = nullptr) {
        std::set<EdgeId> S = changed;
        // Release the coverage of every road that is about to be replaced (updated again with the new boxes).
        for (EdgeId id : S) {
            Rec& r = recs_[id];
            if (!r.infl.empty()) {
                unhot(r);
                r.infl.clear();
            }
        }
        bool prepared = false;
        std::map<EdgeId, GradingRoad> fresh;
        for (;;) {
            bool grew = false;
            for (auto& [id, r] : recs_) {
                if (S.count(id) || !r.has_prep) continue;
                for (const Box2& h : hot_dep)
                    if (overlap(r.dep, h)) {
                        S.insert(id);
                        old_infl.insert(old_infl.end(), r.infl.begin(), r.infl.end());
                        if (dirty)
                            for (const Box2& b : r.infl) blocks_of(b, *dirty);
                        hot_dep.push_back(r.dep);
                        unhot(r);
                        r.infl.clear();
                        grew = true;
                        break;
                    }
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
        // Assemble all_ in edge-id order; fresh roads replace the old ones.
        std::vector<GradingRoad> next_all;
        std::map<EdgeId, std::size_t> pos;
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
        // New coverage of the cluster.
        for (EdgeId id : S) {
            Rec& r = recs_[id];
            r.infl.clear();
            if (r.has_prep) r.infl = influence_boxes(all_[r.pos]);
            hot_add(r, +1);
            state_.influence_dirty.insert(state_.influence_dirty.end(), r.infl.begin(), r.infl.end());
            if (dirty)
                for (const Box2& b : r.infl) blocks_of(b, *dirty);
        }
        state_.influence_dirty.insert(state_.influence_dirty.end(), old_infl.begin(), old_infl.end());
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
            grade_tile_smooth_into(all_, gp_, spec, state_.natural, h.data(), fp.data(), ws);
        } else {  // no road within the halo: the ground is natural (exactly what the smoothing returns there)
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
