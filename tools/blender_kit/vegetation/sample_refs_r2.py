"""Round 2: sample mean sRGB (and a lit/shaded split by luminance) of vegetation patches in the round-2 reference photos.
Read only; writes ref_colours_r2.json next to this file. Run in Blender headless."""
import bpy, os, json
REF = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", "roadworld", "docs", "reference", "street"))
if not os.path.isdir(REF):
    REF = "C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street"
# (file, label, (x0,y0,x1,y1) in pixels of the file as downloaded/opened)
P = [
 ("66_veg-hedgerow-oak-chilbrook-4942847.jpg", "oak_crown_spring", (600, 300, 1000, 500)),
 ("66_veg-hedgerow-oak-chilbrook-4942847.jpg", "hedge_trimmed_right_lit", (1450, 830, 1800, 950)),
 ("66_veg-hedgerow-oak-chilbrook-4942847.jpg", "hedge_left_blackthorn", (250, 880, 520, 1020)),
 ("66_veg-hedgerow-oak-chilbrook-4942847.jpg", "verge_rough_green", (1000, 1050, 1300, 1150)),
 ("67_veg-hedgerow-oak-3966899.jpg", "oak_crown_summer", (500, 300, 900, 550)),
 ("67_veg-hedgerow-oak-3966899.jpg", "hedge_trimmed_left_lit", (50, 880, 500, 1000)),
 ("67_veg-hedgerow-oak-3966899.jpg", "hedge_overgrown_right", (1550, 600, 1900, 900)),
 ("68_veg-hedgerow-oak-crouch-lane-3052312.jpg", "oak_crown_dark_summer", (800, 250, 1000, 500)),
 ("68_veg-hedgerow-oak-crouch-lane-3052312.jpg", "hedge_overgrown_left", (50, 700, 500, 880)),
 ("68_veg-hedgerow-oak-crouch-lane-3052312.jpg", "verge_long_grass_shaded", (50, 1100, 500, 1350)),
 ("68_veg-hedgerow-oak-crouch-lane-3052312.jpg", "verge_long_grass_lit", (900, 1000, 1250, 1080)),
 ("59_veg-hawthorn-hedge-1467395.jpg", "hedge_overgrown_lane_left", (20, 100, 200, 330)),
 ("59_veg-hawthorn-hedge-1467395.jpg", "verge_dry_grass", (60, 360, 200, 440)),
 ("62_veg-flailed-hedge-torquay-8212171.jpg", "flailed_twig_mass", (900, 400, 1500, 800)),
 ("72_veg-roadside-gorse-2388166.jpg", "gorse_in_flower", (200, 300, 700, 700)),
 ("72_veg-roadside-gorse-2388166.jpg", "verge_tussock_grass", (800, 800, 950, 1100)),
 ("65_veg-cow-parsley-verge-4959749.jpg", "cow_parsley_flowerheads", (560, 200, 900, 480)),
 ("76_veg-mown-verges-rectory-4124176.jpg", "mown_verge_dry_left", (0, 800, 500, 1100)),
 ("76_veg-mown-verges-rectory-4124176.jpg", "hedge_dark_far", (1000, 480, 1500, 560)),
 ("75_veg-conifer-plantation-beaulieu-1717152.jpg", "scots_pine_crown", (100, 30, 330, 200)),
 ("35_rural-lane-hedges-sun-cloud.jpg", "hedge_trimmed_left_lit", (100, 850, 450, 1000)),
]
def lum(r, g, b):
    return 0.2126 * r + 0.7152 * g + 0.0722 * b
out, cache = {}, {}
for f, lab, (x0, y0, x1, y1) in P:
    if f not in cache:
        img = bpy.data.images.load(os.path.join(REF, f)); img.colorspace_settings.name = 'sRGB'
        cache[f] = (img, list(img.pixels))
    img, px = cache[f]; W, H = img.size
    s = W / (2000 if f.startswith(("35", "36")) else (1920 if W > 1500 else W))
    X0, X1, Y0, Y1 = int(x0 * s), int(min(x1 * s, W - 1)), int(y0 * s), int(min(y1 * s, H - 1))
    smp = []
    for y in range(Y0, Y1, 3):
        yy = H - 1 - y
        for x in range(X0, X1, 3):
            i = (yy * W + x) * 4
            smp.append((px[i], px[i + 1], px[i + 2]))
    if not smp:
        print("EMPTY", f, lab); continue
    smp.sort(key=lambda c: lum(*c))
    n = len(smp)
    def mean(a):
        return [round(sum(c[k] for c in a) / len(a) * 255) for k in range(3)]
    out[lab] = {"all": mean(smp), "darkest_25pct": mean(smp[:n // 4]), "brightest_25pct": mean(smp[-n // 4:]), "file": f[:2]}
    print(f[:2], lab, out[lab])
json.dump(out, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "ref_colours_r2.json"), "w"), indent=1)
