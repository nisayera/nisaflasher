# nisaflasher Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** x3utils-esp32 zu „nisaflasher“ erweitern: Dateispeicher, Auto-Backup, Knopf, RGB-LED, Log-Datei, deutsche Weboberfläche, Gehäuse.

**Architecture:** Flash-Kern (`swd`, `at32`, `fw_ident`) bleibt unverändert. Neu: reine Logik in `nisa_logic` (host-getestet), Dateien in `storage` (LittleFS), Knopf/LED in `panel`. `x3_ops` arbeitet mit Dateinamen statt Upload-Puffer. `main.cpp` bekommt neue Routen.

**Tech Stack:** Arduino-ESP32 (PlatformIO, espressif32), ESPAsyncWebServer, ArduinoJson 7, LittleFS, `rgbLedWrite`/`neopixelWrite` (Core-eingebaut), OpenSCAD.

**Spec:** `docs/superpowers/specs/2026-12-12-nisaflasher-design.md`

## Global Constraints
- Kein Schreibvorgang ohne vorher gespeichertes Backup (außer Rescue).
- `done ok=true` nur nach erfolgreichem Verify.
- UI-Texte Deutsch. SSID/mDNS: `nisaflasher`, AP-Passwort Standard `nisaflasher` (≥ 8 Zeichen).
- Vollimage = exakt 131072 Bytes; Slot-0 = 1…126976 Bytes.
- Backup-Dateien: `/fw/backup_YYYYMMDD-HHMMSS_<uid12>.bin`, ohne Zeit `/fw/backup_n<seq>_<uid12>.bin`.
- Log: `/log.txt`, bei > 64 KB → umbenennen in `/log.old.txt`.

## Review Focus
1. Dateisystem voll beim Auto-Backup → Flash muss abbrechen, Chip unberührt (Test in Task 3: `saveFile` meldet false bei zu wenig Platz → ops bricht ab).
2. Knopf lang gedrückt ohne Standard-Datei → rote LED + Log, nichts passiert (Task 4).
3. Upload während laufender Operation → abgelehnt (Task 5).
4. Dateiname mit `/`, `..` oder > 48 Zeichen → abgelehnt (Task 2 `sanitizeName`).
5. Standard-Datei gelöscht → Standard wird zurückgesetzt (Task 3).

---

### Task 1: Rebrand, Partitionen, Pins
**Files:** Modify `platformio.ini`, `src/config.h`, `src/main.cpp`; Create `partitions_nisa.csv`
- [ ] Partitionen 4 MB: nvs 0x9000/0x5000, phy_init, factory app 0x10000 Größe 0x1E0000, littlefs (subtype spiffs) Rest. `board_build.partitions = partitions_nisa.csv`, `board_build.filesystem = littlefs` in allen envs.
- [ ] `config.h`: `PIN_BUTTON_DEFAULT` (esp32dev 0, S3 0, C3 9 — BOOT-Taste), `PIN_RGB_DEFAULT` (esp32dev 25, S3 48, C3 8), AP/mDNS `nisaflasher`.
- [ ] Verify: `pio run -e esp32dev` (lokal oder CI) baut. Commit.

### Task 2: Reine Logik (host-getestet)
**Files:** Create `src/nisa_logic.h/.cpp`, `host_test/test_logic.cpp`
**Produces:**
- `enum class ImageKind {full, slot0, invalid}; ImageKind classifyImage(uint32_t size);`
- `String backupFileName(int64_t epoch /*<=0 = unbekannt*/, uint32_t seq, const uint32_t uid[3] /*nullptr = unbekannt*/);`
- `bool sanitizeName(const String &in, String &out);` → `/fw/<name>`, nur `[A-Za-z0-9._-]`, ≤ 48, Endung `.bin`
- `enum class Press {none, shortPress, longPress}; Press classifyPress(uint32_t heldMs);` short 50–1499 ms, long ≥ 3000 ms, dazwischen none
- `enum class LedState {idle, busy, ok, error, noWifiClient}; uint32_t ledColor(LedState, uint32_t nowMs);` → 0xRRGGBB; busy blinkt 2 Hz gelb/aus
- [ ] Tests: `classifyImage(131072)==full`, `(4096)==slot0`, `(0)==invalid`, `(131073)==invalid`; `backupFileName(1765560000,0,uid)` == `"/fw/backup_20251212-172000_<uid12>.bin"` (uid12 = letzte 12 Hex-Stellen); epoch 0 → `backup_n7_…`; uid nullptr → `uid-unbekannt`; `sanitizeName("../x.bin")==false`, `("stock 1.5.2.bin")==false`, `("stock_1.5.2.bin")` → `/fw/stock_1.5.2.bin`; Press-Grenzen 49/50/1499/1500/2999/3000; busy bei 0 ms gelb, bei 250 ms 0.
- [ ] Run `g++ … test_logic.cpp ../src/nisa_logic.cpp && ./t` → FAIL, dann implementieren → PASS. Commit.

