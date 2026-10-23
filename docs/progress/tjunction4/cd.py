import sys, subprocess, re, json
# cd.py case name=start:step ... [--sweeps N]   coordinate descent on window IoU
PY = 'C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe'
name = sys.argv[1]; params = {}; sweeps = 3
for a in sys.argv[2:]:
    if a.startswith('--sweeps'): sweeps = int(a.split('=')[1]); continue
    k, v = a.split('='); st, sp = v.split(':'); params[k] = [float(st), float(sp)]
def ev(p):
    ov = [f'{k}={v}' for k, v in p.items()] + ['tag="c"']
    o = subprocess.run([PY, 'go.py', name] + ov, capture_output=True, text=True).stdout
    m = re.search(r'window\(r=\d+ px\) ([0-9.]+)', o); return float(m.group(1)) if m else -1
cur = {k: v[0] for k, v in params.items()}; best = ev(cur); print('start', best, cur, flush=True)
step = {k: v[1] for k, v in params.items()}
for sw in range(sweeps):
    for k in cur:
        for sgn in (1, -1):
            while True:
                t = dict(cur); t[k] = round(cur[k]+sgn*step[k], 3)
                if k in ('rf', 'rb') and t[k] < 2: break
                s = ev(t)
                if s > best + 1e-4: best, cur = s, t; print(' ', k, cur[k], round(best, 4), flush=True)
                else: break
    step = {k: v/2 for k, v in step.items()}
print('FINAL', best, json.dumps(cur))
