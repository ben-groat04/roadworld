import sys; sys.path.insert(0, r"C:\Users\bgbg0\Documents\Programming\roadworld-scratch\pvetrees1\py")
from scene import *
log("CVARS foliage=%s voxels=%s skinned=%s assemblies=%s"%(cvar("r.Nanite.Foliage"),cvar("r.Nanite.AllowVoxels"),cvar("r.Nanite.AllowSkinnedMeshes"),cvar("r.Nanite.AllowAssemblies")))
w,comps=load_zoo(); clear_all(comps); floor(w)
log("COMPS %s"%{k:len(v) for k,v in comps.items()})
addi(comps["PVE_Deciduous_Tree_01"][0],0,0,0,0,1.0)
figure(350,100)
shots=[{"name":"smoke_d30","eye":(-3000,0,170),"target":(0,0,600),"focal":28},{"name":"smoke_d2","eye":(-200,0,170),"target":(0,0,200),"focal":35}]
Runner(shots,"smoke",warm=60,first=500).start()
