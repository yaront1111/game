"""Narrow Remote Control helpers for editor-only content authoring."""

import json
import os
import urllib.error
import urllib.request

import snt


REMOTE_SETTINGS = "/Script/RemoteControlCommon.Default__RemoteControlSettings"
REMOTE_PORT = int(os.environ.get("SNT_REMOTE_CONTROL_PORT", "30010"))
REMOTE_CALL_URL = f"http://127.0.0.1:{REMOTE_PORT}/remote/object/call"


def _set_remote_calls_allowed(allowed):
    snt.set_props(
        REMOTE_SETTINGS,
        {"bAllowAnyRemoteFunctionCall": bool(allowed)},
    )


def _call_object(object_path, function_name, parameters):
    payload = json.dumps(
        {
            "objectPath": object_path,
            "functionName": function_name,
            "parameters": parameters,
            "generateTransaction": True,
        }
    ).encode("utf-8")
    request = urllib.request.Request(
        REMOTE_CALL_URL,
        data=payload,
        headers={"Content-Type": "application/json"},
        method="PUT",
    )
    try:
        with urllib.request.urlopen(request, timeout=10) as response:
            if response.status != 200:
                raise RuntimeError(
                    f"Remote Control returned HTTP {response.status}"
                )
    except (OSError, urllib.error.URLError) as error:
        raise RuntimeError(
            f"Remote Control call failed: {function_name} on {object_path}: {error}"
        ) from error


def set_no_collision(component_path):
    """Apply both the NoCollision runtime mode and named profile, fail-closed."""
    if not component_path or not component_path.startswith("/"):
        raise ValueError("component_path must be an absolute Unreal object path")
    try:
        _set_remote_calls_allowed(True)
        _call_object(
            component_path,
            "SetCollisionEnabled",
            {"NewType": "NoCollision"},
        )
        _call_object(
            component_path,
            "SetCollisionProfileName",
            {"InCollisionProfileName": "NoCollision", "bUpdateOverlaps": False},
        )
    finally:
        _set_remote_calls_allowed(False)
