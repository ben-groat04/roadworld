// The "structures" WorldCache layer (cp/structure_layer.h). Public functions of structure_mesh.h / grading.h only.
#include "cp/structure_layer.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "cp/edge_sampling.h"

namespace cp {
namespace {

bool box_valid(const Box2& b) { return b.x0 <= b.x1 && b.y0 <= b.y1; }
bool overlap(const Box2& a, const Box2& b) {
    return box_valid(a) && box_valid(b) && !(b.x1 < a.x0 || b.x0 > a.x1 || b.y1 < a.y0 || b.y0 > a.y1);
}
Box2 grown(Box2 b, double m) { return {b.x0 - m, b.y0 - m, b.x1 + m, b.y1 + m}; }
constexpr Box2 kNoBox{1e18, 1e18, -1e18, -1e18};

Box2 centreline_box(const Edge& e) {
    Box2 b = kNoBox;
    for (const EdgeSample& s : sample_centreline(e, SamplingParams{0.5, 0.3, 50.0})) {
        b.x0 = std::min(b.x0, s.pos.x);
        b.y0 = std::min(b.y0, s.pos.y);
        b.x1 = std::max(b.x1, s.pos.x);
        b.y1 = std::max(b.y1, s.pos.y);
    }
    return b;
}

struct Owner {
    int kind = 0;  // 0 retaining walls of a road, 1 bridges and tunnels of an edge (walls first, as build_structures does)
    std::uint64_t id = 0;
    friend auto operator<=>(const Owner&, const Owner&) = default;
};

struct Piece {
    StructureMeshes mesh;
    Box2 foot = kNoBox;
    std::set<TileKey> tiles;
};

class StructuresLayer final : public WorldLayer {
public:
    StructuresLayer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size) : cfg_(std::move(cfg)), ts_(tile_size) {}

    std::string_view name() const override { return kLayerStructures; }
    std::vector<std::string> reads() const override { return {std::string(kLayerGradedGround)}; }
    std::vector<TileKey> tiles() const override {
        std::vector<TileKey> t;
        for (const auto& [k, e] : store_.entries()) t.push_back(k);
        return t;
    }
    std::shared_ptr<const void> tile_data(TileKey t) const override { return store_.get(t); }
    std::uint64_t tile_version(TileKey t) const override { return store_.version(t); }

    void rebuild_all(const LayerContext& ctx, LayerChanges& out) override {
        const GradingState& gs = *ctx.state<GradingState>(kLayerGradedGround);
        sp_ = cfg_->structure ? *cfg_->structure : structure_params_for(ctx.region());
        pieces_.clear();
        tile_owners_.clear();
        edge_box_.clear();
        const RoadGraph& g = ctx.graph();
        for (const auto& [id, e] : g.edges()) edge_box_[id] = centreline_box(e);
        const WallContext wc = wall_context_for_graph(g, ctx.region(), sp_);
        const LayerGround ground(gs, cfg_->natural, cfg_->water_below);
        std::set<TileKey> ignored;
        for (const auto& [id, e] : g.edges()) {
            set_piece({0, id.value}, build_walls(gs, id, ground, wc), ignored);
            set_piece({1, id.value}, build_edge(ctx, id, ground), ignored);
        }
        std::map<TileKey, MeshChunk> next;
        for (const auto& [t, owners] : tile_owners_) assemble(t, owners, next);
        store_.commit_all(next, ctx.world_version(), out, [](const MeshChunk& a, const MeshChunk& b) { return same_content(a, b); });
    }

    void update(const LayerContext& ctx, const ObjectChanges& gr, LayerChanges& out) override {
        const ObjectChanges& ge = *ctx.changes_of(kLayerGradedGround);
        if (ge.everything || gr.everything) return rebuild_all(ctx, out);
        const GradingState& gs = *ctx.state<GradingState>(kLayerGradedGround);
        const RoadGraph& g = ctx.graph();

        // Edges edited (graph) and the places they used to / now occupy.
        std::set<EdgeId> dirty(gr.edges.begin(), gr.edges.end());
        for (NodeId n : gr.nodes)
            for (EdgeId e : g.edges_at(n)) dirty.insert(e);
        std::vector<Box2> hot;
        for (EdgeId id : dirty) {
            const auto it = edge_box_.find(id);
            if (it != edge_box_.end()) {
                hot.push_back(it->second);
                edge_box_.erase(it);
            }
            if (const Edge* e = g.edge(id)) {
                edge_box_[id] = centreline_box(*e);
                hot.push_back(edge_box_[id]);
            }
        }

        // Owners to rebuild.
        std::set<Owner> rebuild;
        std::set<EdgeId> own_edges = dirty;
        own_edges.insert(ge.edges.begin(), ge.edges.end());
        for (EdgeId id : own_edges) {
            rebuild.insert({0, id.value});
            rebuild.insert({1, id.value});
        }
        const double margin = cfg_->structure_neighbour_margin;
        for (const auto& [o, p] : pieces_) {
            if (rebuild.count(o)) continue;
            bool hit = false;
            for (const Box2& h : hot)
                if (overlap(grown(p.foot, margin), h)) hit = true;
            const Box2 fg = grown(p.foot, 6.0);
            for (const Box2& r : gs.changed_rects)
                if (overlap(fg, r)) hit = true;
            if (hit) rebuild.insert(o);
        }
        // A tunnel's headwall stubs meet the last wall panel of its own road.
        for (const Owner& o : std::set<Owner>(rebuild))
            if (o.kind == 0) rebuild.insert({1, o.id});

        if (rebuild.empty()) return;
        const WallContext wc = wall_context_for_graph(g, ctx.region(), sp_);
        const LayerGround ground(gs, cfg_->natural, cfg_->water_below);
        std::set<TileKey> cand;
        for (const Owner& o : rebuild) {
            const EdgeId id{o.id};
            if (o.kind == 0) set_piece(o, build_walls(gs, id, ground, wc), cand);
            else set_piece(o, build_edge(ctx, id, ground), cand);
        }
        std::map<TileKey, MeshChunk> next;
        for (const TileKey& t : cand) {
            const auto it = tile_owners_.find(t);
            if (it != tile_owners_.end()) assemble(t, it->second, next);
        }
        store_.commit(cand, next, ctx.world_version(), out, [](const MeshChunk& a, const MeshChunk& b) { return same_content(a, b); });
    }

private:
    std::optional<Piece> finish(StructureMeshes&& m) const {
        if (m.meshes.empty()) return std::nullopt;
        Piece p;
        p.mesh = std::move(m);
        ChunkParams cp;
        cp.tile_size = ts_;
        for (const auto& [t, c] : build_structure_chunks(p.mesh, cp)) p.tiles.insert(t);
        for (const auto& [name, wm] : p.mesh.meshes)
            for (const Vec3& v : wm.positions) {
                p.foot.x0 = std::min(p.foot.x0, v.x);
                p.foot.y0 = std::min(p.foot.y0, v.y);
                p.foot.x1 = std::max(p.foot.x1, v.x);
                p.foot.y1 = std::max(p.foot.y1, v.y);
            }
        if (p.tiles.empty()) return std::nullopt;
        return p;
    }

