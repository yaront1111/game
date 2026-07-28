"""Capture the current editor/PIE frame to disk (base64 decoded out of agent context).
Usage: python tools/capture_now.py <label>"""
import importlib.util, os, base64, sys

TOOLS = r"D:\projexts\sentinal\tools"
spec = importlib.util.spec_from_file_location("snt", os.path.join(TOOLS, "snt.py"))
snt = importlib.util.module_from_spec(spec); spec.loader.exec_module(snt)
APP = snt.APP
OUTDIR = r"C:\Users\Yaron\AppData\Local\Temp\claude\D--projexts-sentinal\a5b2a4d6-9970-42b0-91e8-c9c2111e21cd\scratchpad"

label = sys.argv[1] if len(sys.argv) > 1 else "shot"
out = os.path.join(OUTDIR, label + ".png")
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
