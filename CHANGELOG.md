# Änderungen

## v1.0.0
- Neu: SHA-256 für Backups und Dateien, Erkennung der Firmware je Datei, Rollernamen, Kabeltest, ESP-Update über die Weboberfläche.
- Neues Speicher-Layout (zwei Firmware-Slots, ca. 1 MB für Dateien). Beim Umstieg einmal mit „Erase“ neu installieren.
- Backup-Namen und Log in Berliner Zeit; die Browser-Uhr korrigiert die ESP-Uhr, wenn sie mehr als 2 s abweicht.
- Offener Hotspot, Captive-Portal, gzip-Oberfläche, Sendeleistung gesenkt (gegen Brownout) – wie in den Vorversionen.
- Nicht an einer echten VCU getestet: das SWD-Lesen und -Schreiben (siehe README „Erster Test“).

## Vorversionen
- Assistent mit vier Schritten, Erstbackup, schwarz-lila Oberfläche, Gehäuse, Projektseite mit Web-Installer.
