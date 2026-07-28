"""Place the single ASntCityAmbience bed into LVL_City and save the map, headless.

Run:  UnrealEditor-Cmd <uproject> -ExecutePythonScript="<abs path>" -unattended -nopause

Idempotent: if an ASntCityAmbience already exists in the level it is reused (only
re-labelled / re-foldered), so re-running never stacks duplicate beds. Prints a
[DoD] line per checked property (class, AudioComponent present, auto-activate,
assigned Sound, folder, transform) so the run doubles as content verification,
then PLACE_OK / PLACE_FAIL.

Headless on purpose: a force-killed prior editor left autosaves + a
PackageRestoreData.json, so a GUI relaunch would hit the Restore-Packages modal
that hangs MCP; a commandlet-style -ExecutePythonScript run shows no modal.
"""
import unreal

LEVEL = "/Game/Maps/LVL_City"
LABEL = "Snt_CityAmbience"
FOLDER = "City/Audio"


def main():
    unreal.EditorLoadingAndSavingUtils.load_map(LEVEL)

    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    existing = [a for a in actor_subsys.get_all_level_actors()
                if a.get_class().get_name() == "SntCityAmbience"]

    if existing:
        amb = existing[0]
        unreal.log("[place] reusing existing ASntCityAmbience (%d found)" % len(existing))
    else:
        amb = actor_subsys.spawn_actor_from_class(
            unreal.SntCityAmbience, unreal.Vector(0.0, 0.0, 500.0))
        unreal.log("[place] spawned new ASntCityAmbience")

    amb.set_actor_label(LABEL)
    amb.set_folder_path(FOLDER)

    ok = True
    cls = amb.get_class().get_name()
    if cls != "SntCityAmbience":
        unreal.log_error("[place] unexpected class %s" % cls)
        ok = False

    audio_comp = amb.get_component_by_class(unreal.AudioComponent)
    if audio_comp is None:
        unreal.log_error("[place] no UAudioComponent on the placed actor")
        ok = False
        sound = None
        auto = None
    else:
        sound = audio_comp.get_editor_property("sound")
        auto = audio_comp.get_editor_property("auto_activate")
        if sound is None:
            unreal.log_error("[place] AudioComponent has no Sound assigned")
            ok = False

    unreal.log("[DoD] actor=%s class=%s" % (amb.get_actor_label(), cls))
    unreal.log("[DoD] audio_component=%s auto_activate=%s" % (audio_comp is not None, auto))
    unreal.log("[DoD] sound=%s" % (sound.get_name() if sound else None))
    unreal.log("[DoD] folder=%s location=%s" % (amb.get_folder_path(), amb.get_actor_location()))

    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log("[place] saved LVL_City")
    unreal.log("PLACE_OK" if ok else "PLACE_FAIL")


if __name__ == "__main__":
    main()
