"""Side-by-side composites (reference photo | round-2 render | round-1 render) for COMPARE.md. Reads the private reference photos,
writes composites into <main>/docs/reference/_compare/veg-r2/ (private, never committed). Blender headless."""
import bpy, os, numpy as np
MAIN = "C:/Users/bgbg0/Documents/Programming/roadworld"
WT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
R2 = os.path.join(WT, "docs", "progress", "2026-10-11-vegetation-kit-r2")
R1 = os.path.join(WT, "docs", "progress", "2026-10-11-vegetation-kit")
OUT = os.path.join(MAIN, "docs", "reference", "_compare", "veg-r2")
os.makedirs(OUT, exist_ok=True)
CASES = [
 ("a_eye", "street/35_rural-lane-hedges-sun-cloud.jpg", "scene_a_rural_single_carriageway_eye.png"),
 ("a_closeup", "street/62_veg-flailed-hedge-torquay-8212171.jpg", "scene_a_rural_single_carriageway_closeup.png"),
 ("a_elevated", "aerial/21_sixhills_lane_hedged_fields.jpg", "scene_a_rural_single_carriageway_elevated.png"),
 ("b_eye", "street/31_dual-central-reservation-grass-barrier.jpg", "scene_b_dual_carriageway_edge_eye.png"),
 ("b_elevated", "street/82_veg-plantation-dalairn-227163.jpg", "scene_b_dual_carriageway_edge_elevated.png"),
 ("c_eye", "street/28_junction-roundabout-splitter-island-elevated.jpg", "scene_c_roundabout_island_eye.png"),
 ("c_elevated", "street/28_junction-roundabout-splitter-island-elevated.jpg", "scene_c_roundabout_island_elevated.png"),
]
W, H = 560, 380
def load(p):
    im = bpy.data.images.load(p)
    im.scale(W, H)
    a = np.array(im.pixels[:], np.float32).reshape(H, W, 4)
    bpy.data.images.remove(im)
    return a
for name, ref, rend in CASES:
    panels = [load(os.path.join(MAIN, "docs", "reference", ref)), load(os.path.join(R2, rend)), load(os.path.join(R1, rend))]
    out = np.concatenate(panels, axis=1)
    out[..., 3] = 1
    im = bpy.data.images.new("c", W * 3, H, alpha=True)
    im.pixels.foreach_set(out.ravel())
    im.filepath_raw = os.path.join(OUT, name + ".png")
    im.file_format = 'PNG'
    im.save()
    print("wrote", name)
