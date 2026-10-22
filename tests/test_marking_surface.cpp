// Every marking triangle lies on the road surface: sampled against the asphalt / paving meshes of the same scene, no triangle
// of any mark sinks more than 3 cm below the surface at its centroid or three more interior points. Long strokes and gore
// polygons with sparse vertices cut across a vertical curve or camber and bury themselves (audit of round 1, check 2).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "cp/markings.h"
#include "cp/render_mesh.h"
#include "scene_fixture.h"

using namespace cp;

namespace {

constexpr double kTolerance = 0.03;  // m: the junction mesh is a coarse chord of the true blended surface (RenderMeshParams chord_tolerance 0.02, junction triangles reach 2.6 cm); the cases this test pins sank 5 cm to 39 cm
constexpr double kLift = 0.005;  // m: the exporter and the game lift marks this far above the surface (export_mesh.cpp kMarkingLift)

struct SurfaceGrid {
    struct Tri {
        Vec3 a, b, c;
    };
    std::map<std::pair<int, int>, std::vector<Tri>> cells;
    static constexpr double kCell = 4.0;
    static std::pair<int, int> key(double x, double y) { return {static_cast<int>(std::floor(x / kCell)), static_cast<int>(std::floor(y / kCell))}; }
    void add(const WorldMesh& m) {
        for (std::size_t i = 0; i + 2 < m.indices.size(); i += 3) {
            const Vec3 a = m.positions[m.indices[i]], b = m.positions[m.indices[i + 1]], c = m.positions[m.indices[i + 2]];
            const auto k0 = key(std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}));
            const auto k1 = key(std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y}));
            for (int x = k0.first; x <= k1.first; ++x)
                for (int y = k0.second; y <= k1.second; ++y) cells[{x, y}].push_back({a, b, c});
        }
    }
    // Surface z nearest to `zref` among the triangles covering (x, y); false when none covers it.
    bool z_at(double x, double y, double zref, double& z) const {
        if (std::getenv("CP_SINK_DEBUG2")) {
            const auto it = cells.find(key(x, y));
            if (it != cells.end())
                for (const Tri& t : it->second) {
                    const double det = (t.b.y - t.c.y) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.y - t.c.y);
                    if (std::fabs(det) < 1e-12) continue;
                    const double l1 = ((t.b.y - t.c.y) * (x - t.c.x) + (t.c.x - t.b.x) * (y - t.c.y)) / det;
                    const double l2 = ((t.c.y - t.a.y) * (x - t.c.x) + (t.a.x - t.c.x) * (y - t.c.y)) / det;
                    if (l1 >= 0 && l2 >= 0 && l1 + l2 <= 1) std::printf("  cand z %.4f (mark z %.4f) at %.2f %.2f\n", l1 * t.a.z + l2 * t.b.z + (1 - l1 - l2) * t.c.z, zref, x, y);
                }
        }
        const auto it = cells.find(key(x, y));
        if (it == cells.end()) return false;
        bool found = false;
        for (const Tri& t : it->second) {
            const double det = (t.b.y - t.c.y) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.y - t.c.y);
            if (std::fabs(det) < 1e-12) continue;
            const double l1 = ((t.b.y - t.c.y) * (x - t.c.x) + (t.c.x - t.b.x) * (y - t.c.y)) / det;
            const double l2 = ((t.c.y - t.a.y) * (x - t.c.x) + (t.a.x - t.c.x) * (y - t.c.y)) / det;
            const double l3 = 1 - l1 - l2;
            if (l1 < -1e-9 || l2 < -1e-9 || l3 < -1e-9) continue;
            const double zz = l1 * t.a.z + l2 * t.b.z + l3 * t.c.z;
            if (!found || std::fabs(zz - zref) < std::fabs(z - zref)) z = zz, found = true;
        }
        return found;
    }
};

struct SinkReport {
    std::map<std::string, int> sunk;  // category -> triangles more than 5 mm below the surface
    std::map<std::string, double> worst;
    std::map<std::string, Vec2> where;
    std::map<std::string, std::string> who;
    int checked = 0;
};

