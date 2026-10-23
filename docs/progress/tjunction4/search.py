import sys, subprocess, itertools, re, json
# search.py case key=[v1,v2,..] ...   e.g. search.py 77 rf=[3,5] rb=[8,12,16]
PY = 'C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe'
name = sys.argv[1]; axes = {}
for kv in sys.argv[2:]:
    k, v = kv.split('=', 1); axes[k] = json.loads(v)
res = []
for combo in itertools.product(*axes.values()):
    ov = [f'{k}={json.dumps(v)}' for k, v in zip(axes.keys(), combo)] + ['tag="s"']
    o = subprocess.run([PY, 'go.py', name] + ov, capture_output=True, text=True).stdout
    m = re.search(r'window\(r=\d+ px\) ([0-9.]+)', o)
    res.append((float(m.group(1)) if m else -1, combo)); print(res[-1], flush=True)
res.sort(reverse=True); print('BEST', res[:3])
