# nisaflasher

Eigenständiger **ESP32-Flasher für die AT32F415-VCU** der X3-Roller (ZT3 Pro, Max G3, F3/F3 Pro) – ohne PC, ohne ST-LINK.
Bedienung per **Knopf** am Gehäuse oder per **WLAN-Weboberfläche** vom Handy.

Fork von [x3utils-esp32](https://github.com/LukoPuko/x3utils-esp32), das wiederum auf [x3utils](https://github.com/ztakis/x3utils) basiert. Den Flash-Ablauf (Löschen, Schreiben, Prüfen, Leseschutz, SHU-Patch inkl. Sicherheitsprüfungen) haben wir **unverändert übernommen**. Neu dazugekommen sind Dateispeicher, Pflicht-Backup, Knopf, LED, Log-Datei, eine deutsche Oberfläche, ein Gehäuse und ab v1.0 Prüfsummen, Rollernamen, Kabeltest und Update ohne Kabel.

> [!WARNING]
> Das Gerät schreibt direkt in die VCU. Eine falsche Datei, ein Wackelkontakt oder ein Abbruch kann die VCU unbrauchbar machen, bis sie wiederhergestellt ist. Die VCU nur aus **einer** Quelle versorgen und nur **3,3-V-Logik** verwenden.

> [!IMPORTANT]
> Der SWD-Teil (`swd.cpp`) stammt aus Upstream und wurde dort **noch nie an einer echten VCU getestet**. Deshalb beim ersten Mal **nur lesen** (siehe „Erster Test“).

---

## So flashst du einen ZT3 (Kurzfassung)

1. **Vorher, mit Internet:** Firmware auf [x3fw.win](https://x3fw.win) bauen (ZT3 Pro → VCU → Einstellungen → „Firmware erstellen“) und die .bin aufs Handy laden. Dateiname nur `A–Z 0–9 . _ -`.
2. VCU ausbauen, SWCLK, SWDIO, GND und nRST/C45 an den ESP (Skizze im Assistenten). VCU aus **einer** Quelle versorgen.
3. Handy ins WLAN `nisaflasher` (offen, mobile Daten aus). Die Oberfläche öffnet sich, sonst `http://192.168.4.1`.
4. **Assistent** folgen – der große Ring ist immer der nächste Schritt:
   - *Anschließen* → „Verbindung prüfen“ (klappt es nicht: „Unter Reset“)
   - *Original sichern* → das erste Backup eines Chips wird als `erstbackup_<chip>.bin` aufbewahrt und nie überschrieben; gleich aufs Handy speichern
   - *Firmware wählen* → hochladen oder aus der Liste
   - *Flashen* → Sicherheits-Backup, schreiben, Byte für Byte prüfen
5. Checkliste: VCU einbauen, Roller einschalten, in der App prüfen. Probleme → „Zurück auf Erstbackup“.

Fehlermeldungen kommen mit Klartext-Tipp (z. B. „Keine Antwort vom Chip – GND prüfen, ‚Unter Reset‘ versuchen“). Alle Einzelaktionen, Live-Log und Log-Datei stehen im Tab **Profi**.

> Getunte Firmware nur auf abgesperrtem Privatgelände – im Straßenverkehr erlischt die Betriebserlaubnis.

---

## Neu in v1.0

- **Prüfsumme (SHA-256)** bei jedem Backup (Log + Anzeige) und für jede Datei unter „Dateien“. Gleiche Zahl = gleiche Datei; identische Dateien werden markiert.
- **Firmware-Erkennung:** Zu jeder Datei steht, welche Firmware es ist (Modell, Version), soweit erkennbar.
- **Rollernamen:** Jedem Chip einen Namen geben („ZT3 Daniel“). Er erscheint bei den Backups, steht aber nie im Dateinamen.
- **Kabel testen:** Findet vertauschte SWCLK/SWDIO und fehlenden Reset. Nur ein Hinweis, kein sicherer Befund.
- **ESP-Update ohne Kabel** (Einstellungen → ESP-Firmware aktualisieren) mit der Datei `nisaflasher-<board>-firmware.bin`. Backups und Einstellungen bleiben dabei erhalten.
- Backup-Namen und Log nutzen dieselbe Zeit (Berlin, Sommer-/Winterzeit).

> [!NOTE]
> **Einmalig beim Wechsel von einer älteren Version:** v1.0 hat ein neues Speicher-Layout (zwei Firmware-Slots für das Update). Darum **einmal** über die Projektseite neu installieren **mit „Erase“** – dabei gehen vorhandene Backups auf dem ESP verloren (vorher aufs Handy speichern). Ab dann bleiben Backups bei jedem Update erhalten.

> [!NOTE]
> **Sicherheit des Hotspots:** Der Hotspot ist offen (kein Passwort), und das Update braucht keine Anmeldung. Wer in WLAN-Reichweite ist, könnte also eine Firmware einspielen. Für den privaten Gebrauch ist das gewollt einfach; wer Geräte weitergibt oder verkauft, muss das absichern (Passwort, Anmeldung, Pflichten aus der Funkanlagenrichtlinie).

---

## Was es kann

| | |
|---|---|
| **Knopf kurz** (< 1,5 s) | Backup ziehen → wird als Datei auf dem ESP gespeichert |
| **Knopf 3 s halten** (LED wird weiß) **und loslassen** | Standard-Datei flashen (vorher automatisch Backup) |
| **Weboberfläche** | Aktionen · Dateien (hochladen, runterladen, löschen, ★ Standard) · Log · Einstellungen |

**LED (Standard: blaue Board-LED an GPIO 2, einfarbig):** kurzes Aufblitzen alle 2 s = bereit · schnelles Blinken = läuft · dauerhaft an = OK · 3× blinken + Pause = Fehler · geht beim Halten dauerhaft an = jetzt loslassen startet das Flashen. Die rote LED ist nur die Strom-LED.

**Mit WS2812 (RGB, Einstellungen → LED-Art):** blau = bereit · gelb blinkend = läuft · grün = OK · rot = Fehler · weiß = loslassen startet das Flashen

**Sicherheitsregeln:**
- Vor **jedem** Schreibvorgang (Flash, Slot 0, SHU-kompatibel) liest das Gerät den Chip vollständig und speichert ihn als `backup_<Datum>-<Zeit>_<Chip-ID>.bin`. Lässt sich das Backup nicht lesen oder nicht speichern (z. B. Speicher voll), wird **nichts** geschrieben.
- **Grün / OK** gibt es nur, wenn die Prüfung nach dem Schreiben (Verify) bestanden ist.
- Unlock/Rescue (löscht den ganzen Chip) erst nach Eintippen von `LÖSCHEN`.
- Vollimage = genau 131072 Bytes. Slot-0-Image = 1–126976 Bytes. Andere Größen werden abgelehnt.

Speicher: ca. 1 MB (Platz für etwa 7 Vollimages bzw. Backups – der Rest des 4-MB-Flashs gehört den zwei Firmware-Slots fürs Update). Alte Backups aufs Handy ziehen und löschen. Die Log-Datei rotiert bei 64 KB.

---

## Hardware

- ESP32-Board: klassisches DevKit (Standard), S3 oder C3
- 1× Drucktaster (Schließer, 12 mm) **zwischen Knopf-Pin und GND**. Die BOOT-Taste auf dem Board funktioniert genauso.
- 1× WS2812 (z. B. 5-mm-PL9823 oder Mini-Platine): **VCC 3V3 oder 5V, GND, DIN an RGB-Pin**. Beim S3- und C3-DevKit ist die LED schon auf dem Board.
- 1×5-Buchsenleiste (2,54 mm) für den VCU-Anschluss

### Standard-Pins

| Signal | klassischer ESP32 | S3 | C3 |
|---|---|---|---|
| SWCLK | 18 | 4 | 4 |
| SWDIO | 19 | 5 | 5 |
| nRST / C45 | 21 | 6 | 6 |
| Knopf (gegen GND) | 0 (BOOT) | 0 (BOOT) | 9 (BOOT) |
| Status-LED | 2 (blaue Board-LED) | 48 (WS2812 onboard) | 8 (WS2812 onboard) |

Alle Pins lassen sich unter **Einstellungen → Pins** ändern.

**Header am Gehäuse:** `CLK · DIO · GND · RST · 3V3`. Die Reihenfolge ist auf dem Deckel aufgedruckt, CLK liegt auf der Logo-Seite. 3V3 nur benutzen, wenn die VCU **nicht** anderweitig versorgt wird. Wo die SWD-Pads und C45 auf der VCU sitzen, steht im x3utils-Wiki.

---

## ESP32 flashen (einmalig)

Mit [PlatformIO](https://platformio.org/), z. B. auf dem Mac:

```bash
pip install platformio
pio run -e esp32dev -t upload      # klassischer ESP32
# pio run -e esp32-s3 -t upload    # S3
# pio run -e esp32-c3 -t upload    # C3
pio device monitor -b 115200       # zeigt Hotspot / IP
```

Ohne Toolchain: GitHub → **Actions** → letzter Lauf → Artefakt `nisaflasher-<board>` → `…-merged.bin` mit <https://espressif.github.io/esptool-js/> an Adresse `0x0` flashen.

Beim ersten Start wird der Dateispeicher formatiert (dauert ein paar Sekunden).

## Verbinden

- WLAN **`nisaflasher`**, **offen, ohne Passwort** (unter Einstellungen kann eins gesetzt werden). Die Seite öffnet sich nach dem Verbinden von selbst
- Danach **http://192.168.4.1/** öffnen
- Optional: Einstellungen → Heim-WLAN. Klappt der Beitritt nicht, startet wieder der eigene Hotspot.

Beim Öffnen übernimmt das Gerät die Uhrzeit vom Handy, damit Backups ein Datum im Namen tragen. Im Heim-WLAN holt es sie per NTP.

---

## Erster Test (wichtig)

1. VCU wie beim ST-Link verkabeln (SWCLK, SWDIO, GND, nRST/C45) und aus **einer** Quelle versorgen.
2. **Verbindung prüfen.** Die Oberfläche sollte den AT32F415 erkennen. Bei `no ACK` oder Parity-Fehlern unter Einstellungen den SWD-Halbtakt auf 1–3 setzen.
3. **Backup ziehen**, dann unter **Dateien** das Backup herunterladen.
4. Mit deinem alten ST-Link-/x3utils-Backup vergleichen:
   ```bash
   cmp backup_….bin altes_x3utils_backup.bin && echo IDENTISCH
   ```
   Wichtig: Nur vergleichen, wenn seitdem nichts neu geflasht wurde. Sonst zweimal hintereinander ein Backup ziehen und diese beiden vergleichen.
5. Erst wenn das passt, flashen.

---

## Gehäuse

`case/nisaflasher_case.scad` ist parametrisch. Oben in der Datei `board` wählen: `devkitc38` (Standard, 55 × 28 mm), `devkit30`, `s3devkitc` oder `c3supermini`.

```bash
openscad -D 'part="base"' -o base.stl case/nisaflasher_case.scad
openscad -D 'part="lid"'  -o lid.stl  case/nisaflasher_case.scad
```

Fertige STLs für das 38-Pin-DevKit liegen in `case/`. Außenmaß 74 × 41 × 28 mm.

- Druck: PLA oder PETG, 0,2 mm, ohne Stützen. Den Deckel mit der Oberseite nach unten drucken.
- Die Platine liegt mit den Pins nach unten auf zwei Schienen, USB zeigt nach außen (Stirnseite A).
- Die 1×5-Buchsenleiste kommt in den Schlitz an Stirnseite B und wird mit Heißkleber fixiert.
- Taster (12 mm) und LED (5 mm) sitzen im Deckel.
- Verschraubung: 4 × M2 × 8 selbstschneidend.

**Vor dem Druck die Platine messen.** DevKits weichen je nach Hersteller um 1–2 mm ab. Die Maße stehen in `boardDims()`.

---

## Entwicklung

```bash
cd host_test
g++ -std=gnu++17 -I shim -I ../src test_fwident.cpp ../src/fw_ident.cpp -o t && ./t
g++ -std=gnu++17 -I shim -I ../src test_logic.cpp  ../src/nisa_logic.cpp ../src/sha256.cpp -o l && ./l
```

```
src/
  swd.*, at32.*, fw_ident.*   Flash-Kern aus x3utils (unverändert, + readUid)
  x3_ops.*                    Abläufe: Prüfen, Backup, Flash mit Pflicht-Backup, Schutz, Rescue, SHU
  storage.*                   LittleFS-Dateien, Standard-Datei, Log-Datei
  panel.*                     Knopf + WS2812
  nisa_logic.*                reine Logik (Dateinamen, Größen, Knopf, LED) – host-getestet
  web_ui.h                    Weboberfläche (Deutsch)
  main.cpp                    WLAN, Webserver, API, Knopf-Steuerung
case/                         Gehäuse (OpenSCAD + STL)
```

### API (für eigene Skripte)

| Methode | Pfad | Inhalt |
|---|---|---|
| GET | `/api/status` | busy, target, lastResult, lastBackup, default, free, total |
| POST | `/api/op` | `{"kind":"check|dump|flashFull|flashSlot0|protectionCheck|rescue|compat","mode":"normal|reset|race","file":"/fw/x.bin"}` |
| GET / POST | `/api/files` | Liste / Multipart-Upload |
| GET | `/api/file?name=x.bin` | Download |
| POST | `/api/delete`, `/api/default` | `{"name":"x.bin"}` |
| GET | `/api/log.txt` | Log-Datei |
| WS | `/ws` | Live-Events: log, stage, progress, done |

MIT-Lizenz. © ztakis (x3utils), nopbxlr (swdart), LukoPuko (ESP32-Port).
