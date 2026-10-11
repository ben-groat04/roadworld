"""Calibrate the neutral daylight preview: renders an 18 percent grey horizontal card and prints the mean sRGB."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from veg_common import *
import veg_render as R
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ss = float(args[0]) if args else 1.5
ks = float(args[1]) if len(args) > 1 else 0.12
reset_scene()
cam = R.setup(200, 200, 16, sun_elev=45, sun_az=35, sun_strength=ss, sky_strength=ks)
g = R.flat_material("grey", (0.18, 0.18, 0.18), 1.0)
R.plane("card", -5, 5, -5, 5, 0, g)
R.look_at(cam, (0, 0, 8), (0, 0, 0), 40)
p = os.path.join(os.environ.get("TEMP", "."), "calib.png")
R.render(p)
im = bpy.data.images.load(p)
px = np.array(im.pixels[:], np.float32).reshape(-1, 4)[:, :3]
print("GREYCARD mean sRGB", [round(float(v) * 255) for v in px.mean(0)], "sun", ss, "sky", ks)
