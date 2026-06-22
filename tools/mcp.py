#!/usr/bin/env python3
"""Tiny MCP (streamable-HTTP / SSE) client for the Unreal Editor's official Model Context
Protocol server at http://127.0.0.1:8000/mcp.

The UE server replies to tools/call with text/event-stream and NO Content-Length / chunked
framing, which breaks http.client. So we use a raw socket with `Connection: close` and read
until the response is complete.

Usage:
  python mcp.py rpc <method> ['<json params>']     # raw JSON-RPC (e.g. tools/list)
  python mcp.py call <tool> ['<json args>']        # tools/call <tool> with arguments
  python mcp.py batch <file.json>                   # list of {name,arguments} in one session
"""
import sys, json, uuid, socket

HOST, PORT, PATH = "127.0.0.1", 8000, "/mcp"


def _request(payload, sid=None, timeout=120):
    body = json.dumps(payload).encode("utf-8")
    head = [f"POST {PATH} HTTP/1.1", f"Host: {HOST}:{PORT}",
            "Content-Type: application/json",
            "Accept: application/json, text/event-stream",
            f"Content-Length: {len(body)}"]
    if sid:
        head.append(f"Mcp-Session-Id: {sid}")
    req = ("\r\n".join(head) + "\r\n\r\n").encode("utf-8") + body

    s = socket.create_connection((HOST, PORT), timeout=timeout)
    s.settimeout(timeout)
    s.sendall(req)
    want = payload.get("id")
    buf = b""
    htext = ""
    headers_done = False
    ctype = "application/json"
    clen = None
    result = None
    try:
        while True:
            chunk = s.recv(65536)
            if not chunk:
                break
            buf += chunk
            if not headers_done:
                i = buf.find(b"\r\n\r\n")
                if i == -1:
                    continue
                htext = buf[:i].decode("latin1")
                buf = buf[i + 4:]
                headers_done = True
                low = htext.lower()
                ctype = "text/event-stream" if "text/event-stream" in low else "application/json"
                for h in htext.split("\r\n"):
                    if h.lower().startswith("content-length:"):
                        try:
                            clen = int(h.split(":", 1)[1].strip())
                        except ValueError:
                            clen = None
            if headers_done and ctype == "text/event-stream":
                obj = _scan_sse(buf, want)
                if obj is not None:
                    result = obj
                    break
            elif headers_done and clen is not None and len(buf) >= clen:
                txt = buf[:clen].decode("utf-8", "replace")
                result = json.loads(txt) if txt.strip() else None
                break
    except socket.timeout:
        pass
    finally:
        s.close()

    if result is None and headers_done:
        if ctype == "text/event-stream":
            result = _scan_sse(buf, want, last=True)
        elif buf.strip():
            try:
                result = json.loads(buf.decode("utf-8", "replace"))
            except json.JSONDecodeError:
                result = None

    out_sid = sid
    for h in htext.split("\r\n"):
        if h.lower().startswith("mcp-session-id:"):
            out_sid = h.split(":", 1)[1].strip()
    return out_sid, result


def _scan_sse(buf, want, last=False):
    text = buf.decode("utf-8", "replace")
    found = None
    for line in text.split("\n"):
        line = line.strip("\r")
        if line.startswith("data:"):
            payload = line[5:].strip()
            if not payload:
                continue
            try:
                obj = json.loads(payload)
            except json.JSONDecodeError:
                continue
            if want is None or obj.get("id") == want:
                return obj
            found = obj
    return found if last else None


def open_session():
    sid, _ = _request({"jsonrpc": "2.0", "id": "init", "method": "initialize",
                       "params": {"protocolVersion": "2024-11-05", "capabilities": {},
                                  "clientInfo": {"name": "claude-code", "version": "1"}}})
    _request({"jsonrpc": "2.0", "method": "notifications/initialized"}, sid)
    return sid


def rpc(sid, method, params, timeout=120):
    _, res = _request({"jsonrpc": "2.0", "id": str(uuid.uuid4()),
                       "method": method, "params": params or {}}, sid, timeout)
    return res


def call_tool(sid, name, arguments, timeout=120):
    return rpc(sid, "tools/call", {"name": name, "arguments": arguments or {}}, timeout)


def main(argv):
    if not argv:
        print(__doc__); return 2
    cmd = argv[0]
    sid = open_session()
    if cmd == "rpc":
        params = json.loads(argv[2]) if len(argv) > 2 else {}
        print(json.dumps(rpc(sid, argv[1], params), indent=2))
    elif cmd == "call":
        args = json.loads(argv[2]) if len(argv) > 2 else {}
        print(json.dumps(call_tool(sid, argv[1], args), indent=2))
    elif cmd == "batch":
        spec = json.load(open(argv[1], "r", encoding="utf-8"))
        out = []
        for step in spec:
            out.append({"name": step["name"],
                        "result": call_tool(sid, step["name"], step.get("arguments", {}))})
        print(json.dumps(out, indent=2))
    else:
        print(__doc__); return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
