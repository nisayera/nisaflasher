// nisaflasher (fork of x3utils-esp32) — entry point.
//
// Brings up WiFi (self-hosted hotspot by default, or joins a network), serves
// the web UI, bridges the browser to the SWD operations, and runs the queued
// operation from loop() so the blocking bit-banged SWD never stalls the async
// web stack.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Update.h>
#include <sys/time.h>
#include <esp_system.h>
#include <WiFi.h>

#include "at32.h"
#include "config.h"
#include "fw_ident.h"
#include "nisa_logic.h"
#include "panel.h"
#include "sha256.h"
#include "storage.h"
#include "swd.h"
#include "web_ui_gz.h"  // generated from web_ui.h at build time
#include "x3_ops.h"

static Swd swd;
static At32 at32(swd);
static X3Ops ops(swd, at32);

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");
static Preferences prefs;
static DNSServer dns;          // captive portal: every name → this device
static bool gApMode = false;
static Preferences namePrefs;  // scooter names: key = uid12 (UI only, never in file names)
static uint32_t gRestartAt = 0;  // millis() deadline for a planned restart (0 = none)

// Chip id inside an ESP app image header (offset 12): 0 ESP32, 5 C3, 9 S3.
#if defined(CONFIG_IDF_TARGET_ESP32S3)
static const uint16_t THIS_CHIP_ID = 9;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
static const uint16_t THIS_CHIP_ID = 5;
#else
static const uint16_t THIS_CHIP_ID = 0;
#endif

static String scooterName(const String &uid) {
  if (!uid.length()) return "";
  namePrefs.begin("x3names", true);
  String n = namePrefs.getString(uid.c_str(), "");
  namePrefs.end();
  return n;
}

// Live settings (loaded from NVS at boot).
struct Settings {
  String wifi = "ap";
  String apSsid = AP_SSID_DEFAULT, apPass = AP_PASSWORD_DEFAULT;
  String staSsid = "", staPass = "";
  int pinClk = PIN_SWCLK_DEFAULT, pinDio = PIN_SWDIO_DEFAULT, pinRst = PIN_NRST_DEFAULT;
  int swdUs = SWD_HALF_CLOCK_US_DEFAULT;
  int pinBtn = PIN_BUTTON_DEFAULT, pinRgb = PIN_RGB_DEFAULT;
  bool ledRgb = LED_IS_RGB_DEFAULT;
  String defMode = "normal";  // connect mode used by the hardware button
} cfg;

// Upload bookkeeping (multipart file → LittleFS). Only one upload at a time;
// per-request result lives in req->_tempObject (freed by the server).
struct UpState { char path[64]; char err[112]; bool owner; };
static AsyncWebServerRequest *gUpOwner = nullptr;

// OTA bookkeeping: one update at a time, state per request in req->_tempObject.
struct OtaState { char err[112]; bool owner; bool started; bool done; uint8_t head[64]; size_t headLen; };
static AsyncWebServerRequest *gOtaOwner = nullptr;
static void otaFail(OtaState *st, const char *msg) {
  snprintf(st->err, sizeof st->err, "%s", msg);
  if (st->started && !st->done) Update.abort();
  if (st->owner) { gOtaOwner = nullptr; st->owner = false; ops.setLocked(false); }
}
static File gUpFile;

static void upFail(UpState *st, const char *msg) {
  snprintf(st->err, sizeof st->err, "%s", msg);
  if (st->owner) {
    if (gUpFile) gUpFile.close();
    LittleFS.remove(String(st->path) + ".tmp");
    gUpOwner = nullptr;
    st->owner = false;
  }
}

