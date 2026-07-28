import base64
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock


TOOLS_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS_DIR))

import capture_selection_visuals as selection  # noqa: E402
import snt  # noqa: E402


PNG_BYTES = snt.PNG_SIGNATURE + b"sentinal-test-png"
PNG_BASE64 = base64.b64encode(PNG_BYTES).decode("ascii")


def tool_response(value):
    return {
        "content": [
            {"type": "text", "text": json.dumps({"returnValue": value})}
        ]
    }


class SntCaptureDecodeTest(unittest.TestCase):
    def test_decodes_image_content_block(self):
        payload = {"content": [{"type": "image", "data": PNG_BASE64}]}
        self.assertEqual(PNG_BYTES, snt._extract_png_bytes(payload))

    def test_decodes_return_value_data(self):
        payload = {"result": {"returnValue": {"data": PNG_BASE64}}}
        self.assertEqual(PNG_BYTES, snt._extract_png_bytes(payload))

    def test_decodes_nested_json_image_data_uri(self):
        inner = json.dumps({"image": {"data": f"data:image/png;base64,{PNG_BASE64}"}})
        payload = {"content": [{"type": "text", "text": json.dumps({"returnValue": inner})}]}
        self.assertEqual(PNG_BYTES, snt._extract_png_bytes(payload))

    def test_rejects_non_png_bytes(self):
        encoded = base64.b64encode(b"not-a-png").decode("ascii")
        with self.assertRaisesRegex(RuntimeError, "non-empty PNG"):
            snt._extract_png_bytes({"returnValue": {"data": encoded}})

    def test_decoy_data_field_before_valid_image_block(self):
        # QA repro: a non-image `data` field is walked before the real image content block.
        # The decoy must be skipped, not committed to and rejected as invalid base64.
        payload = {
            "data": "metadata-not-image",
            "content": [{"type": "image", "data": PNG_BASE64}],
        }
        self.assertEqual(PNG_BYTES, snt._extract_png_bytes(payload))

    def test_non_png_decoy_before_valid_image_block(self):
        # A decoy that IS valid base64 but decodes to non-PNG bytes must also be skipped.
        payload = {
            "data": base64.b64encode(b"still-not-a-png").decode("ascii"),
            "content": [{"type": "image", "data": PNG_BASE64}],
        }
        self.assertEqual(PNG_BYTES, snt._extract_png_bytes(payload))

    def test_reports_no_image_data_when_response_has_none(self):
        with self.assertRaisesRegex(RuntimeError, "no image data"):
            snt._extract_png_bytes({"returnValue": {"unrelated": 1}})

    def test_write_png_creates_parent_and_writes_exact_bytes(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "nested/capture.png"
            result = snt._write_png({"returnValue": {"data": PNG_BASE64}}, output)
            self.assertEqual(str(output), result)
            self.assertEqual(PNG_BYTES, output.read_bytes())

    def test_capture_editor_image_uses_full_editor_tool(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "capture.png"
            with mock.patch.object(snt, "call", return_value=tool_response({"data": PNG_BASE64})) as call:
                result = snt.capture_editor_image_to_file(output, timeout=7)
            self.assertEqual(str(output), result)
            call.assert_called_once_with(snt.APP, "CaptureEditorImage", {}, timeout=7)

    def test_call_rejects_missing_mcp_response(self):
        with mock.patch.object(snt, "sid", return_value="test-session"), \
                mock.patch.object(snt.mcp, "call_tool", return_value=None):
            with self.assertRaisesRegex(RuntimeError, "no result"):
                snt.call("TestToolset", "test_tool", {})


class SelectionCaptureFlowTest(unittest.TestCase):
    def test_result_bool_accepts_only_boolean_shapes(self):
        for value, expected in ((True, True), (False, False), (1, True), (0, False), ("true", True)):
            with self.subTest(value=value):
                self.assertEqual(expected, selection._result_bool(tool_response(value)))
        with self.assertRaisesRegex(RuntimeError, "non-boolean"):
            selection._result_bool(tool_response("yes"))

    def test_ensure_city_level_loads_and_confirms(self):
        with mock.patch.object(selection.snt, "level", side_effect=["/Game/Maps/Other", selection.CITY_LEVEL]), \
                mock.patch.object(selection.snt, "call") as call:
            selection._ensure_city_level()
        call.assert_called_once_with(
            selection.snt.SCENE, "load_level", {"level_path": selection.CITY_LEVEL}
        )

    def test_vehicle_selection_retries_until_success(self):
        with mock.patch.object(selection, "_call_selection", side_effect=[False, False, True]) as call, \
                mock.patch.object(selection.time, "monotonic", side_effect=[0.0, 1.0, 2.0]), \
                mock.patch.object(selection.time, "sleep") as sleep:
            selection._select_vehicle(timeout_seconds=10.0, poll_seconds=2.0)
        self.assertEqual(3, call.call_count)
        self.assertEqual([mock.call(2.0), mock.call(2.0)], sleep.call_args_list)

    def test_stop_owned_pie_never_stops_unowned_session(self):
        with mock.patch.object(selection, "_is_pie_running") as running, \
                mock.patch.object(selection.snt, "call") as call:
            selection._stop_owned_pie(False)
        running.assert_not_called()
        call.assert_not_called()

    def test_failure_after_start_still_clears_and_stops_owned_pie(self):
        with mock.patch.object(selection, "_is_pie_running", side_effect=[False, True, False]), \
                mock.patch.object(selection, "_ensure_city_level"), \
                mock.patch.object(selection, "_call_selection", side_effect=[False, True]) as select, \
                mock.patch.object(selection.snt, "call") as call:
            with self.assertRaisesRegex(RuntimeError, "No record-backed building"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))
        self.assertEqual(
            [mock.call("select_first_building"), mock.call("clear_selection")],
            select.call_args_list,
        )
        self.assertEqual("StartPIE", call.call_args_list[0].args[1])
        self.assertEqual("StopPIE", call.call_args_list[-1].args[1])

    def test_start_timeout_after_pie_begins_still_stops_owned_pie(self):
        def call_with_start_timeout(toolset, tool_name, arguments, **kwargs):
            if tool_name == "StartPIE":
                raise TimeoutError("StartPIE response timed out")
            return tool_response(True)

        with mock.patch.object(selection, "_is_pie_running", side_effect=[False, True, False]), \
                mock.patch.object(selection, "_ensure_city_level"), \
                mock.patch.object(selection, "_call_selection", return_value=True) as select, \
                mock.patch.object(selection.snt, "call", side_effect=call_with_start_timeout) as call:
            with self.assertRaisesRegex(TimeoutError, "StartPIE response timed out"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))
        select.assert_called_once_with("clear_selection")
        self.assertEqual(["StartPIE", "StopPIE"], [item.args[1] for item in call.call_args_list])

    def test_stop_owned_pie_reports_when_stop_postcondition_is_still_running(self):
        # _stop_owned_pie runs from a finally block, so it now REPORTS rather than raises
        # (raising there replaced the primary error). The postcondition is still enforced -
        # it surfaces as a diagnostic, and the caller raises it when nothing else failed.
        with mock.patch.object(selection, "_is_pie_running", side_effect=[True, True]), \
                mock.patch.object(selection, "_call_selection", return_value=True), \
                mock.patch.object(selection.snt, "call", return_value=tool_response(True)):
            problems = selection._stop_owned_pie(True)
        self.assertTrue(any("still running" in problem for problem in problems), problems)

    def test_cleanup_failure_alone_is_raised_to_the_caller(self):
        # No primary error: a cleanup-only failure must not be swallowed.
        with mock.patch.object(selection, "_is_pie_running", side_effect=[False, True, True]), \
                mock.patch.object(selection, "_ensure_city_level"), \
                mock.patch.object(selection, "_call_selection", return_value=True), \
                mock.patch.object(selection, "_select_vehicle"), \
                mock.patch.object(selection.time, "sleep"), \
                mock.patch.object(selection.snt, "call", return_value=tool_response(True)), \
                mock.patch.object(selection.snt, "capture_editor_image_to_file", side_effect=["b.png", "v.png"]):
            with self.assertRaisesRegex(RuntimeError, "Owned PIE cleanup failed.*still running"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))

    def test_status_probe_failure_still_attempts_stop_pie(self):
        # The advisory IsPIERunning probe throwing must NOT skip StopPIE for an owned session.
        with mock.patch.object(selection, "_is_pie_running", side_effect=RuntimeError("probe exploded")), \
                mock.patch.object(selection, "_call_selection", return_value=True), \
                mock.patch.object(selection.snt, "call", return_value=tool_response(True)) as call:
            problems = selection._stop_owned_pie(True)
        self.assertIn("StopPIE", [item.args[1] for item in call.call_args_list])
        self.assertTrue(any("probe exploded" in problem for problem in problems), problems)

    def test_clear_failure_does_not_mask_the_primary_error(self):
        # QA repro: building lookup false AND clear_selection false. The primary
        # "No record-backed building" must surface, not the cleanup complaint.
        with mock.patch.object(selection, "_is_pie_running", side_effect=[False, True, False]), \
                mock.patch.object(selection, "_ensure_city_level"), \
                mock.patch.object(selection, "_call_selection", side_effect=[False, False]), \
                mock.patch.object(selection.snt, "call", return_value=tool_response(True)):
            with self.assertRaisesRegex(RuntimeError, "No record-backed building"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))

    def test_stop_pie_failure_does_not_mask_the_primary_error(self):
        def call_with_failing_stop(toolset, tool_name, arguments, **kwargs):
            if tool_name == "StopPIE":
                raise RuntimeError("StopPIE exploded")
            return tool_response(True)

        with mock.patch.object(selection, "_is_pie_running", side_effect=[False, True, False]), \
                mock.patch.object(selection, "_ensure_city_level"), \
                mock.patch.object(selection, "_call_selection", side_effect=[False, True]), \
                mock.patch.object(selection.snt, "call", side_effect=call_with_failing_stop):
            with self.assertRaisesRegex(RuntimeError, "No record-backed building"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))

    def test_existing_pie_is_refused_without_side_effects(self):
        with mock.patch.object(selection, "_is_pie_running", return_value=True), \
                mock.patch.object(selection, "_ensure_city_level") as ensure:
            with self.assertRaisesRegex(RuntimeError, "Refusing"):
                selection.capture_selection_visuals(Path("building.png"), Path("vehicle.png"))
        ensure.assert_not_called()

    def test_repo_path_keeps_defaults_repo_relative(self):
        self.assertEqual(selection.REPO_ROOT / "tools/shots/example.png", selection._repo_path("tools/shots/example.png"))

    def test_repo_path_rejects_absolute_and_traversal_paths(self):
        with self.assertRaisesRegex(ValueError, "repository-relative"):
            selection._repo_path(str(selection.REPO_ROOT / "outside.png"))
        with self.assertRaisesRegex(ValueError, "repository-relative"):
            selection._repo_path("../outside.png")


