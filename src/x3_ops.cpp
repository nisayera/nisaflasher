#include "x3_ops.h"

#include "config.h"
#include "fw_ident.h"
#include "nisa_logic.h"
#include "storage.h"

#include <time.h>

#if defined(BOARD_HAS_PSRAM) || defined(CONFIG_SPIRAM)
#include <esp_heap_caps.h>
#endif

bool X3Ops::begin() {
  // Prefer PSRAM for the big buffer; fall back to internal heap.
  _buf = (uint8_t *)ps_malloc(BACKUP_LENGTH);
  if (!_buf) _buf = (uint8_t *)malloc(BACKUP_LENGTH);
  if (!_buf) return false;
  memset(_buf, 0xFF, BACKUP_LENGTH);
  return true;
}

void X3Ops::log(const String &s) {
  if (_sink) { OpEvent e; e.type = "log"; e.text = s; _sink(e); }
}
void X3Ops::stage(const String &name) {
  if (_sink) { OpEvent e; e.type = "stage"; e.text = name; e.phase = name; _sink(e); }
}
void X3Ops::progress(const String &phase, uint32_t done, uint32_t total) {
  vTaskDelay(1);  // let the idle task run (single-core C3 task watchdog) + LED blink
  if (_sink) { OpEvent e; e.type = "progress"; e.phase = phase; e.done = done; e.total = total; _sink(e); }
}
void X3Ops::finish(bool ok, const String &msg) {
  _lastResult = ok ? 1 : 0;
  if (_sink) { OpEvent e; e.type = "done"; e.ok = ok; e.text = msg; _sink(e); }
}

bool X3Ops::request(OpKind kind, OpMode mode, const String &mcuModel, const String &file, String &why) {
  if (busy()) { why = "Es läuft bereits ein Vorgang."; return false; }
  String path;
  if (kind == OpKind::flashFull || kind == OpKind::flashSlot0) {
    if (!sanitizeName(file, path)) { why = "Ungültiger Dateiname."; return false; }
    if (!fileExists(path)) { why = String("Datei nicht gefunden: ") + path; return false; }
    ImageKind ik = classifyImage(fileSize(path));
    if (kind == OpKind::flashFull && ik != ImageKind::full) { why = "Vollimage muss genau 131072 Bytes haben."; return false; }
    if (kind == OpKind::flashSlot0 && ik != ImageKind::slot0) { why = "Datei passt nicht als Slot-0-Image (1–126976 Bytes)."; return false; }
  }
  // Claim the single slot atomically (web task and loop task both call this).
  portENTER_CRITICAL(&_mux);
  bool free = !_running && !_pending;
  if (free) _pending = true;
  portEXIT_CRITICAL(&_mux);
  if (!free) { why = "Es läuft bereits ein Vorgang."; return false; }
  _kind = kind;
  _mode = mode;
  _mcuModel = mcuModel;
  _file = path;
  _abort = false;
  _ready = true;  // published last: loopTick only starts once all fields are set
  return true;
}

bool X3Ops::connect(OpMode mode, TargetInfo &t, String &err) {
  if (mode == OpMode::race) {
    log("[race] applying power now — hammering connect. Press Abort to stop.");
    uint32_t attempt = 0;
    for (;;) {
      if (_abort) { err = "aborted"; return false; }
      attempt++;
      if (_at32.connect(ConnectMode::normal, t, err)) {
        log(String("== caught on attempt ") + attempt + " ==");
        return true;
      }
      _swd.release();
      if (attempt % 25 == 0) log(String("[race] ") + attempt + " attempts…");
      delay(1);
    }
  }
  ConnectMode cm = (mode == OpMode::reset) ? ConnectMode::underReset : ConnectMode::normal;
  return _at32.connect(cm, t, err);
}

void X3Ops::loopTick() {
  if (!_pending || !_ready) return;
  portENTER_CRITICAL(&_mux);
  _running = true;   // set before clearing _pending: busy() never drops to false
  _pending = false;
  _ready = false;
  portEXIT_CRITICAL(&_mux);
  OpKind k = _kind;
  OpMode m = _mode;
  switch (k) {
    case OpKind::check: runCheck(m); break;
    case OpKind::dump: runDump(m); break;
    case OpKind::flashFull: runFlash(m, false, _file); break;
    case OpKind::flashSlot0: runFlash(m, true, _file); break;
    case OpKind::protectionCheck: runProtection(m); break;
    case OpKind::rescue: runRescue(m); break;
    case OpKind::compat: runCompat(m, _mcuModel); break;
    default: break;
  }
  _swd.release();
  _running = false;
}

static bool isSingleByte(const uint8_t *b, uint32_t n) {
  for (uint32_t i = 1; i < n; i++) if (b[i] != b[0]) return false;
  return true;
}