// ── Settings persistence ─────────────────────────────────────────────────────
static void loadSettings() {
  prefs.begin("x3cfg", true);
  cfg.wifi = prefs.getString("wifi", cfg.wifi);
  cfg.apSsid = prefs.getString("apSsid", cfg.apSsid);
  cfg.apPass = prefs.getString("apPass", cfg.apPass);
  cfg.staSsid = prefs.getString("staSsid", cfg.staSsid);
  cfg.staPass = prefs.getString("staPass", cfg.staPass);
  cfg.pinClk = prefs.getInt("pinClk", cfg.pinClk);
  cfg.pinDio = prefs.getInt("pinDio", cfg.pinDio);
  cfg.pinRst = prefs.getInt("pinRst", cfg.pinRst);
  cfg.swdUs = prefs.getInt("swdUs", cfg.swdUs);
  cfg.pinBtn = prefs.getInt("pinBtn", cfg.pinBtn);
  cfg.pinRgb = prefs.getInt("pinRgb", cfg.pinRgb);
  cfg.ledRgb = prefs.getBool("ledRgb", cfg.ledRgb);
  cfg.defMode = prefs.getString("defMode", cfg.defMode);
  prefs.end();
}

static void saveSettings() {
  prefs.begin("x3cfg", false);
  prefs.putString("wifi", cfg.wifi);
  prefs.putString("apSsid", cfg.apSsid);
  prefs.putString("apPass", cfg.apPass);
  prefs.putString("staSsid", cfg.staSsid);
  prefs.putString("staPass", cfg.staPass);
  prefs.putInt("pinClk", cfg.pinClk);
  prefs.putInt("pinDio", cfg.pinDio);
  prefs.putInt("pinRst", cfg.pinRst);
  prefs.putInt("swdUs", cfg.swdUs);
  prefs.putInt("pinBtn", cfg.pinBtn);
  prefs.putInt("pinRgb", cfg.pinRgb);
  prefs.putBool("ledRgb", cfg.ledRgb);
  prefs.putString("defMode", cfg.defMode);
  prefs.end();
}

// ── WiFi ─────────────────────────────────────────────────────────────────────
static void startWifi() {
  if (cfg.wifi == "sta" && cfg.staSsid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.staSsid.c_str(), cfg.staPass.c_str());
    WiFi.setTxPower(WIFI_POWER_11dBm);
    Serial.printf("Joining WiFi \"%s\"", cfg.staSsid.c_str());
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) { delay(300); Serial.print("."); }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Joined. IP: "); Serial.println(WiFi.localIP());
      configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");
      return;
    }
    Serial.println("Join failed — falling back to hotspot.");
  }
  WiFi.mode(WIFI_AP);
  bool open = cfg.apPass.length() < 8;
  WiFi.softAP(cfg.apSsid.c_str(), open ? nullptr : cfg.apPass.c_str());
  // Cheap DevKits brown out on full-power WiFi bursts (reset loop: phone sees
  // "wrong password" / "can't join"). The phone is next to the box anyway.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  gApMode = true;
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.print("Hotspot \""); Serial.print(cfg.apSsid);
  Serial.print("\" up. Connect, then open http://"); Serial.print(WiFi.softAPIP()); Serial.println("/");
}

// ── WebSocket event sink ─────────────────────────────────────────────────────
static const char *resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Einschalten";
    case ESP_RST_SW: return "Software-Neustart";
    case ESP_RST_PANIC: return "ABSTURZ (Panic)";
    case ESP_RST_INT_WDT: return "ABSTURZ (Interrupt-Watchdog)";
    case ESP_RST_TASK_WDT: return "ABSTURZ (Task-Watchdog)";
    case ESP_RST_WDT: return "ABSTURZ (Watchdog)";
    case ESP_RST_BROWNOUT: return "UNTERSPANNUNG (Brownout) – anderes USB-Kabel/-Netzteil";
    case ESP_RST_EXT: return "Reset-Taste";
    case ESP_RST_DEEPSLEEP: return "Deep-Sleep";
    default: return "unbekannt";
  }
}

