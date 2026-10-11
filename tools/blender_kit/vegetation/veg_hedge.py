"""Hedge modules (round 2). Design: a lumpy opaque core (periodic noise so modules tile; veg_core is tinted to the leaf mean so it
never reads as a dark slab) plus many small leaf-spray cards (0.15-0.30 m) scattered on the surface with randomised
orientation, stray shoots above the top line, and (overgrown) emergent shoots. Cross-section follows the photos:
  A    flailed roadside hedge, near-vertical face, rounded shoulder, top about 60 percent of the base (street 35, 36, 66 right)
  box  square-shouldered trimmed hedge (street 66 left, 67 left)
  over overgrown: domed, bulging (street 59, 67 right, 68 left)
Variants V04 (gappy: no closed core, bare stems, clumps with see-through gaps, street 58, 62, 69) and V05 (thin, 0.6 m) are new.
LOD1/LOD2 use the same height/width noise and the core is inflated by the mean card poke-out so the silhouettes match LOD0."""
import math, random, bisect
from mathutils import Vector
from veg_common import *

HEDGES = {
    "hedge_trimmed": {
        "V00": dict(L=4.0, H=1.6, W=1.1, seed=11, end=None, shape="A"), "V01": dict(L=4.0, H=2.3, W=1.5, seed=12, end=None, shape="A"),
        "V02": dict(L=2.0, H=1.9, W=1.3, seed=13, end=None, shape="box"), "V03": dict(L=4.0, H=3.0, W=1.9, seed=14, end=None, shape="A"),
        "E00": dict(L=2.0, H=1.9, W=1.3, seed=15, end="taper", shape="A"), "E01": dict(L=2.0, H=1.9, W=1.3, seed=16, end="cut", shape="A"),
        "V04": dict(L=4.0, H=2.1, W=1.2, seed=17, end=None, shape="A", gappy=True),
        "V05": dict(L=4.0, H=1.7, W=0.6, seed=18, end=None, shape="box"),
    },
    "hedge_overgrown": {
        "V00": dict(L=4.0, H=2.2, W=1.8, seed=21, end=None, shape="over"), "V01": dict(L=4.0, H=3.0, W=2.4, seed=22, end=None, shape="over"),
        "V02": dict(L=4.0, H=3.6, W=2.8, seed=23, end=None, shape="over"), "V03": dict(L=2.0, H=2.0, W=1.8, seed=24, end=None, shape="over"),
        "E00": dict(L=4.0, H=2.6, W=2.2, seed=25, end="taper", shape="over"), "E01": dict(L=4.0, H=2.6, W=2.2, seed=26, end="cut", shape="over"),
        "V04": dict(L=4.0, H=2.8, W=1.9, seed=27, end=None, shape="over", gappy=True),
    },
}
ROLE = {None: "module", "taper": "end_taper", "cut": "end_cut"}

PROFILES = {
    "A": [(-1, 0), (-0.97, 0.12), (-0.62, 0.90), (-0.45, 1.0), (0, 1.0), (0.45, 1.0), (0.62, 0.90), (0.97, 0.12), (1, 0)],
    "box": [(-1, 0), (-1, 0.80), (-0.92, 0.94), (-0.72, 1.0), (0, 1.0), (0.72, 1.0), (0.92, 0.94), (1, 0.80), (1, 0)],
    "over": [(-1, 0), (-1.0, 0.30), (-0.88, 0.70), (-0.55, 0.97), (-0.15, 1.04), (0.15, 1.04), (0.55, 0.97), (0.88, 0.70), (1, 0.30), (1, 0)],
}
_PROF = {}


def _profile(shape, R):
    key = (shape, R)
    if key in _PROF:
        return _PROF[key]
    pts = list(PROFILES[shape])
    for _ in range(2):  # Chaikin corner cutting, endpoints kept
        n = [pts[0]]
        for a, b in zip(pts[:-1], pts[1:]):
            n.append((0.75 * a[0] + 0.25 * b[0], 0.75 * a[1] + 0.25 * b[1]))
            n.append((0.25 * a[0] + 0.75 * b[0], 0.25 * a[1] + 0.75 * b[1]))
        n.append(pts[-1])
        pts = n
    cum = [0.0]
    for a, b in zip(pts[:-1], pts[1:]):
        cum.append(cum[-1] + math.hypot(b[0] - a[0], (b[1] - a[1]) * 0.7))
    out = []
    for j in range(R):
        t = cum[-1] * j / (R - 1)
        k = min(max(bisect.bisect_right(cum, t) - 1, 0), len(pts) - 2)
        f = (t - cum[k]) / max(1e-9, cum[k + 1] - cum[k])
        out.append((pts[k][0] + (pts[k + 1][0] - pts[k][0]) * f, pts[k][1] + (pts[k + 1][1] - pts[k][1]) * f))
    _PROF[key] = out
    return out


