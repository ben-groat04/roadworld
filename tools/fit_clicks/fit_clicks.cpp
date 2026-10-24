// Click-sequence fitter for the m3ui playtest (rebuilt 24 Oct 2026, m3ui-r3).
// Links sim_core; carries a copy of CPSimWorld.cpp MakeProtoTerrain (the prototype's terrain, sim = prototype - 1024).
// Pointer rays are vertical (mpp 0.3), so a click lands exactly where aimed (Shift) or on the snap the DrawSession gives.
// Usage: fit_clicks <data-dir> <mode> ; modes: c13 c15 c16 c17 c18 eval
// Build: see tools/fit_clicks/README.txt (one g++ line).
#include <cp/road_tool.h>
#include <cp/tool_hud.h>
#include <cp/region_pack.h>
#include <cp/heightfield.h>
#include <cp/road_graph.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>

using namespace cp;
namespace {
double H(int X, int Y) {
    const std::uint64_t V = static_cast<std::uint64_t>(static_cast<std::int64_t>(X) * 374761393LL + static_cast<std::int64_t>(Y) * 668265263LL + 1337LL * 2246822519LL);
    std::uint32_t h = static_cast<std::uint32_t>(V & 0xffffffffULL);
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return static_cast<double>(h) / 4294967295.0;
}
double Sm(double T) { return T * T * (3 - 2 * T); }
double VN(double X, double Y) {
    const double Xi = std::floor(X), Yi = std::floor(Y), Xf = Sm(X - Xi), Yf = Sm(Y - Yi);
    const int Ix = static_cast<int>(Xi), Iy = static_cast<int>(Yi);
    const double A = H(Ix, Iy), B = H(Ix + 1, Iy), C = H(Ix, Iy + 1), D = H(Ix + 1, Iy + 1);
    return A + (B - A) * Xf + (C - A) * Yf + (A - B - C + D) * Xf * Yf;
}
double Fbm(double X, double Y) {
    double S = 0, A = 0.5, F = 1;
    for (int O = 0; O < 5; ++O) { S += A * VN(X * F, Y * F); A *= 0.42; F *= 2.03; }
    return S / 0.84;
}
std::shared_ptr<Heightfield> Terrain() {
    constexpr int N = 513;
    constexpr double World = 2048.0, Cell = World / (N - 1);
    auto Hf = std::make_shared<Heightfield>(Vec2{-World / 2, -World / 2}, Cell, N, N, 0.0f);
    for (int J = 0; J < N; ++J)
        for (int I = 0; I < N; ++I) {
            const double X = I * Cell, Y = J * Cell;
            double h = 10 + 150 * std::pow(Fbm(X / 900, Y / 900), 1.7);
            const double Vx = X - (Y * 0.85 + 180 * std::sin(Y / 260));
            h -= 45 * std::exp(-(Vx - 300) * (Vx - 300) / (2 * 140 * 140));
            h += 35 / (1 + std::exp(-((Y - X * 0.4) - 1250) / 25));
            Hf->set(I, J, static_cast<float>(std::max(2.0, h)));
        }
    return Hf;
}
const double kPi = 3.14159265358979323846;
double Rad(double Deg) { return Deg * kPi / 180.0; }
struct P2 { double x, y; };
P2 Off(P2 p, double deg, double d) { return {p.x + d * std::sin(Rad(deg)), p.y + d * std::cos(Rad(deg))}; }

std::shared_ptr<Heightfield> G;
std::shared_ptr<const RegionPack> Region;
RoadGraph Graph;
PointerInput Ray(double x, double y) {
    PointerInput in;
    in.ray.origin = {x, y, 3000};
    in.ray.dir = {0, 0, -1};
    in.metres_per_pixel = 0.3;
    return in;
}
double Z(P2 p) { return G->height(p.x, p.y); }

struct Pt { double x, y; int pgup = 0; double step = 1; bool shift = true; };
struct Result { DrawPreview pv; std::vector<HudLine> hud; std::vector<Vec3> placed; bool ok = true; };
Result Eval(const char* type, bool oneWay, const std::vector<Pt>& clicks, Pt hover) {
    Result r;
    DrawSession s(Graph, *G);
    s.set_road_type(type);
    s.set_one_way(oneWay);
    for (const Pt& c : clicks) {
        s.set_height_offset(0);
        s.adjust_height(c.pgup * c.step);
        Modifiers m; m.snap_off = c.shift;
        ClickResult cr = s.click(Ray(c.x, c.y), m);
        if (!cr.added) r.ok = false;
    }
    s.set_height_offset(0);
    s.adjust_height(hover.pgup * hover.step);
    Modifiers m; m.snap_off = hover.shift;
    r.pv = s.hover(Ray(hover.x, hover.y), m);
    HudContext ctx; ctx.snap_off = hover.shift; ctx.height_offset = s.height_offset();
    r.hud = draw_hud(r.pv, ctx);
    r.placed = s.points();
    return r;
}
void Print(const Result& r, const char* what) {
    std::printf("--- %s%s\n", what, r.ok ? "" : "  (a click was refused)");
    for (const HudLine& l : r.hud) std::printf("  %s\n", l.text().c_str());
    for (const ProfileGrade& g : r.pv.profile.grades) std::printf("  grade run %.0f..%.0f z %.1f -> %.1f %s\n", g.s0, g.s1, g.z0, g.z1, g.label.c_str());
}

void GroundLine(P2 p0, double hdg, std::initializer_list<double> ss) { std::printf("  ground:"); for (double s : ss) std::printf(" %.0f:%.1f", s, Z(Off(p0, hdg, s))); std::puts(""); }
struct Cand { double e = 1e9; P2 p{0, 0}; P2 q{0, 0}; double a = 0, b = 0; };
template <int N> void Keep(Cand (&best)[N], const Cand& c) {
    int w = 0;
    for (int i = 1; i < N; ++i) if (best[i].e > best[w].e) w = i;
    if (c.e < best[w].e) best[w] = c;
}
template <int N> void Sorted(Cand (&best)[N]) { std::sort(best, best + N, [](const Cand& a, const Cand& b) { return a.e < b.e; }); }
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: fit_clicks <data-dir> <mode>\n"); return 2; }
    auto rp = load_region_pack_by_id(argv[1], "uk");
    if (!rp) { std::fprintf(stderr, "region: %s\n", rp.error.c_str()); return 2; }
    Region = std::make_shared<const RegionPack>(*rp);
    Graph.set_region(Region);
    G = Terrain();
    const std::string mode = argv[2];

