"""Imports SourceArt/Fonts/DejaVuSans.ttf as a font face plus a UFont asset (the road tool HUD font: it has the warning sign
U+26A0 and the cross U+2715 the prototype prints; the engine's Roboto and DroidSansFallback have no U+26A0).
Creates /Game/CityPainter/Fonts/DejaVuSans (UFontFace) and /Game/CityPainter/Fonts/DejaVuSans_Font (UFont).
Run: powershell -NoProfile -ExecutionPolicy Bypass -File unreal\tools\Run-EditorPython.ps1 -Script py\import_hud_font.py"""
import os
import sys

sys.path.insert(0, os.environ.get("CP_PY_DIR", os.path.dirname(os.path.abspath(__file__))))
import unreal
import cp_common as cp

DEST = "/Game/CityPainter/Fonts"


def main():
    src = os.path.join(cp.project_dir(), "SourceArt", "Fonts", "DejaVuSans.ttf")
    if not os.path.exists(src):
        raise cp.ScriptError("missing " + src)
    factory = unreal.FontFileImportFactory()
    factory.set_editor_property("batch_create_font_asset", unreal.BatchCreateFontAsset.YES)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", "DejaVuSans")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", factory)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    for name in ("DejaVuSans", "DejaVuSans_Font"):
        path = DEST + "/" + name
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            raise cp.ScriptError("asset not created: " + path)
        obj = unreal.EditorAssetLibrary.load_asset(path)
        cp.log("%s -> %s" % (path, obj.get_class().get_name()))
        unreal.EditorAssetLibrary.save_asset(path)


cp.run(main)
