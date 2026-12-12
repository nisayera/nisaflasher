// Host tests for nisaflasher's pure logic (nisa_logic.cpp).
#include <cassert>
#include <cstdio>

#include "nisa_logic.h"

static void eq(const String &a, const char *b) {
  if (strcmp(a.c_str(), b) != 0) { printf("FAIL: \"%s\" != \"%s\"\n", a.c_str(), b); assert(false); }
}

int main() {
  // classifyImage
  assert(classifyImage(131072) == ImageKind::full);
  assert(classifyImage(4096) == ImageKind::slot0);
  assert(classifyImage(126976) == ImageKind::slot0);
  assert(classifyImage(126977) == ImageKind::invalid);
  assert(classifyImage(0) == ImageKind::invalid);
  assert(classifyImage(131073) == ImageKind::invalid);

  // backupFileName
  const uint32_t uid[3] = {0x11223344, 0x55667788, 0x99AABBCC};
  eq(backupFileName(1765560000, 0, uid), "/fw/backup_20251212-172000_778899aabbcc.bin");
  eq(backupFileName(0, 7, uid), "/fw/backup_n7_778899aabbcc.bin");
  eq(backupFileName(-5, 12, nullptr), "/fw/backup_n12_uid-unbekannt.bin");

  // sanitizeName
  String out;
  assert(!sanitizeName("../x.bin", out));
  assert(!sanitizeName("a/b.bin", out));
  assert(!sanitizeName("stock 1.5.2.bin", out));
  assert(!sanitizeName("stock.txt", out));
  assert(!sanitizeName(".bin", out));
  assert(!sanitizeName("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.bin", out));  // 49 chars
  assert(sanitizeName("stock_1.5.2.bin", out)); eq(out, "/fw/stock_1.5.2.bin");
  assert(sanitizeName("/fw/custom-zt3.BIN", out)); eq(out, "/fw/custom-zt3.BIN");

  // uploadNameAllowed: backups can never be created/overwritten by upload
  assert(!uploadNameAllowed("/fw/backup_20261212-210512_778899aabbcc.bin"));
  assert(!uploadNameAllowed("/fw/BACKUP_x.bin"));
  assert(uploadNameAllowed("/fw/stock_1.5.2.bin"));
  assert(uploadNameAllowed("/fw/my_backup.bin"));

  // firstBackupName: one protected "first backup" per chip
  eq(firstBackupName(uid), "/fw/erstbackup_778899aabbcc.bin");
  assert(!uploadNameAllowed("/fw/erstbackup_778899aabbcc.bin"));
  assert(!uploadNameAllowed("/fw/ERSTBACKUP_x.bin"));

  // classifyPress
  assert(classifyPress(0) == Press::none);
  assert(classifyPress(49) == Press::none);
  assert(classifyPress(50) == Press::shortPress);
  assert(classifyPress(1499) == Press::shortPress);
  assert(classifyPress(1500) == Press::none);
  assert(classifyPress(2999) == Press::none);
  assert(classifyPress(3000) == Press::longPress);
  assert(classifyPress(20000) == Press::longPress);

  // ledColor
  assert(ledColor(LedState::idle, 0) == 0x0000FF);
  assert(ledColor(LedState::ok, 12345) == 0x00FF00);
  assert(ledColor(LedState::error, 12345) == 0xFF0000);
  assert(ledColor(LedState::busy, 0) == 0xFFB000);
  assert(ledColor(LedState::busy, 250) == 0x000000);
  assert(ledColor(LedState::busy, 500) == 0xFFB000);
  assert(ledColor(LedState::armed, 0) == 0xFFFFFF);

  // monoLed: single-colour onboard LED patterns
  assert(monoLed(LedState::idle, 0) == true);      // short blip every 2 s
  assert(monoLed(LedState::idle, 100) == false);
  assert(monoLed(LedState::idle, 2000) == true);
  assert(monoLed(LedState::busy, 0) == true);      // 4 Hz
  assert(monoLed(LedState::busy, 130) == false);
  assert(monoLed(LedState::busy, 250) == true);
  assert(monoLed(LedState::ok, 777) == true);      // steady on
  assert(monoLed(LedState::armed, 0) == true);     // lights up solid = release now
  assert(monoLed(LedState::armed, 1000) == true);
  assert(monoLed(LedState::error, 0) == true);     // 3 flashes, then pause
  assert(monoLed(LedState::error, 150) == false);
  assert(monoLed(LedState::error, 300) == true);
  assert(monoLed(LedState::error, 600) == true);
  assert(monoLed(LedState::error, 1000) == false);
  assert(monoLed(LedState::error, 1500) == true);

  puts("test_logic: all passed");
  return 0;
}