PLUGIN_PYTHON_DIR = (
    TOOLS_DIR.parent / "sentinal/Plugins/SentinalCityToolset/Content/Python"
)
TOOLSET_MODULE_PATH = PLUGIN_PYTHON_DIR / "sentinal_city_toolset.py"


class FakeUnreal:
    """Minimal stand-in for the editor's `unreal` module, capturing log output."""

    def __init__(self):
        self.logs = []
        self.warnings = []

    def log(self, message):
        self.logs.append(message)

    def log_warning(self, message):
        self.warnings.append(message)


def load_toolset_module(module_environment):
    """Import sentinal_city_toolset fresh under a controlled import environment.

    Mapping a name to None in sys.modules makes `import <name>` raise ImportError, which is
    how the in-editor dependency failure is simulated without touching the real plugin.
    """
    import importlib.util

    spec = importlib.util.spec_from_file_location(
        "sentinal_city_toolset_under_test", TOOLSET_MODULE_PATH
    )
    module = importlib.util.module_from_spec(spec)
    # Never drop a .pyc into the shipped plugin's Content/Python directory.
    previous = sys.dont_write_bytecode
    sys.dont_write_bytecode = True
    try:
        with mock.patch.dict(sys.modules, module_environment, clear=False):
            spec.loader.exec_module(module)
    finally:
        sys.dont_write_bytecode = previous
    return module


