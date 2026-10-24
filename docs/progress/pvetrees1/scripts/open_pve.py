import sys; sys.path.insert(0, r"C:\Users\bgbg0\Documents\Programming\roadworld-scratch\pvetrees1\py")
from shotlib import *
import json
BASE="/ProceduralVegetationEditor/SampleAssets/StarterContent/"
key=os.environ.get("PVE_KEY","deci"); preset=os.environ.get("PVE_PRESET","PVE_Preset_Leaf_Tree_01"); name=os.environ.get("PVE_NAME","LT01")
GR={"deci":BASE+"DeciduousTree_01/PVE_Sample_Deciduous_Tree_01","coni":BASE+"ConiferTree_01/PVE_Sample_Conifer_Tree_01","shrub":BASE+"Deciduous_Shrub_01/PVE_Sample_Deciduous_Shrub_01"}
a=unreal.load_asset(GR[key]); g=unreal.find_object(a,"ProceduralVegetationGraph")
gr=[n for n in g.get_editor_property("nodes") if n.get_name()=="ProceduralVegetationGrower_0"][0].get_settings()
gr.set_editor_property("preset", unreal.load_asset(BASE+"Presets/"+preset))
ex=[n for n in g.get_editor_property("nodes") if n.get_settings().get_class().get_name()=="PVExportSettings"][0].get_settings()
es=ex.get_editor_property("export_settings")
es.set_editor_property("content_browser_folder", unreal.DirectoryPath("/Game/PVEOut")); es.set_editor_property("mesh_name", name)
ex.set_editor_property("export_settings", es)
log("PRESET SET %s -> %s"%(preset,name))
sub("AssetEditorSubsystem").open_editor_for_assets([a])
log("OPENED")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
