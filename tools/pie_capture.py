"""Capture the PIE ortho play frame (StartPIE -> CaptureEditorImage -> StopPIE), b64 -> disk.
CaptureViewport renders the editor free-cam (wrong for the play frame); CaptureEditorImage shows
the in-viewport PIE play camera. Usage: python tools/pie_capture.py <label>"""
import importlib.util, os, base64, sys

TOOLS = r"D:\projexts\sentinal\tools"
spec = importlib.util.spec_from_file_location("snt", os.path.join(TOOLS, "snt.py"))
snt = importlib.util.module_from_spec(spec); spec.loader.exec_module(snt)
APP = snt.APP
OUTDIR = r"C:\Users\Yaron\AppData\Local\Temp\claude\D--projexts-sentinal\a5b2a4d6-9970-42b0-91e8-c9c2111e21cd\scratchpad"

label = sys.argv[1] if len(sys.argv) > 1 else "pie"
out = os.path.join(OUTDIR, label + ".png")

try:
    if snt.rv(snt.call(APP, "IsPIERunning", {})):
        snt.call(APP, "StopPIE", {})
except Exception as e:
    print("pre-stop:", e)

snt.call(APP, "StartPIE", {"options": {"bSimulate": False, "playMode": "PlayMode_InViewport", "warmupSeconds": 4}}, timeout=180)
res = snt.call(APP, "CaptureEditorImage", {}, timeout=120)
val = snt.rv(res)
b64 = None
if isinstance(val, dict):
    b64 = val.get("data") or (val.get("image") or {}).get("data")
if not b64:
    for c in res.get("content", []):
        if c.get("type") == "image" and c.get("data"):
            b64 = c["data"]; break
if b64:
    open(out, "wb").write(base64.b64decode(b64))
    print("WROTE", out, os.path.getsize(out))
else:
    print("NO IMAGE DATA")
snt.call(APP, "StopPIE", {})
print("done")