class SentinalCityToolsetRegistrationTest(unittest.TestCase):
    def test_in_editor_registry_import_failure_is_reported_not_silent(self):
        fake_unreal = FakeUnreal()
        module = load_toolset_module(
            {"unreal": fake_unreal, "toolset_registry": None, "toolset_registry.registration": None}
        )
        self.assertIsNone(module.SntDebugSelectionToolset)
        self.assertIsNotNone(module._REGISTRY_UNAVAILABLE_CAUSE)

        module.register()

        self.assertEqual([], fake_unreal.logs)
        self.assertEqual(1, len(fake_unreal.warnings), fake_unreal.warnings)
        warning = fake_unreal.warnings[0]
        self.assertIn("NOT registered", warning)
        self.assertIn("Cause:", warning)

    def test_outside_editor_import_stays_quiet(self):
        module = load_toolset_module(
            {"unreal": None, "toolset_registry": None, "toolset_registry.registration": None}
        )
        self.assertIsNone(module.unreal)
        self.assertIsNone(module.SntDebugSelectionToolset)
        # Must neither raise nor require an editor log sink.
        module.register()

    def test_in_editor_toolset_api_failure_is_reported(self):
        # toolset_registry imports fine, but the unreal uclass/ToolsetDefinition API is missing.
        fake_unreal = FakeUnreal()
        fake_registry = mock.MagicMock()
        fake_registry.tool_call = staticmethod(lambda fn: fn)
        fake_registration_module = mock.MagicMock()
        fake_registration_module.Registration = mock.MagicMock()

        module = load_toolset_module(
            {
                "unreal": fake_unreal,
                "toolset_registry": fake_registry,
                "toolset_registry.registration": fake_registration_module,
            }
        )
        # FakeUnreal has no uclass/ToolsetDefinition, so class creation raises and is captured.
        self.assertIsNone(module.SntDebugSelectionToolset)
        self.assertIsNotNone(module._REGISTRY_UNAVAILABLE_CAUSE)

        module.register()

        self.assertEqual(1, len(fake_unreal.warnings), fake_unreal.warnings)
        self.assertIn("NOT registered", fake_unreal.warnings[0])


if __name__ == "__main__":
    unittest.main()
