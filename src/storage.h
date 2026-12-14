// nisaflasher — file storage on the ESP32's own flash (LittleFS) + small NVS
// state (default file, backup counter) + the rotating log file.
#pragma once
#include <Arduino.h>
#include <vector>

struct FileInfo {
  String name;    // full path, e.g. "/fw/stock_1.5.2.bin"
  uint32_t size;
};

bool storageBegin();                      // mount (formats on first boot)
std::vector<FileInfo> listFirmware();     // all files in /fw, sorted by name
bool fileExists(const String &path);
uint32_t fileSize(const String &path);    // 0 if missing
bool readHead(const String &path, uint8_t *dst, size_t n);  // first n bytes; false if short/missing
// Atomic save: refuses when free space < len + 4096, writes .tmp then renames.
bool saveFile(const String &path, const uint8_t *data, uint32_t len, String &err);
bool loadFile(const String &path, uint8_t *dst, uint32_t cap, uint32_t &len, String &err);
// Segmented variants (the 128 KB image lives in two 64 KB heap blocks).
bool saveSegments(const String &path, uint8_t *const *segs, uint32_t segLen, int nSegs, uint32_t len, String &err);
bool loadSegments(const String &path, uint8_t *const *segs, uint32_t segLen, int nSegs, uint32_t &len, String &err);
bool removeFile(const String &path);      // clears the default if it pointed here
String defaultFile();                     // "" when none / file gone
void setDefaultFile(const String &path);
uint32_t nextSeq();                       // monotonically increasing (NVS)
uint32_t freeBytes();
uint32_t totalBytes();

// Log: appends to /log.txt; > 64 KB → renamed to /log.old.txt.
void logLine(const String &line);
static const char LOG_PATH[] = "/log.txt";
static const char LOG_OLD_PATH[] = "/log.old.txt";
