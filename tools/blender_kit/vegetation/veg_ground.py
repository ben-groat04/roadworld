"""Grass / ground cover, shrubs, and the low-poly canopy blocks (round 2). Cards use the grass atlas (veg_grass) or leaf atlas.
New in round 2: plant-strip clumps (seed-head grass, umbellifer, nettle), grit-decal road-edge strip, envelope blobs for far LODs
(a noisy star-shaped surface fitted to the LOD0 foliage lumps so LOD2 silhouettes match LOD0), noisy canopy blocks."""
import math, random, zlib
from mathutils import Vector
from veg_common import *

GRASS_VARIANTS = 4
PLANT_VARIANTS = 3
STRIP_VARIANTS = 3
SHRUB_SIZES = {"shrub_scrub": (1.3, 2.0, 2.8), "shrub_gorse": (0.9, 1.3, 1.7)}


def _yaw_dir(a):
    return Vector((math.cos(a), math.sin(a), 0))


def build_grass(kind, variant_idx, lod):
    rng = random.Random(zlib.crc32(kind.encode()) % 100000 + 17 * variant_idx + 3)
    vm = VMesh("grass")
    s = 0.6 + 0.7 * rng.random() if lod == 0 else 1.0
    if kind == "grass_mown_clump":
        n, h, w, rows, bend, rad, rect = (12, 0.11 * s, 0.10, 2, 0.35, 0.07, crop(GRASS_CELLS[G_MOWN], 1.0, 0.46))
    elif kind == "grass_rough_tuft":
        n, h, w, rows, bend, rad, rect = (13, 0.38 * s, 0.2, 3, 0.4, 0.09, GRASS_CELLS[G_ROUGH if variant_idx % 2 == 0 else G_DRY])
    elif kind == "grass_tussock":
        n, h, w, rows, bend, rad, rect = (15, 0.85 * s, 0.4, 3, 0.55, 0.14, GRASS_CELLS[G_TUSSOCK if variant_idx % 2 == 0 else G_DRY])
    elif kind == "weed_creep":
        n, h, w, rows, bend, rad, rect = (6, 0.12 * s, 0.16, 2, 0.45, 0.05, crop(GRASS_CELLS[G_WEED], 1.0, 0.5))
    elif kind == "bracken_patch":
        n, h, w, rows, bend, rad, rect = (9, 0.95 * s, 0.5, 4, 0.55, 0.22, GRASS_CELLS[G_BRACKEN])
    elif kind in ("grass_seedhead_clump", "verge_umbellifer_clump", "verge_nettle_clump"):
        idx = {"grass_seedhead_clump": PLANT_SEED, "verge_umbellifer_clump": PLANT_UMBEL, "verge_nettle_clump": PLANT_NETTLE}[kind]
        h0 = {"grass_seedhead_clump": 0.75, "verge_umbellifer_clump": 0.95, "verge_nettle_clump": 0.7}[kind]
        n = {"grass_seedhead_clump": 8, "verge_umbellifer_clump": 6, "verge_nettle_clump": 7}[kind]
        if lod == 1:
            n = max(3, n // 2)
        elif lod == 2:
            n = 2
        for i in range(n):
            a = 2 * math.pi * (i + rng.uniform(-0.3, 0.3)) / n + variant_idx
            out = _yaw_dir(a)
            base = out * rng.uniform(0.0, 0.16)
            hh = h0 * rng.uniform(0.7, 1.2)
            ww = hh / 6.0 * (1.2 if lod else 1.0) * 1.15
            up = norm(Z + out * rng.uniform(0.0, 0.15))
            r_axis = norm(up.cross(out))
            vm.blade_card(base, up, r_axis, ww, hh, 3 if lod == 0 else 1, rng.uniform(0.05, 0.2), plant_rect(idx), "veg_grass", rng.random(), out,
                          taper=1.0)
        return vm
    else:
        raise ValueError(kind)
    if lod == 1:
        n = max(3, n // 2)
        rows = max(1, rows - 1) if kind != "weed_creep" else 1
        w *= 1.35
    elif lod == 2:
        n, rows = 2, 1
    for i in range(n):
        a = 2 * math.pi * (i + rng.uniform(-0.3, 0.3)) / n if lod == 0 else math.pi * i / n * 2
        out = _yaw_dir(a)
        base = out * rng.uniform(0, rad) if lod == 0 else Vector((0, 0, 0))
        up = norm(Z + out * rng.uniform(0.05, 0.25))
        hh = h * rng.uniform(0.8, 1.15)
        r_axis = norm(up.cross(out))
        vm.blade_card(base, up, r_axis, w * rng.uniform(0.85, 1.15), hh, rows, bend * rng.uniform(0.6, 1.1), rect, "veg_grass",
                      rng.random(), out)
    return vm


def build_edge_strip(variant_idx, lod):
    """1 m long road-edge strip: a ragged grit/soil decal (cell 6) laid on the ground plus sparse small blade clumps and the
    odd tiny weed. +Y toward the carriageway: the ragged edge is at +Y (over the asphalt), grass side at -Y. Pivot on the edge line."""
    rng = random.Random(900 + variant_idx)
    vm = VMesh("strip")
    nx = 8 if lod == 0 else 3
    ny = 3 if lod == 0 else 1
    w0, w1 = -0.30, 0.18
    ids = []
    rect = GRASS_CELLS[G_CREEP]
    u0, v0, u1, v1 = rect
    for i in range(nx + 1):
        x = -0.5 + i / nx
        row = []
        for j in range(ny + 1):
            t = j / ny
            y = w0 + (w1 - w0) * t
            if j == ny:
                y = 0.04 + 0.14 * (0.5 + 0.5 * math.sin(2 * math.pi * (x + 0.5) * 3 + variant_idx)) * (0.6 + 0.4 * math.sin(2 * math.pi * (x + 0.5) * 5 + 2 * variant_idx))
            row.append(vm.vert((x, y, 0.006 + 0.01 * t)))
        ids.append(row)
    for i in range(nx):
        for j in range(ny):
            f = [ids[i][j], ids[i + 1][j], ids[i + 1][j + 1], ids[i][j + 1]]
            uv = []
            for k in f:
                x, y, z = vm.verts[k]
                uv.append((u0 + (u1 - u0) * (x + 0.5) * 0.98 + 0.01 * (u1 - u0), v0 + (v1 - v0) * (y - w0) / (w1 - w0)))
            vm.face(f, "veg_grass", uv, [(0, 0, 1)] * 4, [(0.0, 0, 0.8)] * 4)
    nt_ = rng.choice([0, 1, 2, 2, 3, 5]) if lod == 0 else rng.choice([0, 1, 2])
    cx0 = rng.uniform(-0.35, 0.35)
    for i in range(nt_):
        x = max(-0.5, min(0.5, cx0 + rng.uniform(-0.18, 0.18)))
        y = rng.uniform(-0.22, 0.0)
        a = rng.uniform(0, math.pi)
        out = _yaw_dir(a)
        right = Vector((-out.y, out.x, 0))
        weed = rng.random() < 0.12
        rect2 = crop(GRASS_CELLS[G_WEED], 1.0, 0.5) if weed else crop(GRASS_CELLS[G_MOWN], 1.0, 0.46)
        vm.blade_card((x, y, 0.0), Z, norm(Z.cross(out)), 0.09 if weed else 0.11, 0.07 if weed else rng.uniform(0.07, 0.14), 2 if lod == 0 else 1,
                      0.35, rect2, "veg_grass", rng.random(), out)
        if lod == 0:
            vm.blade_card((x, y, 0.0), Z, norm(Z.cross(right)), 0.09 if weed else 0.11, 0.07 if weed else 0.1, 2, 0.35, rect2,
                          "veg_grass", rng.random(), right)
    return vm


# ---- noise / envelope helpers --------------------------------------------------------------------------------------
def make_fbm(rng, f0, octs=3):
    """Cheap 3D fractal noise (sum of random-direction sines), returns f(Vector) in about [-1, 1]."""
    terms = []
    for o in range(octs):
        f = f0 * 2 ** o
        for _ in range(3):
            d = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))
            d = d.normalized() if d.length > 1e-6 else Vector((1, 0, 0))
            terms.append((d * f * 2 * math.pi, rng.uniform(0, 6.283), 1.0 / 2 ** o))
    tot = sum(a for _, _, a in terms)

    def fn(p):
        return max(-1.0, min(1.0, 1.7 * sum(a * math.sin(k.dot(p) + ph) for k, ph, a in terms) / tot))
    return fn


