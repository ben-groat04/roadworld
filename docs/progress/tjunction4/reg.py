import sys, json, math, subprocess, re, os
# reg.py : registration check of every case: photo main-road axis (mask fit, far field) against the render camera's main axis
PY = 'C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe'
sp = json.load(open('spec.json'))
FM = 'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/fitmain.py'
for name in sys.argv[1:]:
    s = sp[name]; px, py, h = s['axis']; hr = math.radians(h); d = (math.cos(hr), -math.sin(hr))
    nx, ny = s['node']; t = (nx-px)*d[0]+(ny-py)*d[1]; t += s.get('ds', 0)*8
    dl = s.get('dl', 0)*8; n = (-d[1], d[0])
    node = (px+d[0]*t+n[0]*dl, py+d[1]*t+n[1]*dl); hh = h+s.get('dh', 0)
    photo = 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/'+s['photo']
    o = subprocess.run([PY, FM, photo, str(px), str(py), str(h), str(node[0]), str(node[1]), '28', '6'], capture_output=True, text=True).stdout
    m = re.search(r'IoU ([0-9.]+)\s+axis through \(([-0-9.]+),([-0-9.]+)\) heading ([-0-9.]+) width ([0-9.]+)', o)
    if not m: print(name, 'fit failed', o); continue
    iou, ax, ay, ah, w = [float(v) for v in m.groups()]
    # perpendicular distance from the photo-axis point to the render axis line (node, heading hh)
    hr2 = math.radians(hh); dd = (math.cos(hr2), -math.sin(hr2))
    perp = ((ax-node[0])*(-dd[1]) + (ay-node[1])*dd[0])/8.0
    dang = ((ah-hh+90) % 180)-90
    print(f'{name}: photo axis fit IoU {iou:.2f} width {w:.1f} m | render axis vs photo axis: lateral {perp:+.2f} m, heading {dang:+.2f} deg (render node ({node[0]:.0f},{node[1]:.0f}) px)')
