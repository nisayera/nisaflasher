# nisaflasher — Design

## Warum
Daniel flasht die VCU seines ZT3 Pro (AT32F415) inzwischen öfter. Bisher: ST-Link + Rechner + x3utils. Ziel: ein eigenständiger ESP32-Kasten, der das alleine kann — per Knopf ohne Handy, oder per WLAN-Weboberfläche.

## Ziele
- ESP32 flasht per SWD selbst (Kern aus x3utils-esp32 übernommen, unverändert).
- **Dateispeicher auf dem ESP** (LittleFS): Firmware-Dateien hochladen/runterladen/löschen, eine als **Standard** markieren.
- **Automatische Backups**: vor jedem Schreibvorgang wird der Chip gelesen und als Datei gespeichert (Name mit Datum + Chip-UID). Ist der Chip nicht lesbar, wird nicht geflasht (Ausnahme: explizites Unlock/Rescue).
- **Knopf**: kurz = Backup ziehen; ≥3 s halten = Standard-Datei flashen (inkl. Auto-Backup).
- **RGB-LED** (WS2812): blau = bereit, gelb blinkend = läuft, grün = OK, rot = Fehler (Ergebnis bleibt stehen bis zur nächsten Aktion).
- **Log-Datei** auf dem ESP (rotiert), live in der Oberfläche + Download.
- **Weboberfläche auf Deutsch**, Tabs: Aktionen · Dateien · Log · Einstellungen. Gefährliche Aktionen (Unlock/Rescue, Löschen) mit Extra-Bestätigung.
- WLAN: eigener Hotspot `nisaflasher` (Standard) oder Heim-WLAN; `http://nisaflasher.local`.
- Gehäuse: parametrisches 3D-Modell (OpenSCAD → STL), Board-spezifisch, außen nur Knopf, LED, USB-C und 4–5-Pin-Header (SWCLK, SWDIO, GND, nRST/C45, optional 3V3).

## Nicht-Ziele
- Kein neuer SWD-/Flash-Algorithmus, kein SRAM-Loader.
- Keine Firmware-Erzeugung (x3fw.win-Builds etc. bleiben extern).
- Keine Stromversorgung der VCU über den ESP als Standard.

## Anti-Ziele
- Ein Flash, der ohne gelesenes Backup startet.
- Ein „fertig/grün“, obwohl Verify fehlgeschlagen ist.

## Randbedingungen
- Nur ein 128-KB-Arbeitspuffer (klassischer ESP32 ohne PSRAM). Ablauf daher sequenziell: Chip lesen → Backup-Datei schreiben → Firmware-Datei in Puffer laden → flashen → verify.
- Uhrzeit: im Hotspot keine NTP-Zeit → Browser schickt beim Öffnen seine Uhrzeit; im Heim-WLAN NTP. Ohne Zeit: fortlaufende Nummer im Dateinamen.
- Flash-Aufteilung (4 MB): App ~1,9 MB, LittleFS ~2 MB (≈ 14 Vollimages).
- SWD-Teil ist laut Upstream nicht an echter Hardware getestet → erster Test nur lesen und mit ST-Link-Backup vergleichen.

## Ansätze
1. **Fork x3utils-esp32 und erweitern** — gewählt. Flash-Logik bleibt 1:1 x3utils.
2. Neu schreiben — verworfen (doppelte Arbeit, Risiko bei Flash-Logik).
3. Upstream unverändert nutzen — verworfen (kein Knopf, kein Dateispeicher).

## Offen / Builder-Entscheidungen
- Board-Typ (DevKit/S3/C3) → Pin-Defaults und Gehäusemaße; Pins bleiben in den Einstellungen änderbar.
- UID-Adresse AT32F415: 0x1FFFF7E8 (96 bit) — beim ersten Hardware-Test gegenprüfen; schlägt das Lesen fehl, steht „uid-unbekannt“ im Namen.
