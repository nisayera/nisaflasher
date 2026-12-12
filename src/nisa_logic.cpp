#include "nisa_logic.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

ImageKind classifyImage(uint32_t size) {
  if (size == 131072) return ImageKind::full;
  if (size >= 1 && size <= 131072 - 0x1000) return ImageKind::slot0;
  return ImageKind::invalid;
}

String uid12(const uint32_t *uid) {
  char full[20];
  snprintf(full, sizeof full, "%08lx%08lx", (unsigned long)uid[1], (unsigned long)uid[2]);
  return String(full + 4);  // last 12 hex digits
}

String firstBackupName(const uint32_t *uid) {
  char name[48];
  snprintf(name, sizeof name, "/fw/erstbackup_%s.bin", uid12(uid).c_str());
  return String(name);
}

String backupFileName(int64_t epoch, uint32_t seq, const uint32_t *uid) {
  char id[24];
  snprintf(id, sizeof id, "%s", uid ? uid12(uid).c_str() : "uid-unbekannt");
  char name[80];
  if (epoch > 0) {
    time_t t = (time_t)epoch;
    struct tm tmv;
    gmtime_r(&t, &tmv);
    snprintf(name, sizeof name, "/fw/backup_%04d%02d%02d-%02d%02d%02d_%s.bin", tmv.tm_year + 1900,
             tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec, id);
  } else {
    snprintf(name, sizeof name, "/fw/backup_n%lu_%s.bin", (unsigned long)seq, id);
  }
  return String(name);
}

bool sanitizeName(const String &in, String &out) {
  const char *s = in.c_str();
  if (strncmp(s, "/fw/", 4) == 0) s += 4;
  size_t n = strlen(s);
  if (n < 5 || n > 48) return false;
  if (strstr(s, "..")) return false;
  for (size_t i = 0; i < n; i++) {
    char c = s[i];
    bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
              c == '_' || c == '-';
    if (!ok) return false;
  }
  const char *ext = s + n - 4;
  if (strcasecmp(ext, ".bin") != 0) return false;
  char buf[64];
  snprintf(buf, sizeof buf, "/fw/%s", s);
  out = String(buf);
  return true;
}

Press classifyPress(uint32_t heldMs) {
  if (heldMs >= LONG_PRESS_MS) return Press::longPress;
  if (heldMs >= 50 && heldMs < 1500) return Press::shortPress;
  return Press::none;
}

uint32_t ledColor(LedState s, uint32_t nowMs) {
  switch (s) {
    case LedState::idle: return 0x0000FF;
    case LedState::ok: return 0x00FF00;
    case LedState::error: return 0xFF0000;
    case LedState::armed: return 0xFFFFFF;
    case LedState::busy: return (nowMs % 500) < 250 ? 0xFFB000 : 0x000000;
  }
  return 0;
}

bool uploadNameAllowed(const String &path) {
  const char *s = path.c_str();
  if (strncmp(s, "/fw/", 4) == 0) s += 4;
  return strncasecmp(s, "backup_", 7) != 0 && strncasecmp(s, "erstbackup_", 11) != 0;
}

bool monoLed(LedState s, uint32_t nowMs) {
  switch (s) {
    case LedState::idle: return (nowMs % 2000) < 100;
    case LedState::busy: return (nowMs % 250) < 125;
    case LedState::ok: return true;
    case LedState::armed: return true;   // held long enough: solid on → release
    case LedState::error: {
      uint32_t t = nowMs % 1500;
      return t < 900 && (t % 300) < 100;
    }
  }
  return false;
}
