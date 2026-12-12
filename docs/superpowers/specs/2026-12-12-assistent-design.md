# nisaflasher Assistent — Design

## Warum
Die Hardware läuft. Jetzt soll das Flashen einer ZT3-VCU auch ohne Vorwissen klappen: geführte Schritte statt Einzelknöpfe, jede Entscheidung in einem Satz erklärt, Fehler mit Lösung.

## Ziele
- **Assistent** als Startseite in 4 Schritten:
  1. *Anschließen*: Skizze ESP-Pins → VCU-Pads, „Verbindung prüfen“. Bei Fehlschlag: Vorschlag „Unter Reset“ mit einem Satz Erklärung.
  2. *Original sichern*: Backup ziehen, sofort „aufs Handy speichern“. Ist für diesen Chip schon ein Erstbackup da, wird das angezeigt und der Schritt kann übersprungen werden.
  3. *Firmware wählen*: aus Liste (ohne Backups) oder hochladen, Typ (Vollimage/Slot 0) erklärt, Link „Firmware auf x3fw.win bauen“.
  4. *Flashen*: Ring; danach Checkliste (VCU einbauen, Roller einschalten, in der App prüfen).
- **Zurück auf Erstbackup**: Der erste Backup jedes Chips wird als `erstbackup_<uid12>.bin` gespeichert (danach nie wieder überschrieben); ein Knopf spielt ihn zurück (mit Sicherheits-Backup davor).
- **Fehler mit Lösung**: bekannte Fehlertexte bekommen einen Klartext-Tipp.
- Bisherige Einzelaktionen + Live-Log + Log-Datei → Tab **„Profi“**. Tabs: Assistent · Dateien · Profi · Einstellungen.
- Gerät meldet die Chip-ID des zuletzt verbundenen Chips (`/api/status` → `uid`).
- **Webseite**: Abschnitt „Firmware bauen“ (Anleitung für x3fw.win → Datei → nisaflasher), Glossar, Hinweis „nur Privatgelände“.

## Nicht-Ziele
- Kein eigener Firmware-Builder/Patcher (Patches von x3fw sind nicht offen; falsche Patches gefährden Hardware und Fahrverhalten).
- Keine Kopie des x3fw-Designs/-Brandings.

## Anti-Ziele
- Erstbackup wird überschrieben oder per Upload ersetzt.
- Assistent erlaubt Flashen ohne vorheriges Backup (Pflicht-Backup im Gerät bleibt).

## Ansätze
1. Assistent auf dem Gerät + Builder-Anleitung auf der Webseite — gewählt.
2. Eigener Builder — verworfen (siehe Nicht-Ziele).
3. Nur Texte ergänzen, Oberfläche lassen — verworfen (Abläufe bleiben unklar).

## Builder-Entscheidungen
- Namen `erstbackup_*` wie `backup_*` für Upload gesperrt; Löschen erlaubt, aber mit Extra-Bestätigung.
- UID12 = letzte 12 Hex-Stellen wie bei Backup-Namen.
