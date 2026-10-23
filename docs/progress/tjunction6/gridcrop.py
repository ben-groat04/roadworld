"""gridcrop.py <image> x0 y0 x1 y1 zoom out.png [overlay.json]   crop with a labelled pixel grid (every 10 px, bold + label every 50), for reading kerb trace points by eye.
overlay.json (optional): {"name": [[x,y],...], ...} polylines in the source image's pixel frame, drawn in yellow."""
import sys, json
from PIL import Image, ImageDraw
src, x0, y0, x1, y1, z, out = sys.argv[1], *map(int, sys.argv[2:6]), float(sys.argv[6]), sys.argv[7]
im = Image.open(src).convert('RGB').crop((x0, y0, x1, y1)); im = im.resize((int((x1-x0)*z), int((y1-y0)*z)), Image.LANCZOS)
d = ImageDraw.Draw(im, 'RGBA')
for x in range((x0 // 10) * 10, x1 + 1, 10):
    X = (x - x0) * z; big = x % 50 == 0
    d.line([(X, 0), (X, im.size[1])], fill=(255, 255, 0, 110 if big else 38), width=1)
    if big: d.text((X + 2, 2), str(x), fill=(255, 255, 0, 255))
for y in range((y0 // 10) * 10, y1 + 1, 10):
    Y = (y - y0) * z; big = y % 50 == 0
    d.line([(0, Y), (im.size[0], Y)], fill=(255, 255, 0, 110 if big else 38), width=1)
    if big: d.text((2, Y + 2), str(y), fill=(255, 255, 0, 255))
if len(sys.argv) > 8:
    for k, pts in json.load(open(sys.argv[8])).items():
        P = [((x - x0) * z, (y - y0) * z) for x, y in pts]
        d.line(P, fill=(255, 40, 255, 255), width=2)
        for p in P: d.ellipse([p[0]-3, p[1]-3, p[0]+3, p[1]+3], outline=(255, 40, 255, 255))
im.save(out)