def _ray_exit(o, d, lumps):
    """Largest far-exit distance of the ray o + t d over a list of (centre, radius) spheres; 0 if none is hit."""
    best = 0.0
    for (c, rho) in lumps:
        oc = c - o
        b = d.dot(oc)
        disc = rho * rho - (oc.length_squared - b * b)
        if disc >= 0:
            t = b + math.sqrt(disc)
            if t > best:
                best = t
    return best


def envelope_blob(vm, centre, lumps, mat, rng, nu=14, nv=8, noise=0.08, min_r=0.2, fbm=None, shade=0.7, shade_var=0.25, flatten_bottom=0.0, floor_z=0.05):
    """Star-shaped surface around `centre` fitted to the union of sphere lumps (the LOD0 foliage), with noise lumps. Vertex colour B
    gives a top-lit mottled shade. Returns nothing (adds to vm)."""
    centre = Vector(centre)
    rings = []
    grid = []
    for iv in range(1, nv):
        phi = math.pi * iv / nv
        row = []
        for iu in range(nu):
            th = 2 * math.pi * iu / nu
            d = Vector((math.sin(phi) * math.cos(th), math.sin(phi) * math.sin(th), math.cos(phi)))
            row.append(max(_ray_exit(centre, d, lumps), min_r))
        grid.append(row)
    # one smoothing pass (neighbours in u and v) so single spikes do not read as spikes
    sm = []
    for iv, row in enumerate(grid):
        r2 = []
        for iu in range(nu):
            a = row[(iu - 1) % nu] + row[(iu + 1) % nu] + 2 * row[iu]
            if 0 < iv < len(grid) - 1:
                a += grid[iv - 1][iu] + grid[iv + 1][iu]
                r2.append(a / 6)
            else:
                r2.append(a / 4)
        sm.append(r2)
    top_r = max(_ray_exit(centre, Vector((0, 0, 1)), lumps), min_r)
    bot_r = max(_ray_exit(centre, Vector((0, 0, -1)), lumps), min_r)
    ids = []

    def vcol(p, r_dir):
        n = (p - centre).normalized() if (p - centre).length > 1e-6 else Z
        f = fbm(p) if fbm else 0.0
        return (1.0, 0.0, max(0.15, min(1.0, shade + 0.28 * n.z + shade_var * f)))
    pt_top = centre + Vector((0, 0, top_r * (1 + noise * (fbm(centre + Vector((0, 0, top_r))) if fbm else 0))))
    top = vm.vert(pt_top)
    cols_v = {top: vcol(pt_top, 0)}
    for iv in range(1, nv):
        phi = math.pi * iv / nv
        row_ids = []
        for iu in range(nu):
            th = 2 * math.pi * iu / nu
            d = Vector((math.sin(phi) * math.cos(th), math.sin(phi) * math.sin(th), math.cos(phi)))
            r = sm[iv - 1][iu]
            if fbm:
                r *= 1 + noise * fbm(centre + d * r)
            if d.z < 0 and flatten_bottom:
                r *= 1 - flatten_bottom * (-d.z)
            p = centre + d * r
            p.z = max(p.z, floor_z)
            k = vm.vert(p)
            cols_v[k] = vcol(p, r)
            row_ids.append(k)
        ids.append(row_ids)
    pt_bot = centre + Vector((0, 0, -bot_r * (1 + noise * (fbm(centre - Vector((0, 0, bot_r))) if fbm else 0))))
    pt_bot.z = max(pt_bot.z, floor_z)
    bot = vm.vert(pt_bot)
    cols_v[bot] = vcol(pt_bot, 0)

    def F(idx):
        vm.face(idx, mat, [(0, 0)] * len(idx), [None] * len(idx), [cols_v[k] for k in idx])
    for iu in range(nu):
        F([top, ids[0][iu], ids[0][(iu + 1) % nu]])
    for iv in range(len(ids) - 1):
        for iu in range(nu):
            a, b = ids[iv][iu], ids[iv][(iu + 1) % nu]
            c, d = ids[iv + 1][(iu + 1) % nu], ids[iv + 1][iu]
            F([a, d, c, b])
    for iu in range(nu):
        F([bot, ids[-1][iu], ids[-1][(iu + 1) % nu]])


