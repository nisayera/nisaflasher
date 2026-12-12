#include "storage.h"

#include <LittleFS.h>
#include <Preferences.h>
#include <algorithm>
#include <time.h>

static const uint32_t LOG_MAX = 64 * 1024;
static bool gMounted = false;

bool storageBegin() {
  gMounted = LittleFS.begin(true);  // format if the partition is empty/corrupt
  if (gMounted && !LittleFS.exists("/fw")) LittleFS.mkdir("/fw");
  // Remove leftovers of interrupted saves/uploads.
  if (gMounted) {
    std::vector<String> junk;
    File dir = LittleFS.open("/fw");
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String n = String("/fw/") + f.name();
      if (n.endsWith(".tmp")) junk.push_back(n);
    }
    dir.close();
    for (auto &j : junk) LittleFS.remove(j);
  }
  return gMounted;
}

std::vector<FileInfo> listFirmware() {
  std::vector<FileInfo> out;
  if (!gMounted) return out;
  File dir = LittleFS.open("/fw");
  if (!dir || !dir.isDirectory()) return out;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (f.isDirectory()) continue;
    String n = String("/fw/") + f.name();
    if (n.endsWith(".tmp")) continue;
    out.push_back({n, (uint32_t)f.size()});
  }
  std::sort(out.begin(), out.end(), [](const FileInfo &a, const FileInfo &b) { return a.name < b.name; });
  return out;
}

bool fileExists(const String &path) { return gMounted && LittleFS.exists(path); }

uint32_t fileSize(const String &path) {
  if (!fileExists(path)) return 0;
  File f = LittleFS.open(path, "r");
  uint32_t n = f ? f.size() : 0;
  f.close();
  return n;
}

uint32_t freeBytes() { return gMounted ? (uint32_t)(LittleFS.totalBytes() - LittleFS.usedBytes()) : 0; }
uint32_t totalBytes() { return gMounted ? (uint32_t)LittleFS.totalBytes() : 0; }

bool saveFile(const String &path, const uint8_t *data, uint32_t len, String &err) {
  if (!gMounted) { err = "Dateisystem nicht verfügbar"; return false; }
  if (freeBytes() < len + 4096) {
    err = String("Speicher voll (frei: ") + (freeBytes() / 1024) + " KB, nötig: " + (len / 1024 + 4) + " KB)";
    return false;
  }
  String tmp = path + ".tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) { err = "Datei konnte nicht angelegt werden"; return false; }
  size_t w = f.write(data, len);
  f.flush();
  f.close();
  if (w != len) { LittleFS.remove(tmp); err = "Schreiben unvollständig (Speicher voll?)"; return false; }
  // Read back and compare: a buffered write can report success while the
  // final flush failed. Only a byte-exact copy counts as saved.
  File chk = LittleFS.open(tmp, "r");
  if (!chk || chk.size() != len) {
    if (chk) chk.close();
    LittleFS.remove(tmp);
    err = "Gespeicherte Datei unvollständig (Speicher voll?)";
    return false;
  }
  uint8_t tmpbuf[512];
  for (uint32_t off = 0; off < len;) {
    uint32_t n = len - off < sizeof tmpbuf ? len - off : sizeof tmpbuf;
    if (chk.read(tmpbuf, n) != n || memcmp(tmpbuf, data + off, n) != 0) {
      chk.close();
      LittleFS.remove(tmp);
      err = "Gespeicherte Datei weicht ab — nicht gespeichert";
      return false;
    }
    off += n;
  }
  chk.close();
  if (LittleFS.exists(path)) LittleFS.remove(path);
  if (!LittleFS.rename(tmp, path)) { LittleFS.remove(tmp); err = "Umbenennen fehlgeschlagen"; return false; }
  return true;
}

bool loadFile(const String &path, uint8_t *dst, uint32_t cap, uint32_t &len, String &err) {
  len = 0;
  if (!fileExists(path)) { err = String("Datei nicht gefunden: ") + path; return false; }
  File f = LittleFS.open(path, "r");
  if (!f) { err = "Datei konnte nicht geöffnet werden"; return false; }
  uint32_t n = f.size();
  if (n > cap) { f.close(); err = "Datei zu groß"; return false; }
  size_t r = f.read(dst, n);
  f.close();
  if (r != n) { err = "Lesen unvollständig"; return false; }
  len = n;
  return true;
}

String defaultFile() {
  Preferences p;
  p.begin("nisa", true);
  String d = p.getString("default", "");
  p.end();
  if (d.length() && !fileExists(d)) return "";
  return d;
}

void setDefaultFile(const String &path) {
  Preferences p;
  p.begin("nisa", false);
  p.putString("default", path);
  p.end();
}

bool removeFile(const String &path) {
  if (!fileExists(path)) return false;
  bool ok = LittleFS.remove(path);
  Preferences p;
  p.begin("nisa", true);
  String d = p.getString("default", "");
  p.end();
  if (ok && d == path) setDefaultFile("");
  return ok;
}

uint32_t nextSeq() {
  Preferences p;
  p.begin("nisa", false);
  uint32_t s = p.getUInt("seq", 0) + 1;
  p.putUInt("seq", s);
  p.end();
  return s;
}

void logLine(const String &line) {
  if (!gMounted) return;
  if (fileSize(LOG_PATH) > LOG_MAX) {
    if (LittleFS.exists(LOG_OLD_PATH)) LittleFS.remove(LOG_OLD_PATH);
    LittleFS.rename(LOG_PATH, LOG_OLD_PATH);
  }
  File f = LittleFS.open(LOG_PATH, "a");
  if (!f) return;
  char ts[24];
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm tmv;
    localtime_r(&now, &tmv);
    strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &tmv);
  } else {
    snprintf(ts, sizeof ts, "+%lus", (unsigned long)(millis() / 1000));
  }
  f.printf("%s %s\n", ts, line.c_str());
  f.close();
}
