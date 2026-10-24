import sys, os, json, random
from shotlib import *
B="/ProceduralVegetationEditor/SampleAssets/StarterContent/"
MESH={"deci":"DeciduousTree_01/PVE_Deciduous_Tree_01","coni":"ConiferTree_01/PVE_Conifer_01","shrub":"Deciduous_Shrub_01/PVE_Deciduous_Shrub_01","plant":"Plant_01/PVE_Plant_01"}
def load_zoo():
    sub("LevelEditorSubsystem").load_level("/ProceduralVegetationEditor/SampleAssets/Maps/Asset_Zoo")
    w=sub("UnrealEditorSubsystem").get_editor_world()
    comps={}
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.PCGVolume):
        for c in a.get_components_by_class(unreal.InstancedSkinnedMeshComponent):
            n=c.get_skinned_asset().get_name()
            comps.setdefault(n,[]).append(c)
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Landscape):
        a.set_is_temporarily_hidden_in_editor(True)
    return w,comps
def clear_all(comps):
    for l in comps.values():
        for c in l: c.clear_instances()
def _mat(a,color):
    sm=a.get_component_by_class(unreal.StaticMeshComponent)
    mid=sm.create_dynamic_material_instance(0, unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))
    mid.set_vector_parameter_value("Color", unreal.LinearColor(*color,1))
def box(x,y,z,sx,sy,sz,color,mesh="/Engine/BasicShapes/Cube.Cube",yaw=0):
    eas=sub("EditorActorSubsystem")
    a=eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x,y,z), unreal.Rotator(0,0,yaw))
    a.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(unreal.load_asset(mesh)); a.set_actor_scale3d(unreal.Vector(sx,sy,sz))
    _mat(a,color); return a
def floor(w, color=(0.012,0.04,0.004)):
    return box(0,0,-5,400,400,0.1,color,"/Engine/BasicShapes/Cube.Cube")
def figure(x,y):
    out=[]
    for mesh,z,sc in (("/Engine/BasicShapes/Cylinder.Cylinder",75,(0.4,0.4,1.5)),("/Engine/BasicShapes/Sphere.Sphere",165,(0.25,0.25,0.25))):
        out.append(box(x,y,z,*sc,(0.8,0.1,0.05),mesh))
    return out
def addi(c, x,y,z=0,yaw=0,s=1.0):
    return c.add_instance(unreal.Transform(unreal.Vector(x,y,z), unreal.Rotator(0,0,yaw), unreal.Vector(s,s,s)), 0, True)
def cvar(n):
    try: return unreal.SystemLibrary.get_console_variable_int_value(n)
    except Exception as e: return "ERR %s"%e