    std::optional<Piece> build_walls(const GradingState& gs, EdgeId id, const GroundSampler& ground, const WallContext& wc) const {
        const SampledRoad* sr = gs.sampled(id);
        if (!sr) return std::nullopt;
        std::vector<StructureWallRun> runs;
        for (const WallRun& w : wall_runs(*sr, gs.natural, *gs.params)) {
            StructureWallRun o;
            o.side = w.side;
            o.tier = w.tier;
            o.cut = w.cut;
            o.lo = w.lo;
            o.hi = w.hi;
            for (const WallPoint& q : w.pts) o.pts.push_back({q.x, q.y, q.zTop, q.zBot, q.top, q.h});
            runs.push_back(std::move(o));
        }
        if (runs.empty()) return std::nullopt;
        return finish(build_retaining_walls(runs, ground, sp_, wc));
    }

    std::optional<Piece> build_edge(const LayerContext& ctx, EdgeId id, const GroundSampler& ground) const {
        const Edge* e = ctx.graph().edge(id);
        if (!e || e->structure.empty()) return std::nullopt;
        const auto w = pieces_.find({0, id.value});
        const std::vector<WallEnd>* ends = w != pieces_.end() ? &w->second.mesh.wall_ends : nullptr;
        return finish(build_edge_structures(ctx.graph(), ctx.region(), id, ground, sp_, 0, 0, ends));
    }

    // Replaces the piece of an owner; the tiles it used to and now covers go to `dirty`.
    void set_piece(Owner o, std::optional<Piece>&& now, std::set<TileKey>& dirty) {
        const auto it = pieces_.find(o);
        if (it != pieces_.end()) {
            for (const TileKey& t : it->second.tiles) {
                dirty.insert(t);
                const auto ot = tile_owners_.find(t);
                if (ot != tile_owners_.end()) {
                    ot->second.erase(o);
                    if (ot->second.empty()) tile_owners_.erase(ot);
                }
            }
            pieces_.erase(it);
        }
        if (!now) return;
        for (const TileKey& t : now->tiles) {
            dirty.insert(t);
            tile_owners_[t].insert(o);
        }
        pieces_[o] = std::move(*now);
    }

    void assemble(TileKey t, const std::set<Owner>& owners, std::map<TileKey, MeshChunk>& next) const {
        StructureMeshes acc;
        for (const Owner& o : owners) {
            const auto p = pieces_.find(o);
            if (p != pieces_.end()) append_structures(acc, p->second.mesh);
        }
        ChunkParams cp;
        cp.tile_size = ts_;
        const std::set<TileKey> only{t};
        std::map<TileKey, MeshChunk> chunks = build_structure_chunks(acc, cp, &only);
        const auto it = chunks.find(t);
        if (it != chunks.end()) next[t] = std::move(it->second);
    }

    std::shared_ptr<const GroundLayerConfig> cfg_;
    double ts_;
    StructureParams sp_;
    std::map<Owner, Piece> pieces_;
    std::map<TileKey, std::set<Owner>> tile_owners_;
    std::map<EdgeId, Box2> edge_box_;
    TileStore<MeshChunk> store_;
};

}  // namespace

std::unique_ptr<WorldLayer> make_structures_layer(std::shared_ptr<const GroundLayerConfig> cfg, double tile_size, std::string* error) {
    if (!cfg || !cfg->natural) {
        if (error) *error = "structures layer: natural heightfield missing";
        return nullptr;
    }
    return std::make_unique<StructuresLayer>(std::move(cfg), tile_size);
}

bool add_ground_layers(WorldCache& cache, std::shared_ptr<const GroundLayerConfig> cfg, std::string* error) {
    const double ts = cache.params().tile_size;
    std::unique_ptr<WorldLayer> g = make_graded_ground_layer(cfg, ts, error);
    if (!g || !cache.add_layer(std::move(g), error)) return false;
    if (!cfg->structures) return true;
    std::unique_ptr<WorldLayer> s = make_structures_layer(cfg, ts, error);
    return s && cache.add_layer(std::move(s), error);
}

}  // namespace cp
