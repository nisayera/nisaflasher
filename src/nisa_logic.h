// nisaflasher — pure logic (no hardware), unit-tested on the host.
#pragma once
#include <Arduino.h>
#include <stdint.h>

enum class ImageKind { full, slot0, invalid };
// 131072 bytes = full image; 1..126976 = slot-0 image (fits behind 0x1000).
ImageKind classifyImage(uint32_t size);

// "/fw/backup_YYYYMMDD-HHMMSS_<uid12>.bin" (UTC). epoch <= 0 → "backup_n<seq>_…".
// uid == nullptr → "uid-unbekannt". uid12 = last 12 hex digits of uid[1]uid[2].
String backupFileName(int64_t epoch, uint32_t seq, const uint32_t *uid);

// Accepts a bare name or "/fw/<name>"; name: [A-Za-z0-9._-], 5..48 chars,
// ends in .bin (any case), no "..". out = "/fw/<name>".
bool sanitizeName(const String &in, String &out);

enum class Press { none, shortPress, longPress };
// 50..1499 ms = short, >= 3000 ms = long, otherwise none.
Press classifyPress(uint32_t heldMs);
static const uint32_t LONG_PRESS_MS = 3000;

enum class LedState { idle, busy, ok, error, armed };
// 0xRRGGBB. busy blinks at 2 Hz (on 0..249 ms, off 250..499 ms).
uint32_t ledColor(LedState s, uint32_t nowMs);

// The first backup ever taken of a chip: "/fw/erstbackup_<uid12>.bin".
// Written once, never overwritten — the "back to original" restore point.
String firstBackupName(const uint32_t *uid);
// uid12 as used in file names (last 12 hex digits of uid[1]uid[2], lowercase).
String uid12(const uint32_t *uid);

// Upload may not create/overwrite backup files ("/fw/backup_*",
// "/fw/erstbackup_*", any case).
// Expects a sanitized path.
bool uploadNameAllowed(const String &path);

// Single-colour LED (e.g. the blue onboard LED on GPIO 2) as blink patterns:
// idle = 100 ms blip every 2 s · busy = 4 Hz · ok = steady on ·
// error = 3 flashes then pause (1.5 s cycle) · armed = solid on (release now).
bool monoLed(LedState s, uint32_t nowMs);

// ── v1.0 additions ───────────────────────────────────────────────────────────

// Local time (TZ set to Berlin in setup()) is used for backup names: see backupFileName.

// uid12 inside a backup path ("/fw/erstbackup_<uid>.bin" or
// "/fw/backup_<date>_<uid>.bin"); false if the name carries none.
bool uidFromBackupPath(const String &path, String &uidOut);

// Scooter name for the UI only (never part of a file name): trims, 1..32 bytes,
// no control characters. out = trimmed name.
bool sanitizeScooterName(const String &in, String &out);

// OTA: checks the first bytes of an uploaded ESP app image. "" = OK, else a
// German reason. Rejects merged/bootloader images (no app descriptor at 0x20)
// and images built for another chip (chip id at offset 12: 0 ESP32, 5 C3, 9 S3).
// Needs n >= 0x24.
String otaCheckHeader(const uint8_t *h, size_t n, uint16_t chipId);

// Wiring test verdict from the three connect attempts.
enum class WireResult { ok, swapped, needsReset, nothing };
WireResult wireVerdict(bool normalOk, bool swappedOk, bool resetOk);
String wireText(WireResult r, bool hasNrst);

// ── Zip-Import / Schutz vor verschlüsselten Dateien ─────────────────────────

// Plausibility check of the first 8 bytes of a slot-0 file (it starts with the
// Cortex-M vector table): stack pointer in RAM (0x20000000..0x20030000), reset
// vector odd (Thumb) and inside the slot (0x08001000..0x08010000).
// "" = OK, else a German reason. Random/encrypted data fails with ~99.9 %.
String slot0HeadCheck(const uint8_t *h, size_t n);
