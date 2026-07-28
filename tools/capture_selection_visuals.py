"""Capture building and vehicle selection visuals from a dedicated Sentinal editor.

Launch a fresh editor for this repository before running the script. Calls are serialized; an
existing PIE session is never adopted or stopped.
"""

from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

import snt


REPO_ROOT = Path(__file__).resolve().parents[1]
CITY_LEVEL = "/Game/Maps/LVL_City"
SELECTION_TOOLSET = "sentinal_city_toolset.SntDebugSelectionToolset"
DEFAULT_BUILDING = REPO_ROOT / "tools/shots/task-8b737ab7_debug_select_building.png"
DEFAULT_VEHICLE = REPO_ROOT / "tools/shots/task-8b737ab7_debug_select_vehicle.png"


def _result_bool(response) -> bool:
    value = snt.rv(response)
    if isinstance(value, bool):
        return value
    if isinstance(value, int) and value in (0, 1):
        return bool(value)
    if isinstance(value, str) and value.strip().lower() in {"true", "false"}:
        return value.strip().lower() == "true"
    raise RuntimeError(f"Tool returned a non-boolean value: {value!r}")


def _is_pie_running() -> bool:
    return _result_bool(snt.call(snt.APP, "IsPIERunning", {}))


def _call_selection(tool_name: str, arguments=None) -> bool:
    response = snt.call(SELECTION_TOOLSET, tool_name, arguments or {})
    return _result_bool(response)


def _ensure_city_level() -> None:
    if snt.level() == CITY_LEVEL:
        return
    snt.call(snt.SCENE, "load_level", {"level_path": CITY_LEVEL})
    loaded = snt.level()
    if loaded != CITY_LEVEL:
        raise RuntimeError(f"Expected {CITY_LEVEL}, editor reports {loaded!r}")


def _select_vehicle(timeout_seconds: float = 45.0, poll_seconds: float = 2.0) -> None:
    deadline = time.monotonic() + timeout_seconds
    while True:
        if _call_selection("select_first_vehicle"):
            return
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise RuntimeError("No record-backed vehicle appeared before the retry deadline")
        time.sleep(min(poll_seconds, remaining))


def _stop_owned_pie(started_pie: bool) -> list[str]:
    """Tear down a PIE session this script started; return diagnostics instead of raising.

    This runs from a finally block, so raising here would REPLACE the primary selection or
    capture failure that is already propagating. It therefore swallows nothing silently but
    raises nothing either: every problem is collected and handed back to the caller, which
    surfaces it only when there is no primary exception to preserve.
    """
    if not started_pie:
        return []

    problems: list[str] = []

    # The status probe is advisory. If it fails we still attempt StopPIE, because this script
    # owns the session and leaving it running would wedge the single-tenant editor.
    try:
        if not _is_pie_running():
            return []
    except Exception as exc:
        problems.append(f"Could not query PIE status before StopPIE ({exc!r}); stopping anyway")

    try:
        if not _call_selection("clear_selection"):
            problems.append("Failed to clear selection while stopping owned PIE")
    except Exception as exc:
        problems.append(f"Failed to clear selection while stopping owned PIE ({exc!r})")

    try:
        snt.call(snt.APP, "StopPIE", {}, timeout=120)
    except Exception as exc:
        problems.append(f"StopPIE failed ({exc!r})")

    try:
        if _is_pie_running():
            problems.append("Owned PIE session is still running after StopPIE")
    except Exception as exc:
        problems.append(f"Could not confirm the owned PIE session stopped ({exc!r})")

    return problems


def capture_selection_visuals(building_path: Path, vehicle_path: Path) -> tuple[str, str]:
    if _is_pie_running():
        raise RuntimeError("Refusing to take over an existing PIE session")
    _ensure_city_level()

    started_pie = False
    primary: BaseException | None = None
    try:
        # Mark ownership before dispatch: StartPIE can execute successfully even if its MCP response
        # times out. Preflight proved no session existed, so cleanup may safely inspect/stop this one.
        started_pie = True
        snt.call(
            snt.APP,
            "StartPIE",
            {"options": {"bSimulate": False, "playMode": "PlayMode_InViewport", "warmupSeconds": 5}},
            timeout=180,
        )
        if not _call_selection("select_first_building"):
            raise RuntimeError("No record-backed building is available in PIE")
        time.sleep(0.5)
        building = snt.capture_editor_image_to_file(building_path)

        if not _call_selection("clear_selection"):
            raise RuntimeError("Failed to clear the building selection")
        _select_vehicle()
        time.sleep(0.5)
        vehicle = snt.capture_editor_image_to_file(vehicle_path)
        return building, vehicle
    except BaseException as exc:
        primary = exc
        raise
    finally:
        problems = _stop_owned_pie(started_pie)
        if problems:
            summary = "; ".join(problems)
            # Always report cleanup detail. When a primary failure is already propagating we
            # must not replace it, so the diagnostics go to stderr and the original error
            # keeps its traceback; otherwise the cleanup failure IS the failure.
            print(f"[capture_selection_visuals] owned-PIE cleanup: {summary}", file=sys.stderr)
            if primary is None:
                raise RuntimeError(f"Owned PIE cleanup failed: {summary}")


def _repo_path(value: str) -> Path:
    path = Path(value)
    if path.is_absolute():
        raise ValueError("Capture paths must be repository-relative")
    resolved = (REPO_ROOT / path).resolve()
    try:
        resolved.relative_to(REPO_ROOT)
    except ValueError as exc:
        raise ValueError("Capture paths must be repository-relative") from exc
    return resolved


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--building", type=_repo_path, default=DEFAULT_BUILDING)
    parser.add_argument("--vehicle", type=_repo_path, default=DEFAULT_VEHICLE)
    args = parser.parse_args()
    building, vehicle = capture_selection_visuals(args.building, args.vehicle)
    print(f"building={building}")
    print(f"vehicle={vehicle}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