void X3Ops::runCheck(OpMode m) {
  stage("Connecting");
  TargetInfo t;
  String err;
  if (!connect(m, t, err)) { finish(false, String("Connect failed: ") + err); return; }
  uint32_t usd;
  if (_at32.readWord(0x4002201CUL, usd)) {
    log(String("[check] FLASH_USD=0x") + String(usd, HEX) + " FAP=" + String((usd >> 1) & 1));
  }
  finish(true, String("Connected: ") + t.name);
}

bool X3Ops::readChip(String &err) {
  log("[dump] reading 131072 bytes from 0x08000000");
  const uint32_t CHUNK = 8192;
  for (uint32_t off = 0; off < BACKUP_LENGTH; off += CHUNK) {
    if (_abort) { err = "Abgebrochen."; return false; }
    if (!_swd.readBlock(FLASH_BASE + off, _buf + off, CHUNK)) { err = String("Lesefehler: ") + _swd.lastError(); return false; }
    progress("read", off + CHUNK, BACKUP_LENGTH);
    delay(0);
  }
  if (isSingleByte(_buf, BACKUP_LENGTH)) {
    err = "Chip liest sich als ein einziges Byte (leseschutz aktiv oder leer?) — kein brauchbares Backup.";
    return false;
  }
  log(String("[dump] identity: ") + fwident::describe(_buf, BACKUP_LENGTH));
  return true;
}

bool X3Ops::saveBackup(String &path, String &err) {
  uint32_t uid[3];
  bool haveUid = _at32.readUid(uid);
  if (haveUid) {
    char b[40];
    snprintf(b, sizeof b, "%08lX-%08lX-%08lX", (unsigned long)uid[0], (unsigned long)uid[1], (unsigned long)uid[2]);
    log(String("[uid] ") + b);
  } else {
    log("[uid] konnte nicht gelesen werden");
  }
  time_t now = time(nullptr);
  int64_t epoch = now > 1700000000 ? (int64_t)now : 0;
  path = backupFileName(epoch, epoch ? 0 : nextSeq(), haveUid ? uid : nullptr);
  if (!saveFile(path, _buf, BACKUP_LENGTH, err)) return false;
  _lastBackup = path;
  log(String("[backup] gespeichert: ") + path);
  return true;
}

void X3Ops::runDump(OpMode m) {
  stage("Verbinden");
  TargetInfo t;
  String err;
  if (!connect(m, t, err)) { finish(false, String("Verbindung fehlgeschlagen: ") + err); return; }
  if (t.flashKB != 128) { finish(false, String("Backup braucht einen AT32F415 mit 128 KB; erkannt: ") + t.flashKB + " KB."); return; }
  stage("Lesen (128 KB)");
  if (!readChip(err)) { finish(false, err); return; }
  stage("Speichern");
  String path;
  if (!saveBackup(path, err)) { finish(false, String("Backup gelesen, aber nicht gespeichert: ") + err); return; }
  finish(true, String("Backup fertig: ") + path);
}

void X3Ops::runFlash(OpMode m, bool slot0, const String &file) {
  stage("Verbinden");
  TargetInfo t;
  String err;
  if (!connect(m, t, err)) { finish(false, String("Verbindung fehlgeschlagen: ") + err); return; }
  if (!t.writable) { finish(false, String("Schreiben braucht einen AT32F415 mit 128 KB (1-KB-Seiten); erkannt: ") + t.name); return; }

  // 1) Mandatory backup — nothing is written unless it is safely on disk.
  stage("Backup lesen");
  if (!readChip(err)) { finish(false, err + " Nichts geschrieben."); return; }
  stage("Backup speichern");
  String bpath;
  if (!saveBackup(bpath, err)) { finish(false, String("Backup nicht gespeichert: ") + err + " — nichts geschrieben."); return; }

  // 2) Load the image to flash.
  stage("Datei laden");
  uint32_t len = 0;
  if (!loadFile(file, _buf, BACKUP_LENGTH, len, err)) { finish(false, err + " — nichts geschrieben."); return; }
  ImageKind ik = classifyImage(len);
  if ((slot0 && ik != ImageKind::slot0) || (!slot0 && ik != ImageKind::full)) {
    finish(false, "Dateigröße passt nicht zur Aktion — nichts geschrieben.");
    return;
  }
  log(String("[flash] Datei: ") + file + " (" + len + " Bytes)");

  uint32_t base = slot0 ? SLOT0_BASE : FLASH_BASE;
  if (_abort) { finish(false, "Abgebrochen — nichts geschrieben."); return; }

  stage("Löschen");
  if (!_at32.erase(base, len, [this](uint32_t d, uint32_t tot) { progress("erase", d, tot); })) {
    finish(false, String("Löschen fehlgeschlagen: ") + _at32.lastError() + " — Backup: " + bpath);
    return;
  }
  log("[flash] erased");
  stage("Schreiben");
  if (!_at32.program(base, _buf, len, [this](uint32_t d, uint32_t tot) { progress("write", d, tot); })) {
    finish(false, String("Schreiben fehlgeschlagen: ") + _at32.lastError() + " — Backup: " + bpath);
    return;
  }
  log(String("[flash] wrote ") + len + " bytes");
  stage("Prüfen");
  if (!_at32.verify(base, _buf, len, [this](uint32_t d, uint32_t tot) { progress("verify", d, tot); })) {
    finish(false, String("Prüfung fehlgeschlagen: ") + _at32.lastError() + " — Backup: " + bpath);
    return;
  }
  log("[flash] verified");
  _at32.resetRun();
  log("[target] reset, running");
  finish(true, String(slot0 ? "Slot 0 geflasht und geprüft. " : "Vollimage geflasht und geprüft. ") + "Backup: " + bpath);
}

