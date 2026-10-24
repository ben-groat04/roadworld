"""Creates /Game/CityPainter/Materials/M_Water: the lake surface. Translucent, unlit; colour runs from ShallowColor to DeepColor
with the depth under the surface (DepthFade), opacity rises with depth. Vector parameters ShallowColor, DeepColor.
Run: powershell -NoProfile -ExecutionPolicy Bypass -File unreal\tools\Run-EditorPython.ps1 -Script make_water_material"""
import os
import sys

sys.path.insert(0, os.environ.get("CP_PY_DIR", os.path.dirname(os.path.abspath(__file__))))
import unreal
import cp_common as cp
import mat_lib as ml


def main():
    mb = ml.MB("M_Water", "/Game/CityPainter/Materials", blend=unreal.BlendMode.BLEND_TRANSLUCENT)
    mb.m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mb.m.set_editor_property("two_sided", True)
    shallow = mb.vp("ShallowColor", (0.1, 0.35, 0.4), "Water")
    deep = mb.vp("DeepColor", (0.01, 0.05, 0.1), "Water")
    bright = mb.sp("Brightness", 14000.0, "Water")
    fade_dist = mb.sp("DepthFadeM", 400.0, "Water")  # centimetres of water for full deep colour
    depth = mb.node("DepthFade", fade_distance_default=400.0)
    mb.m  # noqa
    mb.mel.connect_material_expressions(fade_dist, "", depth, "FadeDistance")
    # depth = 0 at the shoreline (opaque shallow tint at low opacity), 1 when deep
    colour = mb.lerp(shallow, deep, depth)
    mb.out("MP_EMISSIVE_COLOR", mb.mul(colour, bright))
    opacity = mb.lerp(0.35, 0.9, depth)
    mb.out("MP_OPACITY", mb.mul(opacity, depth))
    mb.finish()
    cp.log("M_Water created")


cp.run(main)
