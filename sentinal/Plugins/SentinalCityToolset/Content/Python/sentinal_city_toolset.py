"""
Sentinal City Toolset — v0.1 (scaffold).

Registers a Sentinal-specific AI toolset on top of Unreal Engine 5.8's official Toolset
Registry / Model Context Protocol, so an MCP client can build the retro-future strategy
city with a few high-level calls instead of dozens of primitives.

The concrete art-direction values used by `apply_city_look_preset` live in
`../../Docs/city-look-recipe.md` (single source of truth for the look).

IMPLEMENTATION NOTE
-------------------
The exact `unreal.ToolsetDefinition` base class and the tool-registration decorator differ
slightly across UE 5.8 point releases. To avoid shipping guessed signatures, the tool bodies
below are intentionally thin and defensive: they are wired to the live API on first editor
connect (see README "Status & roadmap"). Until then `register()` is a safe no-op that logs.
"""

from __future__ import annotations

try:
    import unreal
except Exception:  # importable outside the editor (linting / CI)
    unreal = None


# --- Art-direction defaults (mirror Docs/city-look-recipe.md) -------------------------------

GOLDEN_HOUR = {
    "sun_intensity": 8.0,
    "sun_temperature_k": 5200.0,
    "sun_pitch_deg": -25.0,        # low golden-hour sun -> long readable shadows
    "sun_yaw_deg": -130.0,         # shadows fall diagonally across the 45deg camera
    "skylight_intensity": 1.0,
    "fog_density": 0.015,
    "fog_height_falloff": 0.2,
    "fog_start_distance": 2000.0,
    "ppv_manual_ev100": 9.0,
    "ppv_bloom_intensity": 0.6,
    "ppv_bloom_threshold": -1.0,   # let emissive windows bloom softly
    "ppv_ao_intensity": 0.5,
    "ppv_saturation": 0.95,
    "ppv_contrast": 1.08,
    "ppv_vignette": 0.35,
}

DIORAMA_CAMERA = {"fov_deg": 34.0, "pitch_deg": -35.0, "yaw_deg": 45.0}

DISTRICT_COLORS = {
    "civic": (0.18, 0.42, 0.85),       # blue
    "market": (0.95, 0.68, 0.20),      # amber
    "industrial": (0.30, 0.62, 0.36),  # green
    "residential": (0.55, 0.35, 0.78), # violet
}


def register() -> None:
    """Entry point called from init_unreal.py.

    v0.1: log presence so we can confirm discovery in the editor. The real toolset
    registration is wired against the live Toolset Registry API on first connect.
    """
    if unreal is None:
        return
    unreal.log(
        "[SentinalCityToolset] v0.1 loaded. Look recipe at "
        "Plugins/SentinalCityToolset/Docs/city-look-recipe.md. "
        "Tools pending live-API wiring (apply_city_look_preset, set_diorama_camera, "
        "place_district_block, fix_city_gamemode, screenshot)."
    )
