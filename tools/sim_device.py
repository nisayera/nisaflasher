#!/usr/bin/env python3
"""nisaflasher device simulator — serves the real web UI (extracted from
src/web_ui.h) and mimics the ESP32 API + WebSocket events, so the UI can be
tested end-to-end without hardware.

    python3 tools/sim_device.py [port]      → http://127.0.0.1:<port>/
"""
import struct
import asyncio, hashlib, json, os, re, sys, time
from aiohttp import web

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FULL = 131072
TOTAL = 2162688

def load_html():
    s = open(os.path.join(ROOT, "src", "web_ui.h"), encoding="utf-8").read()
    return s[s.index('R"HTML(') + 7 : s.index(')HTML"')]

NAME_RE = re.compile(r"^[A-Za-z0-9._-]{5,48}$")

def sanitize(name):
    n = name[4:] if name.startswith("/fw/") else name
    if not NAME_RE.match(n) or ".." in n or not n.lower().endswith(".bin"):
        return None
    return "/fw/" + n

class Dev:
    def __init__(self):
        self.files = {"/fw/stock_vcu_1.5.2.bin": b"\x11" * FULL}
        self.default = ""
        self.busy = False
        self.last = -1
        self.last_backup = ""
        self.ws = set()
        self.log = []
        self.settings = {"wifi": "ap", "apSsid": "nisaflasher", "apPass": "", "staSsid": "", "staPass": "",
                         "pinClk": 18, "pinDio": 19, "pinRst": 21, "swdUs": 0, "pinBtn": 0, "pinRgb": 2,
                         "ledRgb": "mono", "defMode": "normal", "mcuModels": ["g3", "f3", "zt3"]}
        self.ops = []  # history for tests
        self.uid = ""
        self.fail_next = ""
        self.names = {}
        self.sha = ""
        self.version = "1.0.0"
        self.ota = []

    def free(self):
        return TOTAL - sum(len(v) for v in self.files.values())

    async def emit(self, **e):
        if e.get("type") in ("log", "done"):
            self.log.append(("[OK] " if e.get("ok") else "") + e.get("text", ""))
        for w in list(self.ws):
            try:
                await w.send_str(json.dumps(e))
            except Exception:
                self.ws.discard(w)

D = Dev()

async def run_op(kind, mode, file):
    D.ops.append((kind, mode, file))
    D.busy = True
    try:
        await asyncio.sleep(0.15)
        await D.emit(type="stage", text="Verbinden", phase="Verbinden")
        if D.fail_next == kind:
            D.fail_next = ""
            D.last = 0
            if kind == "wire":
                await D.emit(type="done", ok=False, text="SWCLK und SWDIO sind vertauscht. Die beiden Kabel am VCU-Stecker tauschen.")
                return
            await D.emit(type="done", ok=False, text="Verbindung fehlgeschlagen: SWD: no ACK")
            return
        await D.emit(type="log", text="[swd] IDCODE 0x2BA01477 · AT32F415 (128 KB)")
        D.uid = "778899aabbcc"
        if kind in ("dump", "flashFull", "flashSlot0", "compat"):
            await D.emit(type="stage", text="Backup lesen", phase="Backup lesen")
            for i in range(1, 5):
                await D.emit(type="progress", phase="read", done=i * 32768, total=FULL)
                await asyncio.sleep(0.05)
            first = "/fw/erstbackup_" + D.uid + ".bin"
            name = first if first not in D.files else time.strftime("/fw/backup_%Y%m%d-%H%M%S_", time.gmtime()) + D.uid + "-" + str(len(D.ops)) + ".bin"
            D.files[name] = b"\x22" * FULL
            D.last_backup = name
            D.sha = hashlib.sha256(D.files[name]).hexdigest()
            await D.emit(type="log", text="[backup] gespeichert: " + name)
        if kind in ("flashFull", "flashSlot0"):
            for ph in ("erase", "write", "verify"):
                await D.emit(type="stage", text={"erase": "Löschen", "write": "Schreiben", "verify": "Prüfen"}[ph], phase=ph)
                for i in range(1, 5):
                    await D.emit(type="progress", phase=ph, done=i * 32768, total=FULL)
                    await asyncio.sleep(0.04)
        msg = {"check": "Verbunden: AT32F415 (128 KB) · Chip-ID " + D.uid, "dump": "Backup fertig: " + D.last_backup,
               "flashFull": "Vollimage geflasht und geprüft. Backup: " + D.last_backup,
               "flashSlot0": "Slot 0 geflasht und geprüft. Backup: " + D.last_backup,
               "protectionCheck": "NOT read-protected — flash is readable.",
               "wire": "Kabel in Ordnung: Der Chip antwortet. Chip-ID " + D.uid + ".", "rescue": "FAP cleared.", "compat": "SHU-kompatible Firmware geflasht und geprüft."}.get(kind, "ok")
        D.last = 1
        await D.emit(type="done", ok=True, text=msg)
        await asyncio.sleep(0.25)  # like the real device: "done" is sent a moment BEFORE busy() drops (buffer release)
    finally:
        D.busy = False