def build_hedge(kind, spec, lod):
    rng = random.Random(spec["seed"] * 7 + 1)
    trimmed = kind == "hedge_trimmed"
    gappy = spec.get("gappy", False)
    L, H, W = spec["L"], spec["H"], spec["W"]
    end = spec["end"]
    vm = VMesh("hedge")
    seg_len = (0.5, 0.8, 1.0)[lod]
    R = ((12 if trimmed else 14), 9, 7)[lod]
    nseg = max(2, round(L / seg_len))
    core_mat = "veg_core" if lod < 2 else "veg_canopy_far"
    amp = 0.04 if trimmed else 0.26
    # top-line wobble 0.1-0.2 m (relative amplitude on H), low frequency so it reads over 3-6 m runs
    fH = periodic_noise(rng, L, 3, (0.085 if trimmed else 0.16), 3)
    fW = periodic_noise(rng, L, 3, 0.05 if trimmed else 0.2, 4)
    fa, fb = [periodic_noise(rng, L, 4, 1.0, 7) for _ in range(2)]
    jit_amp = 0.015 if trimmed else 0.05
    d = min(1.1, L * 0.45)
    infl = (0.0, 0.07, 0.11)[lod]
    prof = _profile(spec["shape"], R)
    cols = []
    for i in range(nseg + 1):
        x = -L / 2 + L * i / nseg
        h = H * (1 + fH(x)) + infl * 0.9
        w = W * (1 + fW(x)) / 2 + infl
        row = []
        for j in range(R):
            y0, z0 = prof[j]
            y, z = y0 * w, z0 * h
            bump = amp * (fa(x + L * 0.5 * (y0 + 1) / 2) * 0.6 + fb(x + L * 0.31 * (y0 + 1)) * 0.4) * (0.2 + z0)
            if lod == 0 and 0 < i < nseg:
                bump += rng.uniform(-jit_amp, jit_amp) * z0
            y *= 1 + bump
            z *= 1 + bump
            if end == "taper" and x > L / 2 - d:
                u = (x - (L / 2 - d)) / d
                y *= max(0.05, math.sqrt(max(0.0, 1 - u * u)))
                z *= max(0.05, (1 - u ** 4) ** 0.5)
            row.append((x, y, max(z, 0.0)))
        cols.append(row)
    ids = [[vm.vert(p) for p in row] for row in cols]
    tris = []  # for sampling cards: (p0, p1, p2, normal, area)
    for i in range(nseg):
        for j in range(R - 1):
            q = [ids[i][j], ids[i + 1][j], ids[i + 1][j + 1], ids[i][j + 1]]
            P = [Vector(vm.verts[k]) for k in q]
            n = (P[1] - P[0]).cross(P[3] - P[0])
            if n.length < 1e-9:
                n = (P[2] - P[1]).cross(P[3] - P[1])
            if n.length < 1e-9:
                continue
            nn = n.normalized()
            cen = (P[0] + P[1] + P[2] + P[3]) / 4
            if nn.dot(Vector((0, cen.y, cen.z - 0.4 * H))) < 0:
                nn = -nn
                q = q[::-1]
            if not gappy or lod > 0:
                bshade = (0.35 + 0.35 * min(1.0, cen.z / H) + rng.uniform(-0.05, 0.05)) if lod < 2 else (0.18 + 0.22 * (0.5 + 0.5 * math.sin(1.7 * cen.x + 2.1 * cen.z)) + rng.uniform(-0.04, 0.04))
                vm.face(q, core_mat, [(vm.verts[k][0], vm.verts[k][2]) for k in q], [None] * 4,
                        [(min(1, vm.verts[k][2] / H), 0, bshade) for k in q])
            tris.append((P[0], P[1], P[2], nn, (P[1] - P[0]).cross(P[2] - P[0]).length / 2))
            tris.append((P[0], P[2], P[3], nn, (P[2] - P[0]).cross(P[3] - P[0]).length / 2))
    # module joints: neighbours differ in height/offset, so the open end faces get cards too (no flat pale core faces)
    for ring_i, sgn_x in ((0, -1.0), (nseg, 1.0)):
        if ring_i == nseg and end is not None:
            continue
        Pj = [Vector(vm.verts[k]) for k in ids[ring_i]]
        cj = sum(Pj, Vector()) / len(Pj)
        for a in range(len(Pj) - 1):
            area = (Pj[a] - cj).cross(Pj[a + 1] - cj).length / 2
            tris.append((cj, Pj[a], Pj[a + 1], Vector((sgn_x, 0, 0)), area * (0.8 if lod == 0 else 2.6)))
    if end == "cut":
        ring = ids[nseg]
        face = ring[::-1]
        if not gappy or lod > 0:
            vm.face(face, core_mat, [(vm.verts[k][1], vm.verts[k][2]) for k in face], [None] * len(face), [(0.3, 0, 0.55)] * len(face))
        P = [Vector(vm.verts[k]) for k in ring]
        c0 = sum(P, Vector()) / len(P)
        for a in range(len(P) - 1):
            area = (P[a] - c0).cross(P[a + 1] - c0).length / 2
            tris.append((c0, P[a], P[a + 1], Vector((1, 0, 0)), area * (1.25 if lod == 0 else 3.0)))  # end faces get 25 percent more cards (no bare core)
    ends = [(ids[0], False)] + ([(ids[nseg], True)] if end != "cut" else [])
    for ring, plus in ends:
        if gappy and lod == 0:
            continue
        face = ring[::-1] if plus else list(ring)
        vm.face(face, core_mat, [(vm.verts[k][1], vm.verts[k][2]) for k in face], [None] * len(face), [(0.3, 0, 0.3 if lod == 0 else 0.5)] * len(face))
    _fix_core_normals(vm)

    # ---- leaf cards ---------------------------------------------------------------------------------------------
    if lod == 0:
        dens, csz = (180 if trimmed else 150), (0.2 if trimmed else 0.22)
        if gappy:
            dens *= 0.85
    elif lod == 1:
        dens, csz = (22 if trimmed else 19), (0.42 if trimmed else 0.5)
    else:
        dens, csz = (1.2 if trimmed else 1.2), 0.75
    cum = []
    tot = 0
    for t in tris:
        tot += t[4]
        cum.append(tot)
    ncards = int(tot * dens)
    spread = 0.5 if trimmed else 0.95
    for _ in range(ncards):
        r = rng.random() * tot
        t = tris[min(bisect.bisect_left(cum, r), len(tris) - 1)]
        a, b = rng.random(), rng.random()
        if a + b > 1:
            a, b = 1 - a, 1 - b
        p = t[0] + (t[1] - t[0]) * a + (t[2] - t[0]) * b
        n = t[3]
        if gappy and lod == 0 and not _keep_gappy(p.x, p.z, H):
            continue
        off = rng.uniform(0.0, 0.04 if trimmed else 0.10) if lod == 0 else 0.0
        c = p + n * off
        cn = norm(n + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1))) * spread)
        rect, sz = LEAF_CELLS[LEAF_HEDGE], csz * rng.uniform(0.75, 1.5)
        shade_n = norm(n * 0.7 + Z * 0.3)
        vm.card(c, cn, Z, sz, sz, rect, "veg_leaf", shade_n, min(1.0, c.z / H) * 0.6, rng.random(),
                _shade(p, off, rng, trimmed), roll=rng.uniform(0, 6.28), flip_u=rng.random() < 0.5)
    # ---- stems for the gappy variants -------------------------------------------------------------------------------
    if gappy and lod < 2:
        nst = int(L * (9 if lod == 0 else 4))
        for _ in range(nst):
            x = rng.uniform(-L / 2 + 0.05, L / 2 - 0.05)
            y = rng.uniform(-W * 0.3, W * 0.3)
            top = H * rng.uniform(0.6, 1.0) * (1 + fH(x))
            pts = [Vector((x + rng.uniform(-0.03, 0.03) * k, y + rng.uniform(-0.03, 0.03) * k, top * k / 4)) for k in range(5)]
            vm.tube(pts, [0.022 - 0.004 * k for k in range(5)], 4 if lod == 0 else 3, "veg_bark",
                    wind_fn=lambda q, H=H: min(1.0, max(0.0, q.z / H)) * 0.4)
            if lod == 0:
                for k in range(2):
                    z = top * rng.uniform(0.45, 0.9)
                    a2 = rng.uniform(0, 6.28)
                    e = Vector((x + math.cos(a2) * 0.3, y + math.sin(a2) * 0.3, z + rng.uniform(0.1, 0.3)))
                    vm.tube([Vector((x, y, z)), e], [0.008, 0.003], 3, "veg_bark")
    # ---- stray / emergent shoots -----------------------------------------------------------------------------------
    if lod < 2:
        nshoot = int(L * ((1.8 if trimmed else 2.0) if lod == 0 else 0.8))
        for _ in range(nshoot):
            x = rng.uniform(-L / 2 + 0.2, L / 2 - 0.2)
            wy = W * (0.22 if trimmed else 0.3)
            y = rng.uniform(-wy, wy)
            z0 = H * (1 + fH(x)) * (0.9 if trimmed else 0.92)
            ln = rng.uniform(0.3, 0.55) if trimmed else rng.uniform(0.4, 0.95)
            dirv = norm(Vector((rng.uniform(-0.3, 0.3), rng.uniform(-0.5, 0.5), 1.0)))
            pts, rad = [], []
            p = Vector((x, y, z0 * 0.9))
            segs = 3 if trimmed else 4
            for k in range(segs + 1):
                pts.append(p.copy())
                rad.append((0.009 if trimmed else 0.016) * (1 - k / segs) + 0.003)
                dirv = norm(dirv + Vector((rng.uniform(-0.2, 0.2), rng.uniform(-0.2, 0.2), -0.05)))
                p = p + dirv * ln / segs
            vm.tube(pts, rad, 3, "veg_bark", wind_fn=lambda q, H=H: min(1.0, max(0.0, (q.z - H * 0.8) / 1.2)))
            nl = (5 if lod == 0 else 2) if trimmed else (7 if lod == 0 else 3)
            for k in range(nl):
                tt = 0.35 + 0.65 * k / max(1, nl - 1)
                pi = pts[min(segs, int(tt * segs))]
                cn = norm(Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.2, 1))))
                s = (0.17 if lod == 0 else 0.3) * rng.uniform(0.8, 1.3)
                vm.card(pi + cn * 0.03, cn, Z, s, s, LEAF_CELLS[LEAF_HEDGE], "veg_leaf", norm(cn * 0.5 + Z * 0.5),
                        min(1.0, 0.5 + tt * 0.5), rng.random(), 0.9, roll=rng.uniform(0, 6.28))
    return vm