# ---- shrubs ------------------------------------------------------------------------------------------------------
def _stem(vm, rng, base, direction, length, r0, segs, sides, wind_h, curl=0.12, droop=0.0):
    pts, rad = [Vector(base)], [r0]
    d = norm(direction)
    p = Vector(base)
    for k in range(segs):
        d = norm(d + Vector((rng.uniform(-curl, curl), rng.uniform(-curl, curl), rng.uniform(-curl, curl) - droop)))
        p = p + d * length / segs
        pts.append(p.copy())
        rad.append(max(0.004, r0 * (1 - (k + 1) / segs * 0.8)))
    vm.tube(pts, rad, sides, "veg_bark", wind_fn=lambda q: min(1.0, q.z / wind_h) * 0.5)
    return pts, d


def build_shrub(kind, variant_idx, lod):
    seed = (31 if kind == "shrub_scrub" else 57) + variant_idx * 13
    rng = random.Random(seed)
    size = SHRUB_SIZES[kind][variant_idx]
    vm = VMesh("shrub")
    gorse = kind == "shrub_gorse"
    centre = Vector((0, 0, size * (0.45 if not gorse else 0.4)))
    ex = Vector((1.15, 1.15, 1.0)) if not gorse else Vector((1.35, 1.35, 0.9))
    svm = vm if lod == 0 else VMesh("scratch")  # same stems for all LODs so silhouettes match; geometry only kept at LOD0
    nstem = (9 if not gorse else 14) + variant_idx * 2
    tips = []
    for i in range(nstem):
        a = 2 * math.pi * (i + rng.uniform(-0.3, 0.3)) / nstem
        incl = rng.uniform(0.3, 0.9) if not gorse else rng.uniform(0.15, 0.75)
        d = Vector((math.cos(a) * math.sin(incl), math.sin(a) * math.sin(incl), math.cos(incl)))
        ln = size * rng.uniform(0.45, 0.75)
        base = Vector((math.cos(a), math.sin(a), 0)) * rng.uniform(0, 0.08 * size)
        pts, d_end = _stem(svm, rng, base, d, ln, 0.012 * size ** 0.6 + 0.008, 3, 3 if size < 2 else 4, size, droop=0.06 if not gorse else 0)
        tips.append((pts[-1], d))
        for k in range(2):
            j = rng.randint(1, len(pts) - 1)
            bd = norm(d + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.3, 0.6))))
            bp, bde = _stem(svm, rng, pts[j], bd, ln * rng.uniform(0.3, 0.5), 0.006, 2, 3, size)
            tips.append((bp[-1], bde))
    csz = (0.30 * size ** 0.75) if not gorse else (0.2 * size ** 0.6)
    if lod == 2:
        lumps = [(tp, csz * 0.95) for (tp, d) in tips] + [(Vector((0, 0, size * 0.3)), size * 0.24 * (1.1 if not gorse else 1.3))]
        fb = make_fbm(rng, 3.0 / size, 3)
        envelope_blob(vm, centre, lumps, "veg_canopy_far", rng, nu=14, nv=8, noise=0.2, min_r=size * 0.25, fbm=fb, shade=0.62, shade_var=0.4, flatten_bottom=0.0)
        _blob_normals(vm)
        return vm
    rect = LEAF_CELLS[LEAF_GORSE] if gorse else LEAF_CELLS[LEAF_BROAD]
    rect_b = LEAF_CELLS[LEAF_GORSE] if gorse else LEAF_CELLS[LEAF_HEDGE]
    ncl = {0: 10 if not gorse else 16, 1: 6 if not gorse else 8}[lod]
    cs = csz * (1.0 if lod == 0 else 1.5)
    for (tp, d) in tips:
        for k in range(ncl):
            off = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.6, 1.0))) * cs * 0.4
            c = tp + off - d * cs * 0.15
            out = norm((c - centre).normalized() * 0.8 + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1))) * 0.7)
            shade = norm((c - centre).normalized() * 0.75 + Z * 0.25)
            ao = max(0.45, min(1.0, 0.3 + 0.9 * ((c - centre).length / (size * 0.7))))
            vm.card(c, out, Z, cs * rng.uniform(0.75, 1.25), cs * rng.uniform(0.75, 1.25), rect if (gorse or rng.random() < 0.35) else rect_b,
                    "veg_leaf", shade, min(1.0, c.z / size), rng.random(), ao, roll=rng.uniform(0, 6.28), flip_u=rng.random() < 0.5)
    _blob_normals(vm)
    return vm


