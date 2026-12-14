# Änderungen

## v1.1.1
- Behoben: Nach einem Vorgang blieb die Oberfläche manchmal auf „läuft“ hängen und der Ring reagierte nicht mehr (nur Neuladen half, dabei ging der Stand verloren). Ursache: „fertig“ kommt vom Gerät einen Augenblick bevor es wieder frei ist; ein Status-Abruf genau dazwischen meldete „busy“. Jetzt wird der Status verzögert abgefragt und bei „läuft“ alle 1,5 s abgeglichen.

## v1.1.0
- Neu: Zip-Import. Die Zip von x3fw.win (kasai) kann direkt hochgeladen werden. Der Browser prüft die Prüfsumme, entschlüsselt die `FIRM.bin.enc` (NinebotTEA, wie x3utils) und legt das Slot-0-Image als `.bin` im Gerät ab. Nur VCU, Modell und Banner werden gegengeprüft.
- Schutz: Verschlüsselte `.enc`-Dateien werden im Browser abgelehnt. Das Gerät lehnt Slot-0-Dateien ohne gültigen Startvektor beim Flashen ab (z. B. eine umbenannte `.enc`).
- Update ohne Kabel über die Weboberfläche: `nisaflasher-<chip>-firmware.bin` hochladen (Backups und Einstellungen bleiben).

## v1.0.0
- Neu: SHA-256 für Backups und Dateien, Erkennung der Firmware je Datei, Rollernamen, Kabeltest, ESP-Update über die Weboberfläche.
- Neues Speicher-Layout (zwei Firmware-Slots, ca. 1 MB für Dateien). Beim Umstieg einmal mit „Erase“ neu installieren.
- Backup-Namen und Log in Berliner Zeit; die Browser-Uhr korrigiert die ESP-Uhr, wenn sie mehr als 2 s abweicht.
- Offener Hotspot, Captive-Portal, gzip-Oberfläche, Sendeleistung gesenkt (gegen Brownout) – wie in den Vorversionen.
- Nicht an einer echten VCU getestet: das SWD-Lesen und -Schreiben (siehe README „Erster Test“).

## Vorversionen
- Assistent mit vier Schritten, Erstbackup, schwarz-lila Oberfläche, Gehäuse, Projektseite mit Web-Installer.
