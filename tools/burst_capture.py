"""Burst-capture the editor/PIE frame N times so a human can interact freely while we grab
the transient hover ring + the persistent selected ring. base64 decoded to disk (out of context).
Usage: python tools/burst_capture.py [N] [gap_seconds]"""
import importlib.util, os, base64, time, sys

TOOLS = r"D:\projexts\sentinal\tools"
spec = importlib.util.spec_from_file_location("snt", os.path.join(TOOLS, "snt.py"))
snt = importlib.util.module_from_spec(spec); spec.loader.exec_module(snt)
APP = snt.APP
OUTDIR = r"C:\Users\Yaron\AppData\Local\Temp\claude\D--projexts-sentinal\a5b2a4d6-9970-42b0-91e8-c9c2111e21cd\scratchpad"

N = int(sys.argv[1]) if len(sys.argv) > 1 else 12
GAP = float(sys.argv[2]) if len(sys.argv) > 2 else 2.0


def extract(res):
    val = snt.rv(res)
    if isinstance(val, dict):
        b = val.get("data") or (val.get("image") or {}).get("data")
        if b:
            return b
    for c in res.get("content", []):
        if c.get("type") == "image" and c.get("data"):
            return c["data"]
    return None


for i in range(N):
    try:
        res = snt.call(APP, "CaptureEditorImage", {}, timeout=60)
        b64 = extract(res)
        if b64:
            open(os.path.join(OUTDIR, "h32_burst_%02d.png" % i), "wb").write(base64.b64decode(b64))
            print("frame %02d ok" % i)
        else:
            print("frame %02d no image" % i)
    except Exception as e:
        print("frame %02d err %s" % (i, e))
    time.sleep(GAP)

print("BURST_DONE")
