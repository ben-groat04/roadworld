"""rendgrid.py <photo> <mask.png> x0 y0 x1 y1 zoom out.png   enhanced photo crop with a labelled grid (every 10 px, label every 50) and the outline of the render's asphalt mask in cyan,
for reading where the photo's edge lies against the render (photo pixel frame, 8 px = 1 m)."""
import sys
from PIL import Image, ImageOps, ImageDraw
src, mk, x0, y0, x1, y1, z, out = sys.argv[1], sys.argv[2], *map(int, sys.argv[3:7]), float(sys.argv[7]), sys.argv[8]
im = Image.open(src).convert('RGB').crop((x0, y0, x1, y1)); im = ImageOps.autocontrast(im, cutoff=1).point(lambda v: int(255 * ((v / 255) ** 0.6)))
im = im.resize((int((x1 - x0) * z), int((y1 - y0) * z)), Image.LANCZOS)
M = Image.open(mk).convert('L'); d = ImageDraw.Draw(im, 'RGBA'); W, H = M.size; px = M.load()
for y in range(max(1, y0), min(H - 1, y1)):
    for x in range(max(1, x0), min(W - 1, x1)):
        if px[x, y] > 127 and (px[x - 1, y] < 128 or px[x + 1, y] < 128 or px[x, y - 1] < 128 or px[x, y + 1] < 128):
            X, Y = (x - x0 + 0.5) * z, (y - y0 + 0.5) * z; d.ellipse([X - 1.2, Y - 1.2, X + 1.2, Y + 1.2], fill=(0, 255, 255, 255))
for x in range((x0 // 10) * 10, x1 + 1, 10):
    X = (x - x0) * z; big = x % 50 == 0
    d.line([(X, 0), (X, im.size[1])], fill=(255, 255, 0, 110 if big else 40), width=1)
    if big: d.text((X + 2, 2), str(x), fill=(255, 255, 0, 255))
for y in range((y0 // 10) * 10, y1 + 1, 10):
    Y = (y - y0) * z; big = y % 50 == 0
    d.line([(0, Y), (im.size[0], Y)], fill=(255, 255, 0, 110 if big else 40), width=1)
    if big: d.text((2, Y + 2), str(y), fill=(255, 255, 0, 255))
im.save(out)
