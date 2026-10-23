"""comp.py out.png label1=img1 label2=img2 [...]   side-by-side composite, panels scaled to a common height (labelled)."""
import sys
from PIL import Image, ImageDraw
out = sys.argv[1]
panels = []
for a in sys.argv[2:]:
    label, path = a.split('=', 1)
    panels.append((label, Image.open(path).convert('RGB')))
H = min(p.size[1] for _, p in panels)
H = max(H, 560)
ims = []
for label, im in panels:
    w = round(im.size[0] * H / im.size[1])
    im = im.resize((w, H), Image.LANCZOS)
    ims.append((label, im))
W = sum(im.size[0] for _, im in ims) + 8 * (len(ims) - 1)
canvas = Image.new('RGB', (W, H + 22), (20, 20, 20))
x = 0
d = ImageDraw.Draw(canvas)
for label, im in ims:
    canvas.paste(im, (x, 22))
    d.text((x + 4, 5), label, fill=(255, 255, 0))
    x += im.size[0] + 8
canvas.save(out)
print(out, canvas.size)