void X3Ops::runProtection(OpMode m) {
  stage("Connecting");
  TargetInfo t;
  String err;
  if (!connect(m, t, err)) { finish(false, String("Connect failed: ") + err); return; }
  stage("Reading protection");
  String evidence;
  ProtectionVerdict v = _at32.checkProtection(evidence);
  log(String("[protection] ") + evidence);
  switch (v) {
    case ProtectionVerdict::notProtected: finish(true, "NOT read-protected — flash is readable."); break;
    case ProtectionVerdict::protectedRdp: finish(true, "READ PROTECTED (FAP enabled). Use Unlock/Rescue to clear it (this mass-erases)."); break;
    default: finish(false, "INCONCLUSIVE — signals disagree or the target could not be read reliably."); break;
  }
}

void X3Ops::runRescue(OpMode m) {
  stage("Connecting");
  TargetInfo t;
  String err;
  // Rescue wants the under-reset catch when nRST is available.
  if (!connect(m, t, err)) { finish(false, String("Connect failed: ") + err); return; }
  stage("Unlocking");
  String rerr;
  if (!_at32.rescueUnlock(rerr)) { finish(false, String("Rescue failed: ") + rerr); return; }
  finish(true, "FAP cleared — the chip mass-erased its flash and reset. Power-cycle, reconnect, then Check protection and Flash Only a known-good image.");
}

void X3Ops::runCompat(OpMode m, const String &mcuModel) {
  stage("Connecting");
  TargetInfo t;
  String err;
  if (!connect(m, t, err)) { finish(false, String("Connect failed: ") + err); return; }
  if (!t.writable) { finish(false, String("SHU compat needs a writable 128 KB AT32F415; detected ") + t.name); return; }

  // Step 1 — read current firmware and save it as a backup file.
  stage("Backup lesen");
  if (!readChip(err)) { finish(false, err + " Nichts geschrieben."); return; }
  String bpath;
  if (!saveBackup(bpath, err)) { finish(false, String("Backup nicht gespeichert: ") + err + " — nichts geschrieben."); return; }

  // Step 2 — identity + version gates (same as desktop/web).
  stage("Identifying");
  fwident::CompatGate gate = fwident::evaluateCompat(_buf, BACKUP_LENGTH, mcuModel);
  log(String("[compat] ") + gate.message);
  if (!gate.ok) { finish(false, gate.message + " (Backup gespeichert: " + bpath + ")"); return; }
  log(String("[compat] installed: ") + gate.model + " " + gate.type + " " + gate.version);

  // Step 3 — patch in place (saving the original 16 bytes for a clean restore).
  stage("Patching");
  if (!fwident::applyCompatPatch(_buf, BACKUP_LENGTH)) { finish(false, "Patch failed — chip NOT written."); return; }
  log("[compat] SHU signature written at 0x1420");

  // Step 4 — flash the patched image back.
  stage("Erasing");
  if (!_at32.erase(FLASH_BASE, BACKUP_LENGTH, [this](uint32_t d, uint32_t tot) { progress("erase", d, tot); })) {
    finish(false, String("Erase failed: ") + _at32.lastError());
    return;
  }
  stage("Writing");
  if (!_at32.program(FLASH_BASE, _buf, BACKUP_LENGTH, [this](uint32_t d, uint32_t tot) { progress("write", d, tot); })) {
    finish(false, String("Write failed: ") + _at32.lastError() + " — Backup: " + bpath);
    return;
  }
  stage("Verifying");
  if (!_at32.verify(FLASH_BASE, _buf, BACKUP_LENGTH, [this](uint32_t d, uint32_t tot) { progress("verify", d, tot); })) {
    finish(false, String("Verify failed: ") + _at32.lastError());
    return;
  }
  _at32.resetRun();
  finish(true, String("SHU-kompatible Firmware geflasht und geprüft. Backup: ") + bpath);
}
