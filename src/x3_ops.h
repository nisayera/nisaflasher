// High-level x3utils operations, driven by the web UI.
//
// nisaflasher: every write is preceded by a full read saved as a backup file
// on the ESP; flash images come from files on the ESP (storage.h).
//
// Mirrors the actions of the desktop/web app: Check, Backup (dump), Flash full,
// Flash slot 0, Check protection, Unlock/rescue, and SHU compatible. A web
// handler validates the request and queues ONE command; the blocking SWD work
// runs from loop() (never inside an async callback) and streams log/progress/
// stage/done events back out through the sink set with setSink().

#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>

#include "at32.h"
#include "config.h"  // FLASH_BASE, SLOT0_BASE, BACKUP_LENGTH
#include "swd.h"

enum class OpKind { none, check, dump, flashFull, flashSlot0, protectionCheck, rescue, compat, wire };
enum class OpMode { normal, reset, race };

// Event sink: type is "log" | "progress" | "stage" | "done".
struct OpEvent {
  String type;
  String text;      // log line / stage name / done message
  bool ok = false;  // for "done"
  uint32_t done = 0, total = 0;  // for "progress"
  String phase;                  // for "progress"/"stage"
};
typedef std::function<void(const OpEvent &)> OpSink;

class X3Ops {
 public:
  X3Ops(Swd &swd, At32 &at32) : _swd(swd), _at32(at32) {}

  bool begin();  // allocate the 2x64 KB work buffer (called per operation)
  void end();    // free it again so WiFi/web have the heap between operations
  void setSink(OpSink sink) { _sink = sink; }

  // Queue a command. Returns false (with [why]) if one is already running or
  // the request is invalid. [file] ("/fw/…") is the image for flashFull /
  // flashSlot0; ignored otherwise.
  bool request(OpKind kind, OpMode mode, const String &mcuModel, const String &file, String &why);

  // Path of the backup written by the most recent dump/flash/compat ("" none).
  const String &lastBackupFile() const { return _lastBackup; }
  // uid12 of the chip seen last ("" = unknown) — the UI uses it to find that
  // chip's first backup ("/fw/erstbackup_<uid12>.bin").
  const String &lastUid() const { return _lastUid; }
  // -1 = nothing run yet, 0 = last op failed, 1 = last op succeeded.
  int lastResult() const { return _lastResult; }
  void markFailed() { _lastResult = 0; }  // e.g. button pressed with no default file

  // ESP firmware update running: no SWD operation may start meanwhile.
  void setLocked(bool l) { _locked = l; }
  // SHA-256 (hex) of the 128 KB image saved by the most recent backup ("" none).
  const String &lastSha() const { return _lastSha; }

  bool busy() const { return _running || _pending; }
  void abort() { _abort = true; }

  // Called every loop() iteration; executes a queued command.
  void loopTick();

 private:
  bool connect(OpMode mode, TargetInfo &t, String &err);
  void finish(bool ok, const String &msg);
  void log(const String &s);
  void stage(const String &name);
  void progress(const String &phase, uint32_t done, uint32_t total);

  void runCheck(OpMode);
  void runDump(OpMode);
  void runFlash(OpMode, bool slot0, const String &file);
  bool readChip(String &err);              // 128 KB into _seg
  bool saveBackup(String &path, String &err);  // _seg → /fw/backup_….bin
  // erase + program + verify [len] bytes of _seg at [base]; err names the step.
  bool writeImage(uint32_t base, uint32_t len, String &err);
  uint8_t *at(uint32_t off) { return _seg[off / SEG_LEN] + (off % SEG_LEN); }
  void runProtection(OpMode);
  void runRescue(OpMode);
  void runCompat(OpMode, const String &mcuModel);
  void runWire(OpMode);

  Swd &_swd;
  At32 &_at32;
  OpSink _sink = nullptr;

  // 128 KB working image as two 64 KB heap blocks: the classic ESP32 has no
  // contiguous 128 KB block. fw_ident only reads the first 64 KB (< 0x10000).
  static const uint32_t SEG_LEN = 65536;
  uint8_t *_seg[2] = {nullptr, nullptr};
  String _lastBackup;
  String _lastUid;
  String _lastSha;
  volatile bool _locked = false;
  void noteUid();  // read UID from the connected chip into _lastUid
  String _file;               // image to flash for the queued op
  volatile int _lastResult = -1;

  portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;  // request() vs loopTick()
  volatile bool _pending = false;
  volatile bool _ready = false;   // request fields fully written
  volatile bool _running = false;
  volatile bool _abort = false;
  OpKind _kind = OpKind::none;
  OpMode _mode = OpMode::normal;
  String _mcuModel;
};