# ---- low poly blobs (sapling LOD2 etc.) -----------------------------------------------------------------------------
_ICO = None


def _ico():
    global _ICO
    if _ICO is None:
        t = (1 + 5 ** 0.5) / 2
        v = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t), (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
        v = [tuple(Vector(p).normalized()) for p in v]
        f = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
             (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
        _ICO = (v, f)
    return _ICO


def blob(vm, centre, radii, mat, rng, jitter=0.15, subdiv=0, colour_var=0.15):
    v, f = _ico()
    if subdiv:
        nv, nf, cache = list(v), [], {}

        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in cache:
                nv.append(tuple((Vector(nv[a]) + Vector(nv[b])).normalized()))
                cache[k] = len(nv) - 1
            return cache[k]
        for (a, b, c) in f:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        v, f = nv, nf
    jit = [1 + rng.uniform(-jitter, jitter) for _ in v]
    ids = [vm.vert(Vector(centre) + Vector((p[0] * radii.x, p[1] * radii.y, p[2] * radii.z)) * jit[i]) for i, p in enumerate(v)]
    shade = 0.75 + rng.uniform(-colour_var, colour_var)
    for (a, b, c) in f:
        vm.face([ids[a], ids[b], ids[c]], mat, [(0, 0), (1, 0), (0, 1)], [None] * 3, [(1.0, 0, shade)] * 3)


def _blob_normals(vm):
    """Fill missing per-loop normals with the smooth normal (face normals averaged per vertex)."""
    acc = {}
    fn = []
    for f in vm.faces:
        P = [Vector(vm.verts[k]) for k in f]
        n = Vector()
        for a in range(1, len(P) - 1):
            n += (P[a] - P[0]).cross(P[a + 1] - P[0])
        fn.append(n.normalized() if n.length > 1e-12 else Vector((0, 0, 1)))
    for fi, f in enumerate(vm.faces):
        for k in f:
            acc[k] = acc.get(k, Vector()) + fn[fi]
    loop = 0
    for fi, f in enumerate(vm.faces):
        for k in f:
            if vm.nrm[loop] is None:
                vm.nrm[loop] = tuple(norm(acc[k]))
            loop += 1


def build_canopy_block(variant_idx, lod):
    """Lumpy woodland canopy volume, 20-28 m long, 12-15 m tall; pivot ground centre. Round 2: 1-3 m noise bumps (fbm at three
    scales, LOD1 keeps only the large two), uneven top edge, noisy perimeter, per-vertex mottling in vertex colour B."""
    rng = random.Random(700 + variant_idx)
    vm = VMesh("canopy")
    L = (24.0, 20.0, 28.0)[variant_idx]
    Wd = (16.0, 18.0, 14.0)[variant_idx]
    H0 = (11.0, 13.0, 12.0)[variant_idx]
    nx, ny = (30, 18) if lod == 0 else (10, 6)
    big = make_fbm(rng, 0.06, 2)
    small = make_fbm(rng, 0.14, 2)
    mott = make_fbm(rng, 0.6, 3)
    ids = []
    pos = {}
    for i in range(nx + 1):
        for j in range(ny + 1):
            u, v = i / nx, j / ny
            x, y = (u - 0.5) * L, (v - 0.5) * Wd
            edge = min(u, 1 - u, v, 1 - v)
            p = Vector((x, y, 0))
            if 0 < i < nx and 0 < j < ny:  # noisy perimeter: pull the edge in unevenly
                x += big(p + Vector((0, 0, 3))) * 1.2
                y += big(p + Vector((0, 0, 9))) * 1.2
            k = min(1.0, max(0.0, edge - 0.02 * (1 + big(p + Vector((0, 0, 17))))) / 0.2)
            z = H0 * (0.3 + 0.7 * math.sqrt(k)) * (1 + 0.2 * big(p) + (0.2 * small(p) if lod == 0 else 0.1 * small(p))) if edge > 0 else 0.0
            pos[(i, j)] = [x, y, max(z, 0.4) if edge > 0 else 0.0]
    for _pass in range(2):  # smooth the heightfield (interior only) so lumps are rounded, not creased
        nz = {}
        for i in range(1, nx):
            for j in range(1, ny):
                nz[(i, j)] = (pos[(i, j)][2] * 2 + pos[(i - 1, j)][2] + pos[(i + 1, j)][2] + pos[(i, j - 1)][2] + pos[(i, j + 1)][2]) / 6
        for k2, z2 in nz.items():
            pos[k2][2] = z2
    for i in range(nx + 1):
        ids.append([vm.vert(tuple(pos[(i, j)])) for j in range(ny + 1)])

    def vcol(k):
        p = Vector(vm.verts[k])
        return (1.0, 0.0, max(0.15, min(1.0, 0.5 + 0.6 * mott(p) + 0.25 * (p.z / H0 - 0.5))))
    for i in range(nx):
        for j in range(ny):
            q = [ids[i][j], ids[i + 1][j], ids[i + 1][j + 1], ids[i][j + 1]]
            vm.face(q, "veg_canopy_far", [(0, 0)] * 4, [None] * 4, [vcol(k) for k in q])
    ring = []
    for i in range(nx):
        ring.append(ids[i][0])
    for j in range(ny):
        ring.append(ids[nx][j])
    for i in range(nx, 0, -1):
        ring.append(ids[i][ny])
    for j in range(ny, 0, -1):
        ring.append(ids[0][j])
    mid, grd = [], []
    for k in ring:
        pa = Vector(vm.verts[k])
        ox, oy = pa.x / (L / 2), pa.y / (Wd / 2)
        ol = max(1e-3, math.hypot(ox, oy))
        ox, oy = ox / ol, oy / ol
        off = 1.4 + 1.8 * (0.5 + 0.5 * mott(pa + Vector((0, 0, 5))))
        mid.append(vm.vert((pa.x + ox * off, pa.y + oy * off, pa.z * 0.5)))
        grd.append(vm.vert((pa.x + ox * off * 0.5, pa.y + oy * off * 0.5, 0.0)))
    for a in range(len(ring)):
        b = (a + 1) % len(ring)
        vm.face([ring[a], mid[a], mid[b], ring[b]], "veg_canopy_far", [(0, 0)] * 4, [None] * 4, [vcol(k) for k in (ring[a], mid[a], mid[b], ring[b])])
        vm.face([mid[a], grd[a], grd[b], mid[b]], "veg_canopy_far", [(0, 0)] * 4, [None] * 4, [(0.6, 0, 0.35)] * 4)
    _blob_normals(vm)
    return vm


def _fix_all_normals(vm):
    _blob_normals(vm)
