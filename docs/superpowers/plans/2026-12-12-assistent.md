# nisaflasher Assistent Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Steps use checkbox (`- [ ]`) syntax.

**Goal:** Geführter 4-Schritte-Assistent, Erstbackup pro Chip + „Zurück auf Erstbackup“, Fehler mit Klartext, Builder-Anleitung auf der Webseite.
**Architecture:** Firmware: kleine Erweiterung in `nisa_logic` (Namen), `x3_ops` (UID merken, Erstbackup), `main` (Status). UI: `web_ui.h` neu gegliedert, JS-Logik für Assistent. Tests: host + `tools/e2e_ui.py` gegen `tools/sim_device.py`.
**Spec:** `docs/superpowers/specs/2026-12-12-assistent-design.md`

## Global Constraints
- Erstbackup-Pfad: `/fw/erstbackup_<uid12>.bin`, uid12 = letzte 12 Hex (klein) von uid[1]uid[2].
- Upload darf weder `backup_*` noch `erstbackup_*` anlegen.
- Bestehende Element-IDs der Bedienelemente bleiben, damit Tests weiterlaufen; neue IDs: `#wiz`, `#w1`…`#w4`, `#restore`, `#fwPick`.

## Review Focus
1. Chip ohne lesbare UID → kein Erstbackup, normales Backup (Test: sim uid leer).
2. Zweites Backup desselben Chips überschreibt Erstbackup nicht (Test e2e).
3. Restore ohne Erstbackup für diesen Chip → Knopf deaktiviert.
4. Assistent-Schritt 4 ohne gewählte Firmware → Knopf deaktiviert.
5. Fehlertext ohne bekannte Ursache → generischer Tipp „Log ansehen“.

### Task 1: Namensregeln
- [ ] Test: `firstBackupName(uid)` == `/fw/erstbackup_778899aabbcc.bin`; `uploadNameAllowed("/fw/erstbackup_x.bin") == false`. RED → implement in `nisa_logic` → GREEN. Commit.

### Task 2: Firmware
- [ ] `X3Ops::lastUid()` (String uid12, "" wenn unbekannt), gesetzt in `runCheck` und `saveBackup`.
- [ ] `saveBackup`: existiert `firstBackupName(uid)` nicht → dort speichern, sonst `backupFileName`. Log-Zeile `[backup] Erstbackup angelegt`.
- [ ] `/api/status` + `uid`. Build 3 Boards grün. Commit.

### Task 3: UI + Simulator + E2E
- [ ] Sim: uid, Erstbackup-Logik wie Firmware.
- [ ] UI: Tabs Assistent/Dateien/Profi/Einstellungen; Assistent-Schritte, Skizze (SVG), Restore-Karte, Fehler-Tipps; Profi = bisherige Aktionen + Live-Log + Log-Datei.
- [ ] E2E: bestehende Checks angepasst + Assistent-Durchlauf, Erstbackup bleibt, Restore. Alle grün; Screenshots ansehen. Commit.

### Task 4: Webseite
- [ ] Abschnitt „Firmware bauen“, Glossar, Privatgelände-Hinweis; Screenshot prüfen. Push gh-pages.

### Task 5: Abschluss
- [ ] Images bauen, beide Branches pushen, README-Abschnitt „So flashst du einen ZT3“.