    if (mode == "c13") {   // p0 = c12's point (108,-722); p1 23.4 east; hover 10.5 away; min R 6, bearing 333, total 34, grade 9.9, z 73.0
        const P2 q0{108, -722};
        Cand best[6];
        for (double dx = -3; dx <= 3; dx += 1) for (double dy = -3; dy <= 3; dy += 1) for (double d1 = 16; d1 <= 24; d1 += 2) for (double a = 300; a < 360; a += 3) for (double d2 : {10.5}) {
            const P2 p0{q0.x + dx, q0.y + dy};
            const P2 p1{p0.x + d1, p0.y}, p2 = Off(p1, a, d2);
            Result r = Eval("residential", false, {{p0.x, p0.y}, {p1.x, p1.y}}, {p2.x, p2.y, 0, 1, true});
            const Readouts& o = r.pv.readouts;
            if (!r.pv.has_pick) continue;
            const double e = std::fabs(o.height - 73.0) + std::fabs(o.heading_deg - 333) / 3 + std::fabs(o.span_length - 10.5) + std::fabs(o.min_radius - 6) + std::fabs(o.length - 34) / 2 + std::fabs(o.grade_pct - 9.9) * 2 + std::fabs(Z(p0) - 71.5) * 2;
            Cand c; c.e = e; c.p = p2; c.a = d1; c.b = a; c.q = p0;
            Keep(best, c);
        }
        Sorted(best);
        for (auto& b : best) {
            if (b.e > 1e8) continue;
            const P2 p0 = b.q, p1{p0.x + b.a, p0.y};
            Result r = Eval("residential", false, {{p0.x, p0.y}, {p1.x, p1.y}}, {b.p.x, b.p.y, 0, 1, true});
            char t[160]; std::snprintf(t, sizeof t, "c13 p0 (%.1f,%.1f) d1 %.1f hover (%.2f,%.2f) err %.2f", p0.x, p0.y, b.a, b.p.x, b.p.y, b.e);
            Print(r, t);
        }
    } else if (mode == "c15") {   // z 45.2, span 40, bearing 345, grade 33.2, max 38.2, total 80; profile 17 -> 32 -> 45.2
        Cand best[6];
        for (double x = -592; x <= -578; x += 0.25) for (double y = -880; y <= -864; y += 0.25) {
            const P2 p0{x, y}, p1 = Off(p0, 345, 40), p2 = Off(p0, 345, 80);
            Cand c; c.p = p0; c.e = std::fabs(Z(p2) - 45.2) + std::fabs(Z(p1) - 31.9) + 0.5 * std::fabs(Z(p0) - 17.0);
            Keep(best, c);
        }
        Sorted(best);
        for (auto& b : best) {
            const P2 p1 = Off(b.p, 345, 40), p2 = Off(b.p, 345, 80);
            Result r = Eval("residential", false, {{b.p.x, b.p.y}, {p1.x, p1.y}}, {p2.x, p2.y, 0, 1, false});
            char t[160]; std::snprintf(t, sizeof t, "c15 p0 (%.1f,%.1f) err %.2f", b.p.x, b.p.y, b.e);
            Print(r, t);
        }
    } else if (mode == "c16") {   // z 58.4 (+25), span 232, bearing 90, total 432, R inf, grade 12.0 max 17.4; road z 65 at 0, ~39 at 200
        Cand best[24];
        for (double x = -700; x <= 600; x += 1) for (double y = -800; y <= 800; y += 1) {
            const P2 p0{x, y}, p1{x + 200, y}, p2{x + 432, y};
            Cand c; c.p = p0; c.e = std::fabs(Z(p0) + 25 - 65.5) + std::fabs(Z(p2) + 25 - 58.4) + std::fabs(Z(p1) + 25 - 30.6);
            Keep(best, c);
        }
        Sorted(best);
        for (auto& b : best) {
            const P2 p1{b.p.x + 200, b.p.y}, p2{b.p.x + 432, b.p.y};
            for (int mid : {25}) {
                Result r = Eval("residential", false, {{b.p.x, b.p.y, 25, 1}, {p1.x, p1.y, mid, 1}}, {p2.x, p2.y, 25, 1, false});
                char t[160]; std::snprintf(t, sizeof t, "c16 p0 (%.1f,%.1f) err %.2f mid %d x 5 m", b.p.x, b.p.y, b.e, mid);
                Print(r, t); GroundLine(b.p, 90, {0, 100, 200, 300, 432});
            }
        }
    } else if (mode == "c17") {   // z 43.5 (-22), span 144, bearing 150, grade -15.4; start road z 65.6 (dz -25), end ground 65.5
        Cand best[24];
        for (double x = -500; x <= 300; x += 1) for (double y = -700; y <= -250; y += 1) {
            const P2 p0{x, y}, p1 = Off(p0, 150, 144);
            Cand c; c.p = p0; c.e = std::fabs(Z(p1) - 22 - 43.5) + std::fabs(Z(p0) - 25 - 65.6);
            Keep(best, c);
        }
        Sorted(best);
        for (auto& b : best) {
            const P2 p1 = Off(b.p, 150, 144);
            Result r = Eval("residential", false, {{b.p.x, b.p.y, -5, 5}}, {p1.x, p1.y, -22, 1, false});
            char t[160]; std::snprintf(t, sizeof t, "c17 p0 (%.1f,%.1f) err %.2f", b.p.x, b.p.y, b.e);
            Print(r, t); GroundLine(b.p, 150, {0, 40, 80, 120, 144});
        }
    } else if (mode == "c18") {   // A road, z 85.8, span 72.1, bearing 64, minR 184, grade 7.5, total 144; profile 75.3 / 80.4 / 85.8
        Cand best[10];
        for (double x = -60; x <= 140; x += 1) for (double y = -720; y <= -520; y += 1) for (double h1 = 20; h1 <= 100; h1 += 1) for (double turn : {-30., -15., 15., 30.}) {
            const P2 p0{x, y}, p1 = Off(p0, h1, 72), p2 = Off(p1, h1 + turn, 72);
            const double e = std::fabs(Z(p0) - 75.3) + std::fabs(Z(p1) - 80.4) + std::fabs(Z(p2) - 85.8);
            if (e > 1.2) continue;
            Cand c; c.e = e; c.p = p0; c.a = h1; c.b = turn;
            Keep(best, c);
        }
        Sorted(best);
        for (auto& b : best) {
            if (b.e > 1e8) continue;
            const P2 p1 = Off(b.p, b.a, 72), p2 = Off(p1, b.a + b.b, 72);
            Result r = Eval("a_road_dual", false, {{b.p.x, b.p.y}, {p1.x, p1.y}}, {p2.x, p2.y, 0, 1, false});
            char t[200]; std::snprintf(t, sizeof t, "c18 p0 (%.1f,%.1f) h1 %.0f turn %.0f err %.2f", b.p.x, b.p.y, b.a, b.b, b.e);
            Print(r, t);
        }
    } else if (mode == "map") {   // map x0 y0 x1 y1 step: ASCII ground (digit = height/10, ~ water < 14)
        const double x0 = std::atof(argv[3]), y0 = std::atof(argv[4]), x1 = std::atof(argv[5]), y1 = std::atof(argv[6]), st = std::atof(argv[7]);
        for (double y = y1; y >= y0; y -= st) { for (double x = x0; x <= x1; x += st) { const double z = Z({x, y}); std::putchar(z < 14 ? 126 : 48 + std::min(9, static_cast<int>(z / 10))); } std::printf(" y=%.0f", y); std::puts(""); }
    } else if (mode == "water") {   // water <x> <y>: nearest ground below 14 m in 8 compass sectors (what a view from there sees)
        const P2 p{std::atof(argv[3]), std::atof(argv[4])};
        for (int a = 0; a < 360; a += 30) { double d = 0; for (; d < 1200; d += 4) if (Z(Off(p, a, d)) < 14) break; std::printf("  bearing %3d: water at %s%.0f m\n", a, d >= 1200 ? ">" : "", d); }
    } else if (mode == "eval") {   // eval <type> x0 y0 ... xh yh : clicks all Shift, the last pair is the hover (no Shift)
        std::vector<Pt> cl;
        for (int i = 4; i + 1 < argc - 2; i += 2) cl.push_back({std::atof(argv[i]), std::atof(argv[i + 1])});
        Result r = Eval(argv[3], false, cl, {std::atof(argv[argc - 2]), std::atof(argv[argc - 1]), 0, 1, false});
        Print(r, "eval");
    }
    return 0;
}
