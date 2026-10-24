#pragma once
// The two geometry primitives of every junction shape (junctionprim1): a KerbPath (straights and circular arcs,
// joined tangent-continuously) and tangent_arc() (the arc of a given radius tangent to two curves, closed form).
// An offset of a straight is a straight and an offset of an arc is a concentric arc, so kerbs, lane edges, island
// edges and marking lines that are offsets of one KerbPath are parallel to each other by construction and cannot
// kink against each other. Planar (Vec2), metres; z is the caller's business.
#include <string>
#include <vector>

#include "cp/vec.h"

namespace cp {

// One piece: starts at p with heading h, runs `len` metres with constant curvature k (1/m, + = turning left; 0 = straight).
struct KerbSeg {
    Vec2 p;
    double h = 0, len = 0, k = 0;
};

class KerbPath {
public:
    KerbPath(Vec2 start, double heading) : start_(start), heading_(heading) {}
    // Appenders continue from the end of the path, so every join is tangent-continuous.
    KerbPath& line(double len);
    KerbPath& arc(double curvature, double len);
    // The path is a closed-form function of s, so any lateral offset is exact (lateral + = left of the direction of travel;
    // an offset arc folds when 1 - lateral * k <= 0, which the caller avoids).
    Vec2 point(double s, double lateral = 0.0) const;
    double heading(double s) const;
    double curvature(double s) const;  // of the base path
    double length() const;
    Vec2 end() const { return point(length()); }
    double end_heading() const { return heading(length()); }
    // Points of the path offset by `lateral`: both ends of every straight and an exact point every `max_turn` radians of every arc.
    std::vector<Vec2> sample(double lateral = 0.0, double max_turn = 0.05) const;
    // Exact distance from p to the base path (closest point on any straight or arc).
    double distance(Vec2 p) const;
    const std::vector<KerbSeg>& segments() const { return segs_; }

private:
    Vec2 start_;
    double heading_;
    std::vector<KerbSeg> segs_;
};

// A curve at one point: the kerb (or any line) through p with heading h and signed curvature k (0 = a straight).
struct LocalCurve {
    Vec2 p;
    double h = 0, k = 0;
};

struct TangentArc {
    bool ok = false;
    std::string reason;        // why not, when !ok
    Vec2 centre;
    double radius = 0;
    Vec2 p0, p1;               // tangent points on the first and second curve
    double a0 = 0, sweep = 0;  // start angle about the centre and signed sweep (shorter way) from p0 to p1
};

// The arc of radius r tangent to curves a and b. side_a / side_b (+1 or -1) say on which side of that curve the arc centre
// lies, + = left of its direction. Of the two solutions the one nearest `hint` is returned. Refuses (ok = false, reason) when
// the curves are parallel, concentric, or too far apart for this radius. Line-line, line-circle and circle-circle are one case.
TangentArc tangent_arc(const LocalCurve& a, int side_a, const LocalCurve& b, int side_b, double r, Vec2 hint);

}  // namespace cp
