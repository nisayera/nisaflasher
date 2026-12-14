// Host tests for nisaflasher's pure logic (nisa_logic.cpp).
#include <cassert>
#include <cstdio>

#include <cstdlib>
#include <ctime>
#include <cstring>

#include "nisa_logic.h"
#include "sha256.h"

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

  // backupFileName (local time: Berlin, winter = UTC+1)
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
  const uint32_t uid[3] = {0x11223344, 0x55667788, 0x99AABBCC};
  eq(backupFileName(1765560000, 0, uid), "/fw/backup_20251212-182000_778899aabbcc.bin");
  eq(backupFileName(1782820800, 0, uid), "/fw/backup_20260630-140000_778899aabbcc.bin");  // summer = UTC+2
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

  // uidFromBackupPath
  String u;
  assert(uidFromBackupPath("/fw/erstbackup_778899aabbcc.bin", u)); eq(u, "778899aabbcc");
  assert(uidFromBackupPath("/fw/backup_20251212-182000_778899aabbcc.bin", u)); eq(u, "778899aabbcc");
  assert(uidFromBackupPath("/fw/backup_n7_778899aabbcc.bin", u)); eq(u, "778899aabbcc");
  assert(!uidFromBackupPath("/fw/backup_n12_uid-unbekannt.bin", u));
  assert(!uidFromBackupPath("/fw/stock_1.5.2.bin", u));
  assert(!uidFromBackupPath("/fw/erstbackup_XYZ.bin", u));

  // sanitizeScooterName: UI only, so spaces and umlauts are fine
  assert(sanitizeScooterName("  ZT3 Daniel ", u)); eq(u, "ZT3 Daniel");
  assert(sanitizeScooterName("Röller 2", u));
  assert(!sanitizeScooterName("   ", u));
  assert(!sanitizeScooterName("", u));
  assert(!sanitizeScooterName("a\nb", u));
  assert(!sanitizeScooterName("123456789012345678901234567890123", u));  // 33 bytes

  // otaCheckHeader: app image of the right chip only
  uint8_t h[64];
  memset(h, 0, sizeof h);
  h[0] = 0xE9; h[12] = 0; h[13] = 0; h[0x20] = 0x32; h[0x21] = 0x54; h[0x22] = 0xCD; h[0x23] = 0xAB;
  eq(otaCheckHeader(h, 64, 0), "");
  eq(otaCheckHeader(h, 64, 5), "Die Datei ist für einen anderen ESP-Chip gebaut.");
  h[12] = 9; eq(otaCheckHeader(h, 64, 9), ""); h[12] = 0;
  assert(otaCheckHeader(h, 10, 0).length() > 0);       // too short
  h[0] = 0x00; assert(otaCheckHeader(h, 64, 0).length() > 0); h[0] = 0xE9;
  h[0x20] = 0;                                          // merged/bootloader: no app descriptor
  assert(otaCheckHeader(h, 64, 0).startsWith("Das ist kein App-Image"));

  // wireVerdict
  assert(wireVerdict(true, false, false) == WireResult::ok);
  assert(wireVerdict(true, true, true) == WireResult::ok);
  assert(wireVerdict(false, true, false) == WireResult::swapped);
  assert(wireVerdict(false, false, true) == WireResult::needsReset);
  assert(wireVerdict(false, false, false) == WireResult::nothing);
  assert(wireText(WireResult::nothing, true).length() > wireText(WireResult::nothing, false).length());

  // Sha256 (FIPS 180-4 vectors)
  {
    Sha256 s;
    eq(s.finishHex(), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    s.reset(); s.update((const uint8_t *)"abc", 3);
    eq(s.finishHex(), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    s.reset();
    const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    s.update((const uint8_t *)m, strlen(m));
    eq(s.finishHex(), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    s.reset();  // one million 'a', fed in odd chunk sizes
    uint8_t chunk[137]; memset(chunk, 'a', sizeof chunk);
    size_t left = 1000000;
    while (left) { size_t n = left < sizeof chunk ? left : sizeof chunk; s.update(chunk, n); left -= n; }
    eq(s.finishHex(), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
  }

  puts("test_logic: all passed");
  // slot0HeadCheck: real decrypted kasai VCU slot 0 vs. the encrypted package bytes
  {
    const uint8_t okHead[8] = {0x90, 0x3d, 0x00, 0x20, 0x89, 0x11, 0x00, 0x08};   // SP 0x20003d90, reset 0x08001189
    const uint8_t encHead[8] = {0x57, 0x16, 0xfa, 0x52, 0x8e, 0x23, 0x7b, 0x5f};  // start of FIRM.bin.enc
    eq(slot0HeadCheck(okHead, 8), "");
    assert(slot0HeadCheck(encHead, 8).length() > 0);
    assert(slot0HeadCheck(okHead, 7).length() > 0);
    const uint8_t evenReset[8] = {0x90, 0x3d, 0x00, 0x20, 0x88, 0x11, 0x00, 0x08};  // Thumb bit missing
    assert(slot0HeadCheck(evenReset, 8).length() > 0);
    const uint8_t bootReset[8] = {0x90, 0x3d, 0x00, 0x20, 0x89, 0x01, 0x00, 0x08};  // reset inside bootloader
    assert(slot0HeadCheck(bootReset, 8).length() > 0);
    const uint8_t blank[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    assert(slot0HeadCheck(blank, 8).length() > 0);
  }
  return 0;
}
