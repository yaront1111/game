"""Import the H-3.5b placeholder WAVs (tools/audio/) as USoundWave assets into
/Game/Sentinal/Audio, then mark the ambient bed looping.

Launcher-agnostic: uses only the in-editor `unreal` module, so it runs either
  * headless:  UnrealEditor-Cmd <uproject> -ExecutePythonScript="<abs path>"
  * or via the running editor's Python console:  py <abs path>

Mirrors the data-driven asset layout the C++ FObjectFinder defaults expect
(/Game/Sentinal/Audio/SW_Snt_*). The ambient is left NON-spatialized (no
AttenuationSettings) so it is a citywide 2D bed; looping comes from the wave's
bLooping flag set here. Re-runnable: replace_existing=True.

Prints a [DoD] line per asset (class + looping) so the same run is the content
verification, and a final IMPORT_OK / IMPORT_FAIL marker.
"""
import os
import unreal

DEST = "/Game/Sentinal/Audio"
AUDIO_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio")

# (source wav stem, imported asset name, should_loop)
CUES = [
    ("SW_Snt_Select", False),
    ("SW_Snt_Deselect", False),
    ("SW_Snt_Hover", False),
    ("SW_Snt_CityAmbienceLoop", True),
]


def build_task(asset_name):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(AUDIO_DIR, asset_name + ".wav")
    task.destination_path = DEST
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    return task


def main():
    tasks = [build_task(name) for name, _ in CUES]
    for t in tasks:
        if not os.path.isfile(t.filename):
            unreal.log_error("[import_audio_cues] missing source WAV: %s" % t.filename)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_tools.import_asset_tasks(tasks)

    ok = True
    for asset_name, should_loop in CUES:
        obj_path = "%s/%s" % (DEST, asset_name)
        asset = unreal.EditorAssetLibrary.load_asset(obj_path)
        if asset is None:
            unreal.log_error("[import_audio_cues] failed to load %s" % obj_path)
            ok = False
            continue

        cls = asset.get_class().get_name()
        if cls != "SoundWave":
            unreal.log_error("[import_audio_cues] %s is %s, expected SoundWave" % (asset_name, cls))
            ok = False

        if should_loop:
            # USoundWave::bLooping is reflected as the "looping" editor property.
            asset.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_asset(obj_path)
            looping = asset.get_editor_property("looping")
            if not looping:
                unreal.log_error("[import_audio_cues] %s failed to set looping=True" % asset_name)
                ok = False
            unreal.log("[DoD] %s class=%s looping=%s" % (asset_name, cls, looping))
        else:
            unreal.log("[DoD] %s class=%s" % (asset_name, cls))

    unreal.log("IMPORT_OK" if ok else "IMPORT_FAIL")


if __name__ == "__main__":
    main()
