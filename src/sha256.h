// nisaflasher — small self-contained SHA-256 (no mbedtls dependency, host-testable).
#pragma once
#include <Arduino.h>
#include <stdint.h>
#include <stddef.h>

class Sha256 {
 public:
  Sha256() { reset(); }
  void reset();
  void update(const uint8_t *data, size_t len);
  void finish(uint8_t out[32]);
  String finishHex();  // 64 lowercase hex digits

 private:
  void block(const uint8_t *p);
  uint32_t _h[8];
  uint8_t _buf[64];
  uint32_t _bufLen;
  uint64_t _total;
};
