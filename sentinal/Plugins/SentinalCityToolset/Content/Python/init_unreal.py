# Auto-run by Unreal's Python plugin at editor startup for every enabled plugin that has a
# Content/Python/init_unreal.py. Keep this resilient: a failure here must never block editor
# startup, so all work is guarded.

import unreal  # provided by the editor's embedded Python


def _bootstrap():
    try:
        import sentinal_city_toolset
        sentinal_city_toolset.register()
    except Exception as exc:  # noqa: BLE001 - never let tooling break editor launch
        unreal.log_warning(f"[SentinalCityToolset] registration skipped: {exc}")


_bootstrap()
