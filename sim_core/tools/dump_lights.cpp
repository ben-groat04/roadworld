// Writes the street light columns of a named case-1 scene (residential street) as JSON for plotting:
//   dump_lights [--data <dir>] [--driving left|right] <scene>     (JSON to stdout)
// Scenes (all built through commands, like a player edit):
//   narrow  one-way residential street, 330 m (7.25 m kerb to kerb: single row, photo 103)
//   wide    two-way residential street with parking, 330 m (10 m kerb to kerb: staggered, photo 101)
//   tee_south  the same with the side road on the south side (mirror of tee, for driving-side checks)
//   tee     the wide street with a side road joining it at the middle on the north side (photos 102, 113)
// Tooling only; not part of the sim_core library.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

#include "cp/command.h"
#include "cp/junction.h"
#include "cp/lanes.h"
#include "cp/road_commands.h"
#include "cp/street_lights.h"
#include "scene_fixture.h"

using namespace cp;

namespace {
void draw(RoadGraph& g, CommandStack<RoadGraph>& st, Vec3 a, Vec3 b, bool one_way, NodeId na = {}) {
    DrawRoadSpec s;
    s.road_type = "residential";
    s.one_way = one_way;
    s.start.pos = a;
    s.end.pos = b;
    s.start.existing_node = na;
    if (!st.execute(make_draw_road(s))) {
        std::fprintf(stderr, "draw failed\n");
        std::exit(2);
    }
    (void)g;
}
}  // namespace

int main(int argc, char** argv) {
    std::string data = CP_DATA_DIR, scene, driving = "left";
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--data" && i + 1 < argc) data = argv[++i];
        else if (a == "--driving" && i + 1 < argc) driving = argv[++i];
        else scene = a;
    }
    auto loaded = load_region_pack_by_id(data, "uk");
    if (!loaded) {
        std::fprintf(stderr, "%s\n", loaded.error.c_str());
        return 2;
    }
    loaded->driving_side = driving == "right" ? DrivingSide::Right : DrivingSide::Left;
    auto region = std::make_shared<const RegionPack>(*loaded);
    RoadGraph g;
    g.set_region(region);
    CommandStack<RoadGraph> st{g};
    if (scene == "narrow") draw(g, st, {0, 0, 0}, {330, 0, 0}, true);
    else if (scene == "wide") draw(g, st, {0, 0, 0}, {330, 0, 0}, false);
    else if (scene == "tee" || scene == "tee_south") {
        // Spokes from one centre node so the side road shares the junction node.
        draw(g, st, {165, 0, 0}, {330, 0, 0}, false);
        const NodeId centre = g.edges().begin()->second.a;
        draw(g, st, {165, 0, 0}, {0, 0, 0}, false, centre);
        draw(g, st, {165, 0, 0}, {165, scene == "tee" ? 165.0 : -165.0, 0}, false, centre);
    } else {
        std::fprintf(stderr, "scene must be narrow, wide, tee or tee_south\n");
        return 2;
    }
    JunctionSet js = build_plain_junctions(g, *region, {});
    const std::vector<StreetLight> v = generate_street_lights(g, *region, js).merged();
    const RoadType* rt = region->road_type("residential");
    std::printf("{\"scene\":\"%s\",\"driving\":\"%s\",\"spacing\":%.3f,\"height\":%.3f,\"edges\":[", scene.c_str(), driving.c_str(),
                rt->street_lights.spacing, rt->street_lights.mounting_height);
    bool first = true;
    for (const auto& [id, e] : g.edges()) {
        const Vec3 a = g.node(e.a)->pos, b = g.node(e.b)->pos;
        std::printf("%s{\"ax\":%.3f,\"ay\":%.3f,\"bx\":%.3f,\"by\":%.3f,\"one_way\":%s}", first ? "" : ",", a.x, a.y, b.x, b.y,
                    e.one_way ? "true" : "false");
        first = false;
    }
    std::printf("],\"lights\":[");
    first = true;
    for (const StreetLight& l : v) {
        std::printf("%s{\"x\":%.3f,\"y\":%.3f,\"heading\":%.4f,\"h\":%.2f,\"outreach\":%.2f,\"origin\":%d,\"side\":%d}", first ? "" : ",", l.position.x,
                    l.position.y, l.heading, l.mounting_height, l.outreach, static_cast<int>(l.origin), static_cast<int>(l.side));
        first = false;
    }
    std::printf("]}\n");
    return 0;
}
