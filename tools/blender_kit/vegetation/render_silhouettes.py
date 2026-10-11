"""Silhouette overlay proof for LODs: renders LOD0/1/2 of selected assets from the same orthographic camera (transparent film) and
writes sheet_lod_silhouettes.png (R = LOD0, G = LOD1, B = LOD2; white = all agree) and silhouette_iou.json (IoU of the morphologically
closed LOD1 / LOD2 masks against LOD0). Imports the exported FBX only.

    blender --background --factory-startup --python tools/blender_kit/vegetation/render_silhouettes.py -- [--out DIR]
"""
import sys, os, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from veg_common import *
import veg_render as R

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(args[args.index("--out") + 1]) if "--out" in args else os.path.join(REPO, "docs", "progress", "2026-10-11-vegetation-kit-r2")
MAN = json.load(open(os.path.join(MESH_DIR, "vegetation_manifest.json")))
ASSETS = {(a["type_id"], a["variant"]): a for a in MAN["assets"]}
ITEMS = [("hedge_trimmed", "V01", "front"), ("hedge_trimmed", "V01", "end"), ("hedge_overgrown", "V01", "front"), ("hedge_overgrown", "V01", "end"),
         ("tree_broadleaf_round", "M0", "front"), ("tree_broadleaf_round", "L0", "front"), ("tree_broadleaf_open", "L0", "front"),
         ("tree_broadleaf_open", "M0", "front"), ("tree_conifer_plantation", "V01", "front"), ("shrub_scrub", "V01", "front"),
         ("shrub_gorse", "V01", "front"), ("canopy_impostor_block", "V00", "front")]
TILE = 360
reset_scene()
sc = bpy.context.scene
cam = R.setup(TILE, TILE, 8, sun_elev=45, sun_az=35)
sc.render.film_transparent = True
cam.data.type = 'ORTHO'
masks = {}
res = {}
tiles = []
for (tid, var, view) in ITEMS:
    a = ASSETS[(tid, var)]
    dims = a["lods"][0]["dims_m"]
    ms = []
    for lod in range(3):
        for o in list(bpy.data.objects):
            if o.type == 'MESH':
                bpy.data.objects.remove(o)
        if lod >= len(a["lods"]):
            ms.append(None)
            continue
        ob = R.import_fbx(os.path.join(MESH_DIR, a["lods"][lod]["file"]))
        w = dims[1] if view == "end" else dims[0]
        h = dims[2]
        cam.data.ortho_scale = max(w, h) * 1.15
        if view == "front":
            cam.location = (0, -60, h / 2)
            cam.rotation_euler = (math.pi / 2, 0, 0)
        else:
            cam.location = (60, 0, h / 2)
            cam.rotation_euler = (math.pi / 2, 0, math.pi / 2)
        p = os.path.join(os.environ.get("TEMP", "."), "sil.png")
        R.render(p)
        im = bpy.data.images.load(p)
        px = np.array(im.pixels[:], np.float32).reshape(TILE, TILE, 4)
        bpy.data.images.remove(im)
        ms.append(px[..., 3] > 0.35)
    def close(m):
        k = 7
        f = m.astype(np.float32)
        pad = np.pad(f, k)
        acc = np.zeros_like(f)
        for dy in range(-k, k + 1, 2):
            for dx in range(-k, k + 1, 2):
                acc += pad[k + dy:k + dy + TILE, k + dx:k + dx + TILE]
        return acc / (((2 * k) // 2 + 1) ** 2) > 0.12
    c0 = close(ms[0])
    ious = []
    for lod in (1, 2):
        if ms[lod] is None:
            ious.append(None)
            continue
        cl = close(ms[lod])
        ious.append(round(float((c0 & cl).sum() / max(1, (c0 | cl).sum())), 3))
    res["%s_%s_%s" % (tid, var, view)] = {"iou_lod1": ious[0], "iou_lod2": ious[1]}
    img = np.zeros((TILE, TILE, 3), np.float32)
    for lod in range(3):
        if ms[lod] is not None:
            img[..., lod] = ms[lod]
    img[ms[2] is not None and False] = 0
    tiles.append(img)
cols = 4
rows = (len(tiles) + cols - 1) // cols
sheet = np.zeros((rows * TILE, cols * TILE, 4), np.float32)
sheet[..., 3] = 1
for i, t in enumerate(tiles):
    r, c = divmod(i, cols)
    rr = rows - 1 - r
    sheet[rr * TILE:(rr + 1) * TILE, c * TILE:(c + 1) * TILE, :3] = t
    sheet[rr * TILE:(rr + 1) * TILE, c * TILE:c * TILE + 1, :3] = 0.3
im = bpy.data.images.new("sil", cols * TILE, rows * TILE, alpha=True)
im.pixels.foreach_set(sheet.ravel())
im.filepath_raw = os.path.join(OUT, "sheet_lod_silhouettes.png")
im.file_format = 'PNG'
im.save()
json.dump(res, open(os.path.join(OUT, "silhouette_iou.json"), "w"), indent=1)
print("SIL", json.dumps(res))