async def index(req):
    return web.Response(text=load_html(), content_type="text/html")

async def ws_handler(req):
    w = web.WebSocketResponse()
    await w.prepare(req)
    D.ws.add(w)
    async for _ in w:
        pass
    D.ws.discard(w)
    return w

async def status(req):
    return web.json_response({"busy": D.busy, "target": "AT32F415 (128 KB)", "lastResult": D.last,
                              "lastBackup": D.last_backup, "uid": D.uid, "default": D.default, "free": D.free(),
                              "total": TOTAL, "timeSet": True, "version": D.version,
                              "scooterName": D.names.get(D.uid, ""), "sha": D.sha})

async def files_get(req):
    return web.json_response({"files": [{"name": k, "size": len(v)} for k, v in sorted(D.files.items())],
                              "default": D.default, "free": D.free(), "total": TOTAL})

async def files_post(req):
    if D.busy:
        return web.json_response({"ok": False, "why": "Gerät beschäftigt — Upload abgelehnt."}, status=400)
    reader = await req.multipart()
    part = await reader.next()
    if part is None:
        return web.json_response({"ok": False, "why": "Keine Datei empfangen."}, status=400)
    path = sanitize(part.filename or "")
    if not path:
        return web.json_response({"ok": False, "why": "Ungültiger Dateiname."}, status=400)
    if os.path.basename(path).lower().startswith(("backup_", "erstbackup_")):
        return web.json_response({"ok": False, "why": "Namen mit backup_ sind reserviert."}, status=400)
    if path in D.files:
        return web.json_response({"ok": False, "why": "Datei existiert schon."}, status=400)
    data = await part.read()
    if not data:
        return web.json_response({"ok": False, "why": "Leere Datei."}, status=400)
    if len(data) > FULL:
        return web.json_response({"ok": False, "why": "Datei größer als 128 KB."}, status=400)
    D.files[path] = data
    return web.json_response({"ok": True, "name": path})

async def file_get(req):
    p = sanitize(req.query.get("name", ""))
    if not p or p not in D.files:
        return web.Response(status=404, text="nicht gefunden")
    return web.Response(body=D.files[p], content_type="application/octet-stream")

async def delete(req):
    j = await req.json()
    p = sanitize(j.get("name", ""))
    if not p or p not in D.files:
        return web.json_response({"ok": False, "why": "Löschen fehlgeschlagen"})
    del D.files[p]
    if D.default == p:
        D.default = ""
    return web.json_response({"ok": True})

async def set_default(req):
    j = await req.json()
    n = j.get("name", "")
    if not n:
        D.default = ""
        return web.json_response({"ok": True})
    p = sanitize(n)
    if not p or p not in D.files:
        return web.json_response({"ok": False, "why": "Datei nicht gefunden"})
    D.default = p
    return web.json_response({"ok": True})

async def op(req):
    j = await req.json()
    kind, mode, file = j.get("kind"), j.get("mode", "normal"), j.get("file", "")
    if D.busy:
        return web.json_response({"ok": False, "why": "Es läuft bereits ein Vorgang."})
    if kind in ("flashFull", "flashSlot0"):
        p = sanitize(file)
        if not p or p not in D.files:
            return web.json_response({"ok": False, "why": "Datei nicht gefunden"})
        n = len(D.files[p])
        if (kind == "flashFull") != (n == FULL):
            return web.json_response({"ok": False, "why": "Dateigröße passt nicht"})
        if kind == "flashSlot0":  # mirrors nisa_logic.cpp slot0HeadCheck
            d = D.files[p]
            sp, rv = struct.unpack("<II", d[:8]) if len(d) >= 8 else (0, 0)
            if not (0x20000000 <= sp <= 0x20030000 and rv & 1 and 0x08001000 <= rv < 0x08010000):
                return web.json_response({"ok": False, "why": "Das sieht nicht wie ein Slot-0-Image aus (kein gültiger Startvektor)."})
    D.busy = True
    asyncio.get_event_loop().create_task(run_op(kind, mode, file))
    return web.json_response({"ok": True})

