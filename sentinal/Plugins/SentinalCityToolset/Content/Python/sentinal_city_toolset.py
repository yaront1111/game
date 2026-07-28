"""Editor-only Sentinal tools registered through UE 5.8's first-party Toolset Registry.

Only the four fixed PIE-selection operations below are executable. Art-direction recipes remain
documentation until implemented separately; this module intentionally exposes no arbitrary
console command or reflected-function runner.
"""

from __future__ import annotations

try:
    import unreal
except Exception:  # importable outside the editor (linting / CI)
    unreal = None

try:
    import toolset_registry
    from toolset_registry.registration import Registration
except Exception as exc:  # unavailable outside the editor or before the EditorOnly plugin loads
    toolset_registry = None
    Registration = None
    # Preserved so register() can explain WHY the four tools are missing. Staying silent here
    # makes the whole bridge vanish with no trace when the editor loads the plugin.
    _REGISTRY_UNAVAILABLE_CAUSE = exc
else:
    _REGISTRY_UNAVAILABLE_CAUSE = None


# Art-direction defaults mirror Docs/city-look-recipe.md but are not executable tools yet.
GOLDEN_HOUR = {
    "sun_intensity": 8.0,
    "sun_temperature_k": 5200.0,
    "sun_pitch_deg": -25.0,
    "sun_yaw_deg": -130.0,
    "skylight_intensity": 1.0,
    "fog_density": 0.015,
    "fog_height_falloff": 0.2,
    "fog_start_distance": 2000.0,
    "ppv_manual_ev100": 9.0,
    "ppv_bloom_intensity": 0.6,
    "ppv_bloom_threshold": -1.0,
    "ppv_ao_intensity": 0.5,
    "ppv_saturation": 0.95,
    "ppv_contrast": 1.08,
    "ppv_vignette": 0.35,
}

DIORAMA_CAMERA = {"fov_deg": 34.0, "pitch_deg": -35.0, "yaw_deg": 45.0}

DISTRICT_COLORS = {
    "civic": (0.18, 0.42, 0.85),
    "market": (0.95, 0.68, 0.20),
    "industrial": (0.30, 0.62, 0.36),
    "residential": (0.55, 0.35, 0.78),
}


def _require_pie_player_controller():
    """Return PIE player controller zero or fail without mutating editor/game state."""
    if unreal is None:
        raise RuntimeError("Unreal Python is unavailable")
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_game_world() if editor is not None else None
    if world is None:
        raise RuntimeError("No PIE game world is running")
    controller = unreal.GameplayStatics.get_player_controller(world, 0)
    if controller is None:
        raise RuntimeError("PIE player controller 0 is unavailable")
    return controller


if unreal is not None and toolset_registry is not None:
    try:
        @unreal.uclass()
        class SntDebugSelectionToolset(unreal.ToolsetDefinition):
            """Drive deterministic record-backed selection for PIE visual capture."""

            @toolset_registry.tool_call
            @staticmethod
            def select_first_building() -> bool:
                """Select the lowest-id live building through the normal click path."""
                controller = _require_pie_player_controller()
                return bool(controller.call_method("SntDebugSelectFirstBuilding"))

            @toolset_registry.tool_call
            @staticmethod
            def select_first_vehicle() -> bool:
                """Select the lowest-id live vehicle through the normal click path."""
                controller = _require_pie_player_controller()
                return bool(controller.call_method("SntDebugSelectFirstVehicle"))

            @toolset_registry.tool_call
            @staticmethod
            def select_by_id(entity_id: str) -> bool:
                """Select one live representation by strict decimal or SntEntityId(n) text."""
                controller = _require_pie_player_controller()
                return bool(controller.call_method("SntDebugSelectById", (entity_id,)))

            @toolset_registry.tool_call
            @staticmethod
            def clear_selection() -> bool:
                """Explicitly clear the local PIE presentation selection."""
                controller = _require_pie_player_controller()
                return bool(controller.call_method("SntDebugClearSelection"))

        _registration = Registration([SntDebugSelectionToolset])
    except Exception as exc:
        # A missing/changed Toolset Registry or unreal.uclass API must not silently drop the
        # bridge either; keep the cause so register() can report it. Deliberately does NOT
        # raise: init_unreal.py imports this module during editor startup.
        SntDebugSelectionToolset = None
        _registration = None
        _REGISTRY_UNAVAILABLE_CAUSE = exc
else:
    SntDebugSelectionToolset = None
    _registration = None


def register() -> None:
    """Idempotently register the narrow selection toolset from init_unreal.py."""
    if unreal is None:
        # Imported outside the editor (linting / CI). There is nothing to register and no
        # editor log to write to, so staying quiet here is correct.
        return
    if _registration is None or SntDebugSelectionToolset is None:
        # Inside the editor the bridge is REQUIRED: returning quietly here is exactly what
        # makes all four PIE-selection tools disappear from list_toolsets with no diagnostic,
        # so report the preserved cause instead of failing silently.
        unreal.log_warning(
            "[SentinalCityToolset] Toolset Registry unavailable - the four PIE-selection tools "
            f"are NOT registered. Cause: {_REGISTRY_UNAVAILABLE_CAUSE!r}"
        )
        return
    if unreal.ToolsetRegistry.is_toolset_class_registered(SntDebugSelectionToolset):
        unreal.log("[SentinalCityToolset] SntDebugSelectionToolset already registered.")
        return
    if not _registration.register():
        unreal.log_warning("[SentinalCityToolset] Toolset Registry is unavailable.")
        return
    unreal.log(
        "[SentinalCityToolset] registered "
        "sentinal_city_toolset.SntDebugSelectionToolset (four fixed PIE-selection tools)."
    )