static void sinkEvent(const OpEvent &e) {
  JsonDocument doc;
  doc["type"] = e.type;
  if (e.type == "log" || e.type == "stage" || e.type == "done") doc["text"] = e.text;
  if (e.type == "done") doc["ok"] = e.ok;
  if (e.type == "progress") { doc["done"] = e.done; doc["total"] = e.total; doc["phase"] = e.phase; }
  if (e.type == "stage") doc["phase"] = e.phase;
  String out;
  serializeJson(doc, out);
  ws.textAll(out);
  panelTick(ops.busy(), ops.lastResult());  // keeps the LED blinking during long ops
  if (e.type == "log") logLine(e.text);
  if (e.type == "done") logLine(String(e.ok ? "[OK] " : "[FEHLER] ") + e.text);
}

// ── HTTP helpers ─────────────────────────────────────────────────────────────
static OpMode parseMode(const String &s) {
  if (s == "reset") return OpMode::reset;
  if (s == "race") return OpMode::race;
  return OpMode::normal;
}
static OpKind parseKind(const String &s) {
  if (s == "check") return OpKind::check;
  if (s == "dump") return OpKind::dump;
  if (s == "flashFull") return OpKind::flashFull;
  if (s == "flashSlot0") return OpKind::flashSlot0;
  if (s == "protectionCheck") return OpKind::protectionCheck;
  if (s == "rescue") return OpKind::rescue;
  if (s == "compat") return OpKind::compat;
  if (s == "wire") return OpKind::wire;
  return OpKind::none;
}

static void sendJson(AsyncWebServerRequest *req, const String &body, int code = 200) {
  req->send(code, "application/json", body);
}