def _keep_gappy(x, z, H):
    v = 0.5 + 0.5 * (0.5 * math.sin(2.9 * x + 1.1) * math.sin(3.7 * z + 0.4) + 0.3 * math.sin(7.3 * x + 2 * z) + 0.2 * math.sin(11 * x - 5 * z))
    return v > 0.40 + 0.15 * max(0.0, 1.0 - z / H)


def _fix_core_normals(vm):
    """Per-loop normals for the core: smooth by averaging adjacent face normals via shared verts."""
    acc = {}
    fn = []
    for f in vm.faces:
        P = [Vector(vm.verts[k]) for k in f]
        n = Vector()
        for a in range(1, len(P) - 1):
            n += (P[a] - P[0]).cross(P[a + 1] - P[0])
        fn.append(n.normalized() if n.length > 1e-12 else Vector((0, 0, 1)))
    for fi, f in enumerate(vm.faces):
        if vm.slots[vm.fmat[fi]] in ("veg_core", "veg_canopy_far") and len(f) == 4:
            for k in f:
                acc[k] = acc.get(k, Vector()) + fn[fi]
    loop = 0
    for fi, f in enumerate(vm.faces):
        for k in f:
            if vm.nrm[loop] is None:
                if len(f) == 4 and k in acc:
                    vm.nrm[loop] = tuple(norm(acc[k]))
                else:
                    vm.nrm[loop] = tuple(fn[fi])
            loop += 1


def _shade(p, off, rng, trimmed):
    """Per-card shade hint (vertex colour B): deeper cards darker, low-frequency patches, random per card."""
    patch = 0.5 + 0.5 * math.sin(1.9 * p.x + 0.7) * math.sin(2.6 * p.z + 1.3) + 0.25 * math.sin(5.1 * p.x + 3.1 * p.y)
    depth = min(1.0, off / (0.04 if trimmed else 0.10))
    return max(0.2, min(1.0, (0.45 + 0.3 * depth) * (0.6 + 0.55 * patch) + rng.uniform(-0.12, 0.2)))
