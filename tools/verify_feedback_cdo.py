"""DoD #5 (open-asset): confirm the durable feedback-material CDO slots are populated in the editor's
own runtime view (the actor-side override forwarded to the non-destructive ring component), headless."""
import unreal


def name_of(obj):
    return obj.get_name() if obj is not None else None


def main():
    ok = True
    for cls in (unreal.SntBuilding, unreal.SntModularBuilding):
        cdo = unreal.get_default_object(cls)
        sel = cdo.get_editor_property("selection_feedback_material")
        hov = cdo.get_editor_property("hover_feedback_material")
        unreal.log("[DoD] %s SelectionFeedbackMaterial=%s HoverFeedbackMaterial=%s"
                   % (cls.__name__, name_of(sel), name_of(hov)))
        if sel is None or hov is None:
            ok = False

    unreal.log("CDO_OK" if ok else "CDO_FAIL")


if __name__ == "__main__":
    main()