### Task 3: Speicher (`storage`)
**Files:** Create `src/storage.h/.cpp`
**Produces:** `bool storageBegin(); struct FileInfo{String name; uint32_t size;}; std::vector<FileInfo> listFirmware(); bool saveFile(const String&, const uint8_t*, uint32_t, String &err); bool loadFile(const String&, uint8_t *dst, uint32_t cap, uint32_t &len, String &err); bool removeFile(const String&); String defaultFile(); void setDefaultFile(const String&); void logLine(const String&); uint32_t freeBytes(); uint32_t nextSeq();`
- [ ] `saveFile` prüft `freeBytes() >= len + 4096` vorher, schreibt erst nach `.tmp`, dann rename. `removeFile` setzt Standard zurück, wenn betroffen. Standard + Seq in NVS (`nisa`).
- [ ] Build grün. Commit.

### Task 4: Ops mit Dateien + Knopf/LED
**Files:** Modify `src/x3_ops.h/.cpp`, `src/at32.*` (nur `readUid`), Create `src/panel.h/.cpp`
**Consumes:** Task 2/3. **Produces:** `bool X3Ops::request(OpKind, OpMode, const String &mcuModel, const String &file, String &why); String X3Ops::lastBackupFile();` `bool At32::readUid(uint32_t out[3]);` (0x1FFFF7E8) · `void panelBegin(int btnPin, int rgbPin); void panelTick(bool busy, int lastResult /*-1 none,0 err,1 ok*/); Press panelTakePress();`
- [ ] `runDump`: nach Lesen → `saveFile(backupFileName(...))`, Fehler beim Speichern = `done ok=false`.
- [ ] `runFlash(file)`: connect → dump (wie oben) → speichern (sonst Abbruch, nichts geschrieben) → `loadFile(file)` → Größe via `classifyImage` gegen Op-Art → erase/program/verify. `runCompat` speichert sein Backup ebenso als Datei.
- [ ] `loop()`: `panelTakePress()` short → dump, long → flashFull/Slot0 je nach Standard-Datei, ohne Standard → Log „Keine Standard-Datei“ + rot. Modus = gespeicherter Standard-Modus.
- [ ] Alle `log()`-Zeilen zusätzlich `logLine()`. Build grün. Commit.

### Task 5: HTTP-API
**Files:** Modify `src/main.cpp`
- [ ] `GET /api/files` → `{files:[{name,size}],default,free}`; `POST /api/files` multipart streamt direkt in LittleFS (abgelehnt wenn `ops.busy()` oder Name ungültig); `GET /api/file?name=` Download; `POST /api/delete {name}`; `POST /api/default {name}`; `POST /api/time {epoch}` → `settimeofday` falls noch keine Zeit; `GET /api/log.txt`; `POST /api/op` nimmt zusätzlich `file`. Settings bekommen `pinBtn`, `pinRgb`, `defMode`. Alte `/api/upload` und `/api/backup.bin` entfallen.
- [ ] NTP (`configTime`) im STA-Modus. Build grün. Commit.

### Task 6: Weboberfläche (Deutsch)
**Files:** Rewrite `src/web_ui.h`
- [ ] Kopf: Status (Ziel, beschäftigt, freier Speicher). Tabs: **Aktionen** (Modus-Wahl, Verbindung prüfen, Backup, Standard flashen, Datei flashen (Auswahl), Leseschutz prüfen, SHU-kompatibel, Unlock/Rescue mit Eingabe „LÖSCHEN“), Fortschritt + Live-Log · **Dateien** (Liste, Upload, Download, Löschen mit Bestätigung, ★ Standard) · **Log** (letzte Zeilen + Download) · **Einstellungen** (WLAN, Pins inkl. Knopf/LED, SWD-Takt, Standard-Modus). Sendet beim Laden `/api/time`.
- [ ] Mobile-Check im Browser (Viewport 375 px) über eine Mock-Version mit Fake-API. Commit.

### Task 7: Gehäuse
**Files:** Create `case/nisaflasher_case.scad`, `case/*.stl`
- [ ] Parametrisch (Board-L/B/H, USB-Position, Header-Pins 5×2,54 mm, 12-mm-Taster, 5-mm-LED-Fenster/Lichtleiter, Schnapp-/Schraubdeckel M2). Maße erst nach Board-Antwort. STL via `openscad -o`. Render-Bild prüfen. Commit.

### Task 8: Abschluss
- [ ] README (Deutsch, Verdrahtung, erster Test: nur lesen + mit ST-Link-Backup vergleichen `cmp`), host-Tests in CI, Push Branch `nisaflasher`, CI-Build grün prüfen.
