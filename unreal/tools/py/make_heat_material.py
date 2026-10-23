"""Creates /Game/CityPainter/Materials/M_Heat: the colour-mode road strips (C key: curvature / gradient). Unlit, opaque, depth test on;
emissive = vertex colour (linear, written by the overlay from the region's heat colours) * Brightness.
Run: powershell -NoProfile -ExecutionPolicy Bypass -File unreal\tools\Run-EditorPython.ps1 -Script make_heat_material"""
import os
import sys

sys.path.insert(0, os.environ.get("CP_PY_DIR", os.path.dirname(os.path.abspath(__file__))))
import unreal
import cp_common as cp
import mat_lib as ml


def main():
    mb = ml.MB("M_Heat", "/Game/CityPainter/Materials", blend=unreal.BlendMode.BLEND_OPAQUE)
    mb.m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mb.m.set_editor_property("two_sided", True)
    # The level uses a fixed EV100 14 exposure (bright sun): an emissive of 1 is black on screen, so scale to a sunlit level (as M_Ghost).
    bright = mb.sp("Brightness", 6000.0, "Heat")
    rgb = mb.vcol("rgb")
    mb.out("MP_EMISSIVE_COLOR", mb.mul(rgb, bright))
    mb.finish()
    cp.log("M_Heat created")


cp.run(main)
