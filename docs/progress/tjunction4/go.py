import sys, json, subprocess, math, os
# go.py case [overrides key=val ...]  : project node onto photo axis, run gen/export/render, run ov.py
name = sys.argv[1]; spec = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spec.json')))[name]
for kv in sys.argv[2:]:
    k, v = kv.split('='); spec[k] = json.loads(v) if (v[0] in '[{-0123456789' or v in ('null','true','false')) else v
px, py, h = spec['axis']; hr = math.radians(h); d = (math.cos(hr), -math.sin(hr))
nx, ny = spec['node']; s = (nx-px)*d[0]+(ny-py)*d[1]
s += spec.get('ds', 0)*8
dl = spec.get('dl', 0)*8
node = (px+d[0]*s + (-d[1])*dl, py+d[1]*s + d[0]*dl)
h += spec.get('dh', 0)
main_dir = h; minor_rel = spec['minor_h']-h
args = ['--main_dir', f'{main_dir:.3f}', '--minor_rel', f'{minor_rel:.3f}', '--node_px', f'{node[0]:.1f},{node[1]:.1f}',
        '--main', spec['main'], '--minor', spec['minor'], '--kap', str(spec['kap'])]
if spec.get('rf') is not None: args += ['--rf', str(spec['rf'])]
if spec.get('rb') is not None: args += ['--rb', str(spec['rb'])]
if spec.get('hand'): args += ['--hand', spec['hand']]
if spec.get('use_old'):
    o = spec['old']; spec['main'], spec['minor'] = o['main'], o['minor']; spec['rf'], spec['rb'] = o.get('rf'), o.get('rb'); spec['kap'] = 0 if o.get('straight', True) else spec['kap']
    # the arguments were built above from the new spec: rebuild them
    args = ['--main_dir', f'{main_dir:.3f}', '--minor_rel', f'{minor_rel:.3f}', '--node_px', f'{node[0]:.1f},{node[1]:.1f}', '--main', spec['main'], '--minor', spec['minor'], '--kap', str(spec['kap'])]
    if spec.get('rf') is not None: args += ['--rf', str(spec['rf'])]
    if spec.get('rb') is not None: args += ['--rb', str(spec['rb'])]
tag = (spec.get('tag', 'x') if not isinstance(spec.get('tag'), str) else spec['tag'].strip('"'))+name
here = os.path.dirname(os.path.abspath(__file__))
r = subprocess.run(['C:/Program Files/Git/usr/bin/bash.exe', '/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction4/docs/progress/tjunction4/run.sh', tag]+args, capture_output=True, text=True)
if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
S = '/c/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4'
PY = 'C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe'
photo = 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/'+spec['photo']
out = f'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/m/ov_{tag}.png'
rend = f'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/r/{tag}/{tag}_top.png'
o = subprocess.run([PY, 'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/ov.py', photo, rend, out, f'{node[0]}', f'{node[1]}', str(spec['thr']), str(spec.get('win', 200))], capture_output=True, text=True)
print(o.stdout, o.stderr, out)
vis = out.replace('ov_','vis_')
subprocess.run([PY, 'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/vis.py', photo, rend, vis, f'{node[0]}', f'{node[1]}', str(spec.get('half', 140))])
print(vis)
