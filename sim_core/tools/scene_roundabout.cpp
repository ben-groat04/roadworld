// Isolated so the dependency on the roundabout work (junction_roundabout.cpp) is in one place.
#include "cp/junction_roundabout.h"
#include "scene_fixture.h"

namespace cp::tools {

bool place_roundabout_at(Scene& sc, Vec3 centre, double radius, std::string& error, const std::string& ring_type) {
    const std::string ring = ring_type.empty() ? default_ring_road_type(*sc.region, radius) : ring_type;
    if (!sc.stack.execute(make_place_roundabout(centre, radius, ring, *sc.region))) {
        error = "place_roundabout failed: " + check_place_roundabout(sc.graph, centre, radius, ring, *sc.region);
        return false;
    }
    error.clear();
    return true;
}

bool place_interchange_roundabout(Scene& sc, NodeId node, double radius, std::string& error, const std::string& ring_type) {
    const Node* n = sc.graph.node(node);
    if (!n) {
        error = "roundabout node missing";
        return false;
    }
    return place_roundabout_at(sc, n->pos, radius, error, ring_type);
}

}  // namespace cp::tools