SinkReport sink_report(const std::string& scene) {
    std::string err;
    auto sc = tools::build_scene(scene, CP_DATA_DIR, err);
    REQUIRE_MESSAGE(sc, err);
    JunctionSet js = build_plain_junctions(sc->graph, *sc->region, sc->overrides);
    const RoundaboutResult rr = apply_roundabouts(js, sc->graph, *sc->region, sc->overrides);
    WorldMeshSet all;
    for (const auto& [id, e] : sc->graph.edges()) append_mesh(all, build_edge_mesh(sc->graph, *sc->region, id, js));
    for (const auto& [n, j] : js.junctions) append_mesh(all, build_junction_mesh(sc->graph, *sc->region, j));
    for (const auto& l : rr.layouts) append_mesh(all, build_roundabout_mesh(sc->graph, *sc->region, l));
    SurfaceGrid grid;
    for (const char* s : {"asphalt"})  // marks lie on carriageway; the paving polygon (kerb top, 12.5 cm higher) abuts the lane edge, so a mark hugging a kerb would sample it
        if (all.count(s)) grid.add(all.at(s));
    auto rules = load_marking_rules_by_id(CP_DATA_DIR, sc->region->id);
    REQUIRE_MESSAGE(rules, rules.error);
    MarkingParams mp;
    mp.roundabouts = &rr;
    const MarkingSet ms = generate_markings(sc->graph, *sc->region, *rules, js, mp).merged();
    SinkReport rep;
    for (const Marking& m : ms.marks) {
        const auto tri = triangulate_marking(ms, m);
        const auto pts = ms.points(m);
        for (std::size_t t = 0; t + 2 < tri.size(); t += 3) {
            if (scene == "interchange" && pts[tri[t]].xy().length() < 70.0) continue;  // the fixture's raised ring and its approaches need earthworks (out of scope: the ring meshes sit at ground level)
            const Vec3 a = pts[tri[t]], b = pts[tri[t + 1]], c = pts[tri[t + 2]];
            double lowest = 1e9;
            bool any = false;
            for (const auto& [u, v] : {std::pair{1.0 / 3, 1.0 / 3}, {0.6, 0.2}, {0.2, 0.6}, {0.2, 0.2}}) {
                const double x = a.x * (1 - u - v) + b.x * u + c.x * v, y = a.y * (1 - u - v) + b.y * u + c.y * v;
                const double z = a.z * (1 - u - v) + b.z * u + c.z * v;
                double zs;
                if (!grid.z_at(x, y, z, zs)) continue;
                lowest = std::min(lowest, z + kLift - zs);
                any = true;
            }
            if (!any) continue;
            ++rep.checked;
            if (lowest < -kTolerance) {
                const std::string name = marking_category_name(m.category);
                ++rep.sunk[name];
                if (std::getenv("CP_SINK_DEBUG") && name == "edge_line")
                    std::printf("%s edge %llu node %llu at %.2f %.2f dz %.4f verts %u\n", scene.c_str(), static_cast<unsigned long long>(m.edge.value),
                                static_cast<unsigned long long>(m.node.value), (a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, lowest, m.count);
                if (lowest < rep.worst[name]) { rep.where[name] = {(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3}; rep.who[name] = "edge " + std::to_string(m.edge.value) + " node " + std::to_string(m.node.value) + " verts " + std::to_string(m.count) + " tri edge " + std::to_string(std::max({(a.xy() - b.xy()).length(), (b.xy() - c.xy()).length(), (c.xy() - a.xy()).length()})); }
                rep.worst[name] = std::min(rep.worst.count(name) ? rep.worst[name] : 0.0, lowest);
            }
        }
    }
    return rep;
}

}  // namespace

TEST_CASE("markings sit on the surface: no triangle more than 3 cm below the asphalt (interchange, roundabout)") {
    for (const std::string scene : {"interchange", "roundabout", "roundabout_small", "roundabout3"}) {
        const SinkReport r = sink_report(scene);
        CHECK_MESSAGE(r.checked > 100, scene);
        for (const auto& [cat, n] : r.sunk) CHECK_MESSAGE(n == 0, scene, ": ", n, " ", cat, " triangles sink up to ", r.worst.at(cat), " m, worst near (", r.where.at(cat).x, ", ", r.where.at(cat).y, ") ", r.who.at(cat));
    }
}
