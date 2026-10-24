import sys; sys.path.insert(0, r"C:\Users\bgbg0\Documents\Programming\roadworld-scratch\pvetrees1\py")
from scene import *
B="/ProceduralVegetationEditor/SampleAssets/StarterContent/"
ms=["DeciduousTree_01/PVE_Deciduous_Tree_01","ConiferTree_01/PVE_Conifer_01","Deciduous_Shrub_01/PVE_Deciduous_Shrub_01","Plant_01/PVE_Plant_01","DeciduousTree_01/Instances/SKM_Leaf_Twig_01","DeciduousTree_01/Instances/Leaf_Twig_01"]
o=[]
o.append("CVARS foliage=%s voxels=%s skinned=%s assemblies=%s"%(cvar("r.Nanite.Foliage"),cvar("r.Nanite.AllowVoxels"),cvar("r.Nanite.AllowSkinnedMeshes"),cvar("r.Nanite.AllowAssemblies")))
ar=unreal.AssetRegistryHelpers.get_asset_registry()
root=unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_plugins_dir())+"Experimental/ProceduralVegetationEditor/Content/SampleAssets/StarterContent/"
for m in ms:
    p=B+m+"."+m.split("/")[-1]
    ad=ar.get_asset_by_object_path(p)
    o.append("== "+m+" class="+str(ad.asset_class_path.asset_name))
    for k in ["NaniteTriangles","NaniteVertices","Triangles","Vertices","Bones","LODs","NaniteEnabled"]:
        v=ad.get_tag_value(k)
        if v: o.append("  %s = %s"%(k,v))
    a=unreal.load_asset(p)
    try: o.append("  bounds: %s"%a.get_bounds())
    except Exception as e: pass
    try: o.append("  slots: %s"%[(str(x.material_slot_name)) for x in a.get_editor_property("materials")])
    except Exception as e: pass
    try:
        ns=a.get_editor_property("nanite_settings"); o.append("  nanite enabled=%s shape_pres=%s"%(ns.get_editor_property("enabled"), ns.get_editor_property("shape_preservation")))
    except Exception as e: pass
    f=root+m+".uasset"
    if os.path.exists(f): o.append("  uasset bytes=%d"%os.path.getsize(f))
# directory sizes
for d in ["DeciduousTree_01","ConiferTree_01","Deciduous_Shrub_01","Plant_01"]:
    t=0
    for r,_,fs in os.walk(root+d):
        for x in fs: t+=os.path.getsize(os.path.join(r,x))
    o.append("DIR %s total bytes=%d"%(d,t))
o.append("RHI="+str(unreal.SystemLibrary.get_console_variable_int_value("r.Nanite.ProjectEnabled")))
open(OUT+"/facts.txt","w").write("\n".join(o)); log("FACTS_DONE")
cmd("QUIT_EDITOR")
