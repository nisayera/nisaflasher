#!/usr/bin/env python3
"""End-to-end test of the device web UI against tools/sim_device.py.

    python3 tools/e2e_ui.py [outdir]   (starts the simulator itself)
Exit code 0 = all checks passed. Screenshots land in outdir (default /tmp/e2e).
"""
import json, os, subprocess, sys, time, urllib.request
from playwright.sync_api import sync_playwright

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1] if len(sys.argv) > 1 else "/tmp/e2e"
PORT = 8799
BASE = f"http://127.0.0.1:{PORT}"
os.makedirs(OUT, exist_ok=True)

def state():
    return json.load(urllib.request.urlopen(BASE + "/_sim/state"))

checks = []
def check(name, cond):
    checks.append((name, bool(cond)))
    print(("  PASS " if cond else "  FAIL ") + name)

sim = subprocess.Popen([sys.executable, os.path.join(ROOT, "tools", "sim_device.py"), str(PORT)])
try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/status"); break
        except Exception:
            time.sleep(0.1)
    with sync_playwright() as p:
        b = p.chromium.launch()
        ctx = b.new_context(viewport={"width": 390, "height": 844}, device_scale_factor=2)
        pg = ctx.new_page()
        errors = []
        pg.on("pageerror", lambda e: errors.append(str(e)))
        dialogs = []  # queue of answers for confirm/prompt
        def on_dialog(d):
            ans = dialogs.pop(0) if dialogs else True
            if d.type == "prompt":
                d.accept(ans) if ans is not False else d.dismiss()
            else:
                d.accept() if ans else d.dismiss()
        pg.on("dialog", on_dialog)
        def tab(t): pg.click(f'#nav button[data-tab="{t}"]'); pg.wait_for_timeout(250)
        def toast(): return pg.inner_text("#toast")
        def wait_done(): pg.wait_for_function("!document.querySelector('#abort') || document.querySelector('#abort').classList.contains('hide')", timeout=8000); pg.wait_for_timeout(400)

        pg.goto(BASE + "/"); pg.wait_for_timeout(800)
        check("Seite lädt ohne JS-Fehler", not errors)
        check("Ziel im Kopf angezeigt", "AT32F415" in pg.inner_text("body"))
        check("Standard-Button ohne Standard deaktiviert", pg.is_disabled("#flashDef"))
        pg.screenshot(path=f"{OUT}/1_aktionen.png", full_page=True)

        tab("t-files")
        check("Dateiliste zeigt vorhandene Datei", "stock_vcu_1.5.2.bin" in pg.inner_text("#fileList"))
        pg.set_input_files("#up", files=[{"name": "custom_zt3.bin", "mimeType": "application/octet-stream", "buffer": b"\x33" * 131072}])
        pg.wait_for_timeout(700)
        check("Upload gültiger Datei", "custom_zt3.bin" in pg.inner_text("#fileList"))
        pg.set_input_files("#up", files=[{"name": "bad name.bin", "mimeType": "application/octet-stream", "buffer": b"\x00" * 10}])
        pg.wait_for_timeout(300)
        check("Ungültiger Name wird im Browser abgelehnt", "ungültig" in toast().lower() and "bad name.bin" not in pg.inner_text("#fileList"))
        pg.set_input_files("#up", files=[{"name": "backup_fake.bin", "mimeType": "application/octet-stream", "buffer": b"\x00" * 10}])
        pg.wait_for_timeout(600)
        check("backup_-Name wird vom Gerät abgelehnt", "reserviert" in toast() and "backup_fake.bin" not in pg.inner_text("#fileList"))
        pg.set_input_files("#up", files=[{"name": "custom_zt3.bin", "mimeType": "application/octet-stream", "buffer": b"\x44" * 131072}])
        pg.wait_for_timeout(600)
        check("Doppelter Name wird abgelehnt", "existiert" in toast())

        row = pg.locator("#fileList li", has_text="custom_zt3.bin")
        row.locator('[title="Als Standard"]').click(); pg.wait_for_timeout(500)
        check("Standard gesetzt (Gerät)", state()["default"] == "/fw/custom_zt3.bin")
        pg.screenshot(path=f"{OUT}/2_dateien.png", full_page=True)

        tab("t-act")
        check("Standard im Aktionen-Tab angezeigt", "custom_zt3.bin" in pg.inner_text("#defName"))
        check("Standard-Button aktiv", not pg.is_disabled("#flashDef"))
        dialogs.append(False)
        pg.click("#flashDef"); pg.wait_for_timeout(400)
        check("Abbrechen im Bestätigungsdialog flasht nicht", not any(o[0] == "flashFull" for o in state()["ops"]))
        dialogs.append(True)
        pg.click("#flashDef"); pg.wait_for_timeout(300)
        check("Während des Vorgangs: Buttons gesperrt", pg.is_disabled('button[data-op="dump"]'))
        pg.screenshot(path=f"{OUT}/3_laeuft.png", full_page=True)
        wait_done()
        ops = state()["ops"]
        check("Standard-Datei geflasht (Vollimage)", ("flashFull", "normal", "/fw/custom_zt3.bin") in [tuple(o) for o in ops])
        check("Erfolg wird angezeigt", "geprüft" in toast() or "geprüft" in pg.inner_text("#live"))
        check("Fortschritt 100 %", "100%" in (pg.get_attribute("#prog", "style") or ""))

        pg.click('#modeSeg button[data-mode="reset"]')
        pg.click('button[data-op="dump"]'); wait_done()
        check("Backup mit Modus 'Unter Reset'", any(o[0] == "dump" and o[1] == "reset" for o in state()["ops"]))
        tab("t-files")
        check("Backups erscheinen in der Liste", pg.locator("#fileList li", has_text="backup_").count() >= 2)

        dialogs.append(True)
        pg.locator("#fileList li", has_text="custom_zt3.bin").locator('[title="Löschen"]').click(); pg.wait_for_timeout(600)
        st = state()
        check("Löschen entfernt Datei", "/fw/custom_zt3.bin" not in st["files"])
        check("Löschen der Standard-Datei setzt Standard zurück", st["default"] == "")
        tab("t-act")
        check("Standard-Button danach wieder deaktiviert", pg.is_disabled("#flashDef"))

        if pg.locator("details.card").count():
            check("Gefährliche Aktionen sind eingeklappt", not pg.is_visible("#rescue"))
            pg.click("details.card summary")
        dialogs.append("falsch")
        pg.click("#rescue"); pg.wait_for_timeout(300)
        check("Rescue mit falscher Eingabe läuft nicht", not any(o[0] == "rescue" for o in state()["ops"]))
        dialogs.append("LÖSCHEN")
        pg.click("#rescue"); wait_done()
        check("Rescue nach LÖSCHEN", any(o[0] == "rescue" for o in state()["ops"]))

        tab("t-files")
        slot = pg.locator("#fileList li", has_text="stock_vcu_1.5.2.bin")
        dialogs.append(True)
        slot.locator('[title="Flashen"]').click(); wait_done()
        check("Flashen direkt aus der Dateiliste", any(o[0] == "flashFull" and o[2] == "/fw/stock_vcu_1.5.2.bin" for o in state()["ops"]))

        tab("t-log")
        pg.wait_for_timeout(400)
        check("Log-Tab zeigt Einträge", "backup" in pg.inner_text("#logFile").lower())
        pg.screenshot(path=f"{OUT}/4_log.png", full_page=True)

        tab("t-set")
        check("Einstellungen geladen (SWCLK 18)", pg.input_value("#pinClk") == "18")
        pg.select_option("#ledRgb", "rgb")
        pg.fill("#pinRgb", "25")
        pg.screenshot(path=f"{OUT}/5_einstellungen.png", full_page=True)
        dialogs.append(True)
        pg.click("#saveCfg"); pg.wait_for_timeout(500)
        s = state()["settings"]
        check("Einstellungen gespeichert (LED RGB, Pin 25)", s["ledRgb"] == "rgb" and s["pinRgb"] == 25)

        check("Keine JS-Fehler im ganzen Ablauf", not errors)
        if errors: print(errors)
        # desktop view
        pg.set_viewport_size({"width": 1280, "height": 900}); tab("t-act")
        pg.screenshot(path=f"{OUT}/6_desktop.png", full_page=True)
        b.close()
finally:
    sim.terminate()

failed = [n for n, ok in checks if not ok]
print(f"\n{len(checks) - len(failed)}/{len(checks)} bestanden")
sys.exit(1 if failed else 0)
