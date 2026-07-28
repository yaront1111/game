import json
import sys
import unittest
from pathlib import Path
from unittest import mock


TOOLS_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS_DIR))

import remote_component_tools as remote  # noqa: E402


class _Response:
    status = 200

    def __enter__(self):
        return self

    def __exit__(self, *_args):
        return False


class RemoteComponentToolsTest(unittest.TestCase):
    def test_set_no_collision_calls_mode_then_profile_and_restores_security(self):
        component = "/Game/Test.Map:PersistentLevel.Actor.Component"
        with mock.patch.object(remote, "_call_object") as call, mock.patch.object(
            remote, "_set_remote_calls_allowed"
        ) as allow:
            remote.set_no_collision(component)
        self.assertEqual([mock.call(True), mock.call(False)], allow.call_args_list)
        self.assertEqual(
            ["SetCollisionEnabled", "SetCollisionProfileName"],
            [item.args[1] for item in call.call_args_list],
        )
        self.assertEqual(
            {"NewType": "NoCollision"},
            call.call_args_list[0].args[2],
        )
        self.assertEqual(
            {
                "InCollisionProfileName": "NoCollision",
                "bUpdateOverlaps": False,
            },
            call.call_args_list[1].args[2],
        )

    def test_set_no_collision_restores_security_after_remote_failure(self):
        with mock.patch.object(
            remote, "_call_object", side_effect=RuntimeError("remote failed")
        ), mock.patch.object(remote, "_set_remote_calls_allowed") as allow:
            with self.assertRaisesRegex(RuntimeError, "remote failed"):
                remote.set_no_collision("/Game/Test.Map:PersistentLevel.Component")
        self.assertEqual([mock.call(True), mock.call(False)], allow.call_args_list)

    def test_set_no_collision_restores_security_after_enable_failure(self):
        with mock.patch.object(
            remote,
            "_set_remote_calls_allowed",
            side_effect=[RuntimeError("enable uncertain"), None],
        ) as allow, mock.patch.object(remote, "_call_object") as call:
            with self.assertRaisesRegex(RuntimeError, "enable uncertain"):
                remote.set_no_collision("/Game/Test.Map:PersistentLevel.Component")
        self.assertEqual([mock.call(True), mock.call(False)], allow.call_args_list)
        call.assert_not_called()

    def test_call_object_sends_transactional_put(self):
        with mock.patch.object(
            remote.urllib.request, "urlopen", return_value=_Response()
        ) as urlopen:
            remote._call_object("/Game/Test.Component", "Function", {"Value": 1})
        request = urlopen.call_args.args[0]
        payload = json.loads(request.data)
        self.assertEqual("PUT", request.method)
        self.assertTrue(payload["generateTransaction"])
        self.assertEqual("/Game/Test.Component", payload["objectPath"])

    def test_rejects_relative_object_path_before_relaxing_security(self):
        with mock.patch.object(remote, "_set_remote_calls_allowed") as allow:
            with self.assertRaisesRegex(ValueError, "absolute Unreal object path"):
                remote.set_no_collision("relative.Component")
        allow.assert_not_called()