async def fileinfo(req):
    p = sanitize(req.query.get("name", ""))
    if not p or p not in D.files:
        return web.Response(status=404, text="nicht gefunden")
    if D.busy:
        return web.json_response({"busy": True})
    d = D.files[p]
    j = {"size": len(d), "sha": hashlib.sha256(d).hexdigest(), "kind": "full" if len(d) == FULL else "slot0"}
    if "stock" in p:
        j["ident"] = "ZT3 VCU 1.5.2 (Original)"
    m = re.search(r"_([0-9a-f]{12})\.bin$", p)
    if m:
        j["uid"] = m.group(1)
        j["scooter"] = D.names.get(m.group(1), "")
    return web.json_response(j)

async def scooters(req):
    uids = []
    for k in sorted(D.files):
        m = re.search(r"/(?:erst)?backup_.*?([0-9a-f]{12})\.bin$", k)
        if m and m.group(1) not in uids:
            uids.append(m.group(1))
    if D.uid and D.uid not in uids:
        uids.append(D.uid)
    return web.json_response({"scooters": [{"uid": u, "name": D.names.get(u, ""),
                              "first": "/fw/erstbackup_" + u + ".bin" in D.files, "files": 1} for u in uids]})

async def scooter_set(req):
    j = await req.json()
    uid, name = j.get("uid", ""), (j.get("name", "") or "").strip()
    if not re.fullmatch(r"[0-9a-f]{12}", uid):
        return web.json_response({"ok": False, "why": "Ungültige Chip-ID"})
    if not name:
        D.names.pop(uid, None)
    elif len(name.encode()) > 32:
        return web.json_response({"ok": False, "why": "Name: 1–32 Zeichen, keine Steuerzeichen"})
    else:
        D.names[uid] = name
    return web.json_response({"ok": True})

async def ota(req):
    if D.busy:
        return web.json_response({"ok": False, "why": "Gerät beschäftigt — Update abgelehnt."}, status=400)
    reader = await req.multipart()
    part = await reader.next()
    if part is None:
        return web.json_response({"ok": False, "why": "Keine Datei empfangen."}, status=400)
    data = await part.read()
    if len(data) < 0x24 or data[0] != 0xE9:
        return web.json_response({"ok": False, "why": "Das ist keine ESP-Firmware (falscher Anfang)."}, status=400)
    if data[0x20:0x24] != bytes([0x32, 0x54, 0xCD, 0xAB]):
        return web.json_response({"ok": False, "why": "Das ist kein App-Image (vermutlich die komplette …-merged.bin). Nimm die Datei …-firmware.bin."}, status=400)
    D.ota.append(len(data))
    D.version = "1.0.1"
    return web.json_response({"ok": True, "version": D.version})

async def settings_get(req):
    return web.json_response(D.settings)

async def settings_post(req):
    j = await req.json()
    D.settings.update({k: v for k, v in j.items() if k in D.settings})
    return web.json_response({"ok": True})

async def ok(req):
    return web.json_response({"ok": True})

async def logtxt(req):
    return web.Response(text="\n".join(D.log), content_type="text/plain")

def app():
    a = web.Application(client_max_size=4 * 1024 * 1024)
    a.add_routes([web.get("/", index), web.get("/ws", ws_handler), web.get("/api/status", status),
                  web.get("/api/files", files_get), web.post("/api/files", files_post),
                  web.get("/api/file", file_get), web.get("/api/fileinfo", fileinfo), web.get("/api/scooters", scooters),
                  web.post("/api/scooter", scooter_set), web.post("/api/ota", ota), web.post("/api/delete", delete),
                  web.post("/api/default", set_default), web.post("/api/op", op),
                  web.get("/api/settings", settings_get), web.post("/api/settings", settings_post),
                  web.post("/api/time", ok), web.post("/api/abort", ok), web.get("/api/log.txt", logtxt),
                  web.get("/_sim/fail", lambda r: (setattr(D, "fail_next", r.query.get("next", "")), web.json_response({"ok": True}))[1]),
                  web.get("/_sim/state", lambda r: web.json_response({"ops": D.ops, "default": D.default,
                          "files": sorted(D.files), "settings": D.settings, "names": D.names, "ota": D.ota}))])
    return a

if __name__ == "__main__":
    web.run_app(app(), host="127.0.0.1", port=int(sys.argv[1]) if len(sys.argv) > 1 else 8765, print=None)
