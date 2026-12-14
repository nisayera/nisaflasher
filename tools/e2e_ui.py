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
        def wait_done(): pg.wait_for_function("!document.querySelector('#abort') || document.querySelector('#abort').classList.contains('hide')", timeout=8000); pg.wait_for_timeout(900)

        pg.goto(BASE + "/"); pg.wait_for_timeout(800)
        check("Seite lädt ohne JS-Fehler", not errors)
        check("Ziel im Kopf angezeigt", "AT32F415" in pg.inner_text("body"))
        check("Standard-Button ohne Standard deaktiviert", pg.is_disabled("#flashDef"))
        pg.screenshot(path=f"{OUT}/1_assistent.png", full_page=True)

        # ── Assistent: Fehlerfall mit Tipp
        urllib.request.urlopen(BASE + "/_sim/fail?next=wire")
        pg.click("#wireBtn"); wait_done()
        check("Kabeltest meldet vertauschte Drähte", pg.is_visible("#hint") and "vertauscht" in pg.inner_text("#hint"))
        urllib.request.urlopen(BASE + "/_sim/fail?next=check")
        check("Assistent startet mit 'Verbindung prüfen'", "Verbindung prüfen" in pg.inner_text("#ringTitle"))
        pg.click("#wizGo"); wait_done()
        check("Fehler zeigt Klartext-Tipp", pg.is_visible("#hint") and "Unter Reset" in pg.inner_text("#hint"))
        check("Nach Fehler noch Schritt 1", "Verbindung prüfen" in pg.inner_text("#ringTitle"))
        pg.click('#modeSeg2 button[data-mode="reset"]')
        pg.click("#wizGo"); wait_done()
        check("Schritt 1 geschafft (Modus Unter Reset)", any(o[0] == "check" and o[1] == "reset" for o in state()["ops"]) and "done" in pg.get_attribute("#w1", "class"))
        check("Tipp verschwindet nach Erfolg", not pg.is_visible("#hint"))
        check("Ring zeigt Schritt 2", "Backup ziehen" in pg.inner_text("#ringTitle"))
        pg.evaluate("startOp('wire','','wire')"); wait_done()
        check("Kabeltest OK (Chip antwortet)", any(o[0] == "wire" for o in state()["ops"]) and not pg.is_visible("#hint"))
        pg.click("#wizGo"); wait_done()
        check("Erstbackup angelegt", "/fw/erstbackup_778899aabbcc.bin" in state()["files"])
        check("SHA-256 beim Backup angezeigt", "SHA " in pg.inner_text("#w2s"))
        check("Rollername-Feld ist freigeschaltet", not pg.is_disabled("#scName"))
        pg.fill("#scName", "ZT3 Daniel"); pg.click("#scSave"); pg.wait_for_timeout(500)
        check("Rollername gespeichert", state()["names"].get("778899aabbcc") == "ZT3 Daniel")
        check("Download-Knopf fürs Erstbackup", pg.is_visible("#bkDl") and "erstbackup" in (pg.get_attribute("#bkDl", "href") or ""))
        check("Schritt 3: Ring wartet auf Auswahl", "stock_vcu_1.5.2.bin" in pg.inner_text("#fwPick"))
        with pg.expect_file_chooser() as fc:
            pg.click("#upBtn2")
        fc.value.set_files(files=[{"name": "x3fw_zt3_custom.bin", "mimeType": "application/octet-stream", "buffer": b"\x55" * 131072}])
        pg.wait_for_timeout(800)
        check("Hochgeladene Firmware ist ausgewählt", "on" in (pg.locator("#fwPick .opt", has_text="x3fw_zt3_custom.bin").get_attribute("class") or ""))
        check("Ring zeigt 'Flashen'", "Flashen" in pg.inner_text("#ringTitle"))
        pg.screenshot(path=f"{OUT}/1b_assistent_bereit.png", full_page=True)
        dialogs.append(True)
        pg.click("#wizGo"); wait_done()
        check("Assistent flasht gewählte Datei", any(o[0] == "flashFull" and o[2] == "/fw/x3fw_zt3_custom.bin" for o in state()["ops"]))
        check("Checkliste nach dem Flashen", pg.is_visible("#after") and "Fertig" in pg.inner_text("#ringTitle"))
        pg.screenshot(path=f"{OUT}/1c_assistent_fertig.png", full_page=True)
        n_erst = [f for f in state()["files"] if "erstbackup" in f]
        check("Erstbackup wurde nicht überschrieben (genau eins)", len(n_erst) == 1)
        check("Zurück auf Erstbackup ist aktiv", not pg.is_disabled("#restore"))
        dialogs.append(True)
        pg.click("#restore"); wait_done()
        check("Restore flasht das Erstbackup", any(o[0] == "flashFull" and o[2] == "/fw/erstbackup_778899aabbcc.bin" for o in state()["ops"]))
        pg.set_input_files("#up", files=[{"name": "erstbackup_fake.bin", "mimeType": "application/octet-stream", "buffer": b"\x00" * 10}])
        pg.wait_for_timeout(600)
        check("Upload als erstbackup_ abgelehnt", "reserviert" in toast())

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

        # ── Zip-Import (x3fw.win / kasai)
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import make_test_zip as mz
        payload = mz.fake_payload()
        pg.set_input_files("#up", files=[{"name": "x3fw.win__kasai.rip_26-12-14-16-27.zip", "mimeType": "application/zip", "buffer": mz.make_zip(payload)}])
        pg.wait_for_timeout(1200)
        check("Zip wird entpackt und hochgeladen", "zt3_vcu_" in pg.inner_text("#fileList") and "_slot0.bin" in pg.inner_text("#fileList"))
        check("Toast nennt Modell und Entschlüsselung", "ZT3 VCU" in toast() and "entschlüsselt" in toast())
        zname = [n for n in state()["files"] if "zt3_vcu_" in n]
        check("Hochgeladene Datei ist genau das entschlüsselte Slot 0", len(zname) == 1 and urllib.request.urlopen(BASE + "/api/file?name=" + zname[0].split("/")[-1]).read() == payload)
        pg.set_input_files("#up", files=[{"name": "FIRM.bin.enc", "mimeType": "application/octet-stream", "buffer": b"\x57\x16" * 29300}])
        pg.wait_for_timeout(400)
        check(".enc-Datei wird mit Hinweis abgelehnt", "verschlüsselte" in toast() and "FIRM.bin.enc" not in pg.inner_text("#fileList"))
        pg.set_input_files("#up", files=[{"name": "kaputt.zip", "mimeType": "application/zip", "buffer": mz.make_zip(payload, tamper_md5=True)}])
        pg.wait_for_timeout(600)
        check("Zip mit falscher Prüfsumme wird abgelehnt", "Prüfsumme" in toast())
        pg.set_input_files("#up", files=[{"name": "mcu.zip", "mimeType": "application/zip", "buffer": mz.make_zip(payload, board="x3_MCU_AT32", vtype="MCU")}])
        pg.wait_for_timeout(600)
        check("MCU-Zip wird abgelehnt", "nur die VCU" in toast())
        pg.set_input_files("#up", files=[{"name": "falsch.zip", "mimeType": "application/zip", "buffer": mz.make_zip(mz.fake_payload(banner=b"SCOOTER_VCU_xxG3"))}])
        pg.wait_for_timeout(600)
        check("Zip mit falschem Banner wird abgelehnt", "passt nicht" in toast())
        # Roh umbenannte .enc-Daten (verschlüsselt, richtige Größe) → Gerät lehnt Flash ab
        enc_raw = mz.tea_encrypt(payload)
        pg.set_input_files("#up", files=[{"name": "umbenannt.bin", "mimeType": "application/octet-stream", "buffer": enc_raw}])
        pg.wait_for_timeout(600)
        bad = json.load(urllib.request.urlopen(urllib.request.Request(BASE + "/api/op", data=json.dumps({"kind": "flashSlot0", "mode": "normal", "file": "umbenannt.bin"}).encode(), headers={"Content-Type": "application/json"})))
        check("Verschlüsselte Rohdatei wird beim Flashen vom Gerät abgelehnt", bad.get("ok") is False and "Startvektor" in bad.get("why", ""))

        # Hängende „läuft“-Anzeige (verpasstes done-Ereignis) heilt sich selbst
        pg.evaluate("setBusy(true)")
        check("Test-Voraussetzung: Seite zeigt 'läuft'", "läuft" in pg.inner_text("#sstate"))
        pg.wait_for_timeout(3800)
        check("Hängendes 'läuft' wird vom Gerätestatus korrigiert", "läuft" not in pg.inner_text("#sstate"))

        pg.wait_for_timeout(1200)
        check("Prüfsumme je Datei", "SHA " in pg.locator("#fileList li", has_text="stock_vcu_1.5.2.bin").inner_text())
        check("Firmware-Version aus Datei erkannt", "ZT3 VCU 1.5.2" in pg.locator("#fileList li", has_text="stock_vcu_1.5.2.bin").inner_text())
        check("Rollername bei Backups sichtbar", "ZT3 Daniel" in pg.locator("#fileList li", has_text="erstbackup_").inner_text())
        check("Identische Dateien werden markiert", "gleich wie" in pg.inner_text("#fileList"))
        row = pg.locator("#fileList li", has_text="custom_zt3.bin")
        row.locator('[title="Als Standard"]').click(); pg.wait_for_timeout(500)
        check("Standard gesetzt (Gerät)", state()["default"] == "/fw/custom_zt3.bin")
        pg.screenshot(path=f"{OUT}/2_dateien.png", full_page=True)

        tab("t-pro")
        check("Standard im Profi-Tab angezeigt", "custom_zt3.bin" in pg.inner_text("#defName"))
        check("Standard-Button aktiv", not pg.is_disabled("#flashDef"))
        pg.click('#modeSeg button[data-mode="normal"]')
        before = len(state()["ops"])
        dialogs.append(False)
        pg.click("#flashDef"); pg.wait_for_timeout(400)
        check("Abbrechen im Bestätigungsdialog flasht nicht", len(state()["ops"]) == before)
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
        check("Backups erscheinen in der Liste", pg.locator("#fileList li", has_text="backup_").count() >= 3)

        dialogs.append(True)
        pg.locator("#fileList li", has_text="custom_zt3.bin").locator('[title="Löschen"]').click(); pg.wait_for_timeout(600)
        st = state()
        check("Löschen entfernt Datei", "/fw/custom_zt3.bin" not in st["files"])
        check("Löschen der Standard-Datei setzt Standard zurück", st["default"] == "")
        tab("t-pro")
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

        tab("t-pro")
        pg.wait_for_timeout(400)
        check("Log-Datei im Profi-Tab", "backup" in pg.inner_text("#logFile").lower())
        pg.screenshot(path=f"{OUT}/4_profi.png", full_page=True)

        tab("t-set")
        check("Einstellungen geladen (SWCLK 18)", pg.input_value("#pinClk") == "18")
        check("Version in den Einstellungen", "v1.0.0" in pg.inner_text("#verNow"))
        pg.set_input_files("#otaFile", files=[{"name": "nisaflasher-esp32dev-merged.bin", "mimeType": "application/octet-stream", "buffer": b"\xE9" * 200000}])
        pg.wait_for_timeout(300)
        check("OTA: merged-Datei wird im Browser abgelehnt", "komplette" in toast() and not state()["ota"])
        pg.set_input_files("#otaFile", files=[{"name": "klein.bin", "mimeType": "application/octet-stream", "buffer": b"\xE9" * 500}])
        pg.wait_for_timeout(300)
        check("OTA: zu kleine Datei abgelehnt", "Größe" in toast())
        dialogs.append(True)
        pg.set_input_files("#otaFile", files=[{"name": "fremd.bin", "mimeType": "application/octet-stream", "buffer": b"\xE9" * 200000}])
        pg.wait_for_timeout(800)
        check("OTA: Datei ohne App-Kennung vom Gerät abgelehnt", "App-Image" in toast() and not state()["ota"])
        img = bytearray(200000); img[0] = 0xE9; img[0x20:0x24] = bytes([0x32, 0x54, 0xCD, 0xAB])
        dialogs.append(False)
        pg.set_input_files("#otaFile", files=[{"name": "nisaflasher-esp32dev-firmware.bin", "mimeType": "application/octet-stream", "buffer": bytes(img)}])
        pg.wait_for_timeout(500)
        check("OTA: Abbrechen im Dialog lädt nichts hoch", not state()["ota"])
        dialogs.append(True)
        pg.set_input_files("#otaFile", files=[{"name": "nisaflasher-esp32dev-firmware.bin", "mimeType": "application/octet-stream", "buffer": bytes(img)}])
        pg.wait_for_timeout(6500)
        check("OTA: gültiges Update angenommen", state()["ota"] == [200000])
        tab("t-set"); pg.wait_for_timeout(500)
        check("OTA: Seite zeigt neue Version", "v1.0.1" in pg.inner_text("#verNow"))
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
        pg.set_viewport_size({"width": 1280, "height": 900}); tab("t-wiz")
        pg.screenshot(path=f"{OUT}/6_desktop.png", full_page=True)
        b.close()
finally:
    sim.terminate()

failed = [n for n, ok in checks if not ok]
print(f"\n{len(checks) - len(failed)}/{len(checks)} bestanden")
sys.exit(1 if failed else 0)