static void routes() {
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    // gzip straight from flash: no RAM copy of the page (heap is tight on a
    // classic ESP32 with WiFi + the 128 KB flash buffer).
    AsyncWebServerResponse *res = req->beginResponse(200, "text/html", INDEX_HTML_GZ, INDEX_HTML_GZ_LEN);
    res->addHeader("Content-Encoding", "gzip");
    res->addHeader("Cache-Control", "no-store");
    req->send(res);
  });

  // Start an operation. Body: {"kind","mode","file","mcuModel"}.
  server.on("/api/op", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;  // only act on a complete (single-chunk) body
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) { sendJson(req, "{\"ok\":false,\"why\":\"bad JSON\"}"); return; }
    OpKind kind = parseKind(doc["kind"] | "");
    OpMode mode = parseMode(doc["mode"] | "normal");
    String mcu = doc["mcuModel"] | "";
    String file = doc["file"] | "";
    if (kind == OpKind::none) { sendJson(req, "{\"ok\":false,\"why\":\"unknown op\"}"); return; }
    String why;
    if (!ops.request(kind, mode, mcu, file, why)) {
      JsonDocument r; r["ok"] = false; r["why"] = why;
      String out; serializeJson(r, out); sendJson(req, out); return;
    }
    sendJson(req, "{\"ok\":true}");
  });

  server.on("/api/abort", HTTP_POST, [](AsyncWebServerRequest *req) {
    ops.abort();
    sendJson(req, "{\"ok\":true}");
  });

  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    doc["busy"] = ops.busy();
    String tn = at32.target().name;
    doc["target"] = (tn.length() && tn != "unknown") ? tn : "kein Ziel";
    doc["lastResult"] = ops.lastResult();
    doc["lastBackup"] = ops.lastBackupFile();
    doc["uid"] = ops.lastUid();
    doc["scooterName"] = scooterName(ops.lastUid());
    doc["sha"] = ops.lastSha();
    doc["version"] = NISA_VERSION;
    doc["default"] = defaultFile();
    doc["free"] = freeBytes();
    doc["total"] = totalBytes();
    doc["timeSet"] = time(nullptr) > 1700000000;
    doc["reset"] = resetReasonText();
    doc["uptime"] = millis() / 1000;
    doc["heap"] = ESP.getFreeHeap();
    doc["heapBlock"] = ESP.getMaxAllocHeap();
    String out; serializeJson(doc, out);
    sendJson(req, out);
  });

  // Browser clock → ESP clock (hotspot mode has no NTP). Body: {"epoch":<s>}
  server.on("/api/time", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) { sendJson(req, "{\"ok\":false}"); return; }
    int64_t epoch = doc["epoch"] | (int64_t)0;
    // Browser clock wins whenever the ESP clock is unset or off by > 2 s
    // (hotspot mode has no NTP; the ESP clock also drifts).
    time_t now = time(nullptr);
    if (epoch > 1700000000 && (now < 1700000000 || llabs((long long)now - (long long)epoch) > 2)) {
      struct timeval tv = {(time_t)epoch, 0};
      settimeofday(&tv, nullptr);
    }
    sendJson(req, "{\"ok\":true}");
  });

  // ── Files ──────────────────────────────────────────────────────────────────
  server.on("/api/files", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    JsonArray arr = doc["files"].to<JsonArray>();
    for (auto &f : listFirmware()) {
      JsonObject o = arr.add<JsonObject>();
      o["name"] = f.name;
      o["size"] = f.size;
    }
    doc["default"] = defaultFile();
    doc["free"] = freeBytes();
    doc["total"] = totalBytes();
    String out; serializeJson(doc, out);
    sendJson(req, out);
  });

  // Multipart upload of one .bin, streamed straight into LittleFS.
  server.on("/api/files", HTTP_POST,
            [](AsyncWebServerRequest *req) {
    UpState *st = (UpState *)req->_tempObject;
    JsonDocument r;
    if (!st) { r["ok"] = false; r["why"] = "Keine Datei empfangen."; }
    else if (st->err[0]) { r["ok"] = false; r["why"] = st->err; }
    else { r["ok"] = true; r["name"] = st->path; }
    String out; serializeJson(r, out);
    sendJson(req, out, r["ok"] ? 200 : 400);
  },
            [](AsyncWebServerRequest *req, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (index == 0) {
      UpState *st = (UpState *)req->_tempObject;
      if (!st) {
        st = (UpState *)calloc(1, sizeof(UpState));
        if (!st) return;
        req->_tempObject = st;
      }
      String path;
      if (gUpOwner || gOtaOwner) { upFail(st, "Es läuft bereits ein Upload."); return; }
      if (ops.busy()) { upFail(st, "Gerät beschäftigt — Upload abgelehnt."); return; }
      if (!sanitizeName(filename, path)) { upFail(st, "Ungültiger Dateiname (nur A–Z, 0–9, . _ -, Endung .bin, max. 48 Zeichen)."); return; }
      snprintf(st->path, sizeof st->path, "%s", path.c_str());
      if (!uploadNameAllowed(path)) { upFail(st, "Namen mit backup_ sind für automatische Backups reserviert."); return; }
      if (fileExists(path)) { upFail(st, "Datei existiert schon — erst löschen oder anders benennen."); return; }
      if (req->contentLength() + 4096 > freeBytes()) { upFail(st, "Nicht genug Speicher frei."); return; }
      LittleFS.remove(path + ".tmp");
      gUpFile = LittleFS.open(path + ".tmp", "w");
      if (!gUpFile) { upFail(st, "Datei konnte nicht angelegt werden."); return; }
      gUpOwner = req;
      st->owner = true;
      req->onDisconnect([req]() {
        if (gUpOwner == req) {
          if (gUpFile) gUpFile.close();
          UpState *s2 = (UpState *)req->_tempObject;
          if (s2) LittleFS.remove(String(s2->path) + ".tmp");
          gUpOwner = nullptr;
        }
      });
    }
    UpState *st = (UpState *)req->_tempObject;
    if (!st || !st->owner || gUpOwner != req) return;
    if (index + len > BACKUP_LENGTH) { upFail(st, "Datei größer als 128 KB."); return; }
    if (len && gUpFile.write(data, len) != len) { upFail(st, "Schreiben fehlgeschlagen (Speicher voll?)."); return; }
    if (final) {
      uint32_t total = index + len;
      gUpFile.flush();
      gUpFile.close();
      String tmp = String(st->path) + ".tmp";
      if (total == 0 || fileSize(tmp) != total) { upFail(st, total ? "Datei unvollständig gespeichert." : "Leere Datei."); return; }
      if (!LittleFS.rename(tmp, st->path)) { upFail(st, "Umbenennen fehlgeschlagen."); return; }
      gUpOwner = nullptr;
      st->owner = false;
      logLine(String("[datei] hochgeladen: ") + st->path + " (" + total + " Bytes)");
    }
  });

  server.on("/api/file", HTTP_GET, [](AsyncWebServerRequest *req) {
    String path;
    if (!req->hasParam("name") || !sanitizeName(req->getParam("name")->value(), path) || !fileExists(path)) {
      req->send(404, "text/plain", "nicht gefunden");
      return;
    }
    req->send(LittleFS, path, "application/octet-stream", true);
  });

  // Body: {"name":"…"}
  server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;
    JsonDocument doc;
    String path;
    if (deserializeJson(doc, data, len) || !sanitizeName(doc["name"] | "", path)) { sendJson(req, "{\"ok\":false,\"why\":\"Ungültiger Name\"}"); return; }
    if (ops.busy()) { sendJson(req, "{\"ok\":false,\"why\":\"Gerät beschäftigt\"}"); return; }
    bool ok = removeFile(path);
    if (ok) logLine(String("[datei] gelöscht: ") + path);
    sendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false,\"why\":\"Löschen fehlgeschlagen\"}");
  });

  // Body: {"name":"…"} or {"name":""} to clear.
  server.on("/api/default", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) { sendJson(req, "{\"ok\":false}"); return; }
    String name = doc["name"] | "";
    if (!name.length()) { setDefaultFile(""); sendJson(req, "{\"ok\":true}"); return; }
    String path;
    if (!sanitizeName(name, path) || !fileExists(path)) { sendJson(req, "{\"ok\":false,\"why\":\"Datei nicht gefunden\"}"); return; }
    if (classifyImage(fileSize(path)) == ImageKind::invalid) { sendJson(req, "{\"ok\":false,\"why\":\"Dateigröße ungültig\"}"); return; }
    setDefaultFile(path);
    logLine(String("[datei] Standard: ") + path);
    sendJson(req, "{\"ok\":true}");
  });

  server.on("/api/log.txt", HTTP_GET, [](AsyncWebServerRequest *req) {
    if (!LittleFS.exists(LOG_PATH)) { req->send(200, "text/plain", ""); return; }
    req->send(LittleFS, LOG_PATH, "text/plain; charset=utf-8", req->hasParam("download"));
  });

  server.on("/api/settings", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    doc["wifi"] = cfg.wifi;
    doc["apSsid"] = cfg.apSsid;
    doc["apPass"] = cfg.apPass;
    doc["staSsid"] = cfg.staSsid;
    doc["staPass"] = cfg.staPass;
    doc["pinClk"] = cfg.pinClk;
    doc["pinDio"] = cfg.pinDio;
    doc["pinRst"] = cfg.pinRst;
    doc["swdUs"] = cfg.swdUs;
    doc["pinBtn"] = cfg.pinBtn;
    doc["pinRgb"] = cfg.pinRgb;
    doc["ledRgb"] = cfg.ledRgb ? "rgb" : "mono";
    doc["defMode"] = cfg.defMode;
    JsonArray models = doc["mcuModels"].to<JsonArray>();
    for (auto &m : fwident::mcuModels()) models.add(m);
    String out; serializeJson(doc, out);
    sendJson(req, out);
  });

  server.on("/api/settings", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;  // only act on a complete (single-chunk) body
    if (ops.busy()) { sendJson(req, "{\"ok\":false,\"why\":\"Gerät beschäftigt — erst nach dem Vorgang speichern.\"}"); return; }
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) { sendJson(req, "{\"ok\":false}"); return; }
    cfg.wifi = doc["wifi"] | cfg.wifi;
    cfg.apSsid = doc["apSsid"] | cfg.apSsid;
    cfg.apPass = doc["apPass"] | cfg.apPass;
    cfg.staSsid = doc["staSsid"] | cfg.staSsid;
    cfg.staPass = doc["staPass"] | cfg.staPass;
    cfg.pinClk = doc["pinClk"] | cfg.pinClk;
    cfg.pinDio = doc["pinDio"] | cfg.pinDio;
    cfg.pinRst = doc["pinRst"] | cfg.pinRst;
    cfg.swdUs = doc["swdUs"] | cfg.swdUs;
    cfg.pinBtn = doc["pinBtn"] | cfg.pinBtn;
    cfg.pinRgb = doc["pinRgb"] | cfg.pinRgb;
    if (doc["ledRgb"].is<const char *>()) cfg.ledRgb = String((const char *)doc["ledRgb"]) == "rgb";
    cfg.defMode = doc["defMode"] | cfg.defMode;
    saveSettings();
    sendJson(req, "{\"ok\":true}");
    delay(300);
    ESP.restart();
  });


  // ── SHA-256 + firmware identity of one stored file (computed on demand) ──
  server.on("/api/fileinfo", HTTP_GET, [](AsyncWebServerRequest *req) {
    String path;
    if (!req->hasParam("name") || !sanitizeName(req->getParam("name")->value(), path) || !fileExists(path)) {
      req->send(404, "text/plain", "nicht gefunden");
      return;
    }
    JsonDocument doc;
    if (ops.busy() || gUpOwner) { doc["busy"] = true; String o; serializeJson(doc, o); sendJson(req, o); return; }
    File f = LittleFS.open(path, "r");
    if (!f) { req->send(500, "text/plain", "nicht lesbar"); return; }
    uint32_t size = f.size();
    Sha256 sh;
    uint8_t buf[512];
    while (true) {
      int n = f.read(buf, sizeof buf);
      if (n <= 0) break;
      sh.update(buf, n);
    }
    f.close();
    doc["size"] = size;
    doc["sha"] = sh.finishHex();
    ImageKind ik = classifyImage(size);
    doc["kind"] = ik == ImageKind::full ? "full" : (ik == ImageKind::slot0 ? "slot0" : "invalid");
    // Identity: needs a 64 KB scratch block; skipped when memory is tight.
    if (ik != ImageKind::invalid && ESP.getMaxAllocHeap() > 80000) {
      uint8_t *img = (uint8_t *)malloc(65536);
      if (img) {
        memset(img, 0xFF, 65536);
        File g = LittleFS.open(path, "r");
        if (g) {
          uint32_t at = ik == ImageKind::slot0 ? 0x1000 : 0;       // slot-0 files start at 0x1000 of the chip
          size_t want = 65536 - at;
          if (want > size) want = size;
          g.read(img + at, want);
          g.close();
          doc["ident"] = fwident::describe(img, 65536);
        }
        free(img);
      }
    }
    String uid;
    if (uidFromBackupPath(path, uid)) { doc["uid"] = uid; doc["scooter"] = scooterName(uid); }
    String out; serializeJson(doc, out);
    sendJson(req, out);
  });

  // ── Scooter names (stored in NVS, shown in the UI only) ──
  server.on("/api/scooters", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    JsonArray arr = doc["scooters"].to<JsonArray>();
    std::vector<String> seen;
    auto add = [&](const String &uid, bool hasFile) {
      for (auto &u : seen) if (u == uid) return;
      seen.push_back(uid);
      JsonObject o = arr.add<JsonObject>();
      o["uid"] = uid;
      o["name"] = scooterName(uid);
      o["first"] = fileExists(String("/fw/erstbackup_") + uid + ".bin");
      uint32_t n = 0;
      for (auto &f : listFirmware()) { String u; if (uidFromBackupPath(f.name, u) && u == uid) n++; }
      o["files"] = n;
      (void)hasFile;
    };
    for (auto &f : listFirmware()) { String u; if (uidFromBackupPath(f.name, u)) add(u, true); }
    if (ops.lastUid().length()) add(ops.lastUid(), false);
    String out; serializeJson(doc, out);
    sendJson(req, out);
  });

  // Body: {"uid":"…12 hex…","name":"…"}  (empty name removes it)
  server.on("/api/scooter", HTTP_POST, [](AsyncWebServerRequest *req) {},
            nullptr,
            [](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index + len != total) return;
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) { sendJson(req, "{\"ok\":false,\"why\":\"bad JSON\"}"); return; }
    String uid = doc["uid"] | "";
    String probe = String("/fw/backup_x_") + uid + ".bin";
    String check;
    if (uid.length() != 12 || !uidFromBackupPath(probe, check)) { sendJson(req, "{\"ok\":false,\"why\":\"Ungültige Chip-ID\"}"); return; }
    String raw = doc["name"] | "";
    raw.trim();
    namePrefs.begin("x3names", false);
    if (!raw.length()) {
      namePrefs.remove(uid.c_str());
    } else {
      String nm;
      if (!sanitizeScooterName(raw, nm)) { namePrefs.end(); sendJson(req, "{\"ok\":false,\"why\":\"Name: 1–32 Zeichen, keine Steuerzeichen\"}"); return; }
      namePrefs.putString(uid.c_str(), nm);
    }
    namePrefs.end();
    sendJson(req, "{\"ok\":true}");
  });

  // ── ESP firmware update (OTA). Multipart upload of the app image (…-firmware.bin). ──
  server.on("/api/ota", HTTP_POST,
            [](AsyncWebServerRequest *req) {
    OtaState *st = (OtaState *)req->_tempObject;
    JsonDocument r;
    if (!st) { r["ok"] = false; r["why"] = "Keine Datei empfangen."; }
    else if (st->err[0]) { r["ok"] = false; r["why"] = st->err; }
    else { r["ok"] = true; r["version"] = NISA_VERSION; }
    bool ok = r["ok"];
    String out; serializeJson(r, out);
    sendJson(req, out, ok ? 200 : 400);
    if (ok) gRestartAt = millis() + 1500;
  },
            [](AsyncWebServerRequest *req, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    OtaState *st = (OtaState *)req->_tempObject;
    if (index == 0) {
      if (!st) {
        st = (OtaState *)calloc(1, sizeof(OtaState));
        if (!st) return;
        req->_tempObject = st;
      }
      if (gOtaOwner || gUpOwner) { otaFail(st, "Es läuft bereits ein Upload."); return; }
      if (ops.busy()) { otaFail(st, "Gerät beschäftigt — Update abgelehnt."); return; }
      gOtaOwner = req;
      st->owner = true;
      ops.setLocked(true);
      req->onDisconnect([req]() {
        if (gOtaOwner == req) {
          OtaState *s2 = (OtaState *)req->_tempObject;
          if (s2 && s2->started && !s2->done) Update.abort();
          gOtaOwner = nullptr;
          ops.setLocked(false);
        }
      });
    }
    if (!st || !st->owner || gOtaOwner != req || st->err[0]) return;
    // Collect the first 64 bytes before starting: header check needs them.
    size_t used = 0;
    if (!st->started) {
      size_t n = sizeof st->head - st->headLen;
      if (n > len) n = len;
      memcpy(st->head + st->headLen, data, n);
      st->headLen += n;
      used = n;
      if (st->headLen < sizeof st->head && !final) return;
      String why = otaCheckHeader(st->head, st->headLen, THIS_CHIP_ID);
      if (why.length()) { otaFail(st, why.c_str()); return; }
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { otaFail(st, Update.errorString()); return; }
      st->started = true;
      if (Update.write(st->head, st->headLen) != st->headLen) { otaFail(st, Update.errorString()); return; }
    }
    if (len > used && Update.write(data + used, len - used) != len - used) { otaFail(st, Update.errorString()); return; }
    if (final) {
      if (!Update.end(true)) { otaFail(st, Update.errorString()); return; }
      st->done = true;
      gOtaOwner = nullptr;   // success: keep the lock; the device restarts right after the reply
      st->owner = false;
      logLine(String("[ota] ESP-Firmware aktualisiert (") + (index + len) + " Bytes) → Neustart");
    }
  });

  // Captive portal: phones probe these URLs after joining; answering with a
  // redirect makes them pop up the nisaflasher page on their own.
  auto toPortal = [](AsyncWebServerRequest *req) { req->redirect("http://192.168.4.1/"); };
  for (const char *u : {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html",
                        "/connecttest.txt", "/ncsi.txt", "/redirect", "/canonical.html", "/success.txt"})
    server.on(u, HTTP_ANY, toPortal);
  server.onNotFound([](AsyncWebServerRequest *req) {
    if (gApMode && !req->url().startsWith("/api/")) { req->redirect("http://192.168.4.1/"); return; }
    req->send(404, "text/plain", "not found");
  });
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nnisaflasher starting");
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);  // backup names + log in local time
  tzset();

  loadSettings();
  if (!storageBegin()) Serial.println("WARNING: LittleFS mount failed — no file storage.");
  panelBegin(cfg.pinBtn, cfg.pinRgb, cfg.ledRgb);
  Serial.printf("Neustart-Grund: %s\n", resetReasonText());
  logLine(String("[start] nisaflasher " + String(NISA_VERSION) + " gestartet · Grund: ") + resetReasonText());

  Serial.printf("Heap frei: %u Bytes, größter Block: %u Bytes\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  swd.configure(cfg.pinClk, cfg.pinDio, cfg.pinRst, (uint8_t)cfg.swdUs);
  at32.setLog([](const String &l) { OpEvent e; e.type = "log"; e.text = l; sinkEvent(e); });
  ops.setSink(sinkEvent);

  startWifi();
  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("mDNS: http://%s.local/\n", MDNS_HOSTNAME);
  }
  routes();
  server.begin();
  Serial.println("Web server up on port 80.");
  Serial.printf("Heap nach WLAN: %u Bytes, größter Block: %u Bytes\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

// Hardware button: short = backup, long (>= 3 s) = flash the default file.
static void handleButton() {
  Press p = panelTakePress();
  if (p == Press::none) return;
  String why;
  OpMode mode = parseMode(cfg.defMode);
  if (p == Press::shortPress) {
    logLine("[knopf] kurz → Backup");
    if (!ops.request(OpKind::dump, mode, "", "", why)) logLine(String("[knopf] abgelehnt: ") + why);
    return;
  }
  String def = defaultFile();
  if (!def.length()) {
    OpEvent e; e.type = "done"; e.ok = false; e.text = "Knopf lang: keine Standard-Datei gesetzt.";
    sinkEvent(e);
    ops.markFailed();
    return;
  }
  OpKind kind = classifyImage(fileSize(def)) == ImageKind::full ? OpKind::flashFull : OpKind::flashSlot0;
  logLine(String("[knopf] lang → flashe Standard ") + def);
  if (!ops.request(kind, mode, "", def, why)) {
    OpEvent e; e.type = "done"; e.ok = false; e.text = String("Knopf: ") + why;
    sinkEvent(e);
    ops.markFailed();
  }
}

void loop() {
  if (gApMode) dns.processNextRequest();
  panelTick(ops.busy(), ops.lastResult());
  handleButton();
  ops.loopTick();
  ws.cleanupClients();
  if (gRestartAt && (int32_t)(millis() - gRestartAt) >= 0) ESP.restart();
  delay(1);
}
