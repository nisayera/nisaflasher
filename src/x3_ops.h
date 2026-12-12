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

enum class OpKind { none, check, dump, flashFull, flashSlot0, protectionCheck, rescue, compat };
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

  bool begin();  // allocate the shared 128 KB buffer
  void setSink(OpSink sink) { _sink = sink; }

  // Queue a command. Returns false (with [why]) if one is already running or
  // the request is invalid. [file] ("/fw/…") is the image for flashFull /
  // flashSlot0; ignored otherwise.
  bool request(OpKind kind, OpMode mode, const String &mcuModel, const String &file, String &why);

  // Path of the backup written by the most recent dump/flash/compat ("" none).
  const String &lastBackupFile() const { return _lastBackup; }
  // -1 = nothing run yet, 0 = last op failed, 1 = last op succeeded.
  int lastResult() const { return _lastResult; }
  void markFailed() { _lastResult = 0; }  // e.g. button pressed with no default file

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
  bool readChip(String &err);              // 128 KB into _buf
  bool saveBackup(String &path, String &err);  // _buf → /fw/backup_….bin
  void runProtection(OpMode);
  void runRescue(OpMode);
  void runCompat(OpMode, const String &mcuModel);

  Swd &_swd;
  At32 &_at32;
  OpSink _sink = nullptr;

  uint8_t *_buf = nullptr;    // shared 128 KB working buffer
  String _lastBackup;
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
