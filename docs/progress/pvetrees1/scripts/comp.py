import sys
from PIL import Image, ImageDraw
def comp(render, photo, out, label_r="render", label_p="photo", h=800):
    a=Image.open(render).convert("RGB"); b=Image.open(photo).convert("RGB")
    a=a.resize((int(a.width*h/a.height),h)); b=b.resize((int(b.width*h/b.height),h))
    c=Image.new("RGB",(a.width+b.width+10,h+30),(20,20,20)); c.paste(a,(0,30)); c.paste(b,(a.width+10,30))
    d=ImageDraw.Draw(c); d.text((6,8),label_r,fill=(255,255,255)); d.text((a.width+16,8),label_p,fill=(255,255,255))
    c.save(out,quality=88)
if __name__=="__main__":
    comp(*sys.argv[1:5], *(sys.argv[5:7]))
