/*
 * Filename   : Logger.h
 * Description: SPIFFS-backed event logger.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <FS.h>
#include <SPIFFS.h>
#include <time.h>

#define LOG_FILE "/events.log"
#define LOG_MAX_BYTES 8192

static bool spiffs_ready = false;

inline String logger_timestamp() {
  struct tm timeInfo;
  if (getLocalTime(&timeInfo)) {
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeInfo);
    return String(buf);
  }
  return String("uptime:") + String(millis() / 1000UL) + String("s");
}

inline void logger_init() {
  spiffs_ready = SPIFFS.begin(true);
  if (!spiffs_ready) {
    Serial.println("[Logger] SPIFFS mount failed.");
    return;
  }
  configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("[Logger] Logger initialized.");
}

inline void logger_write(const char* event) {
  const String line = "[" + logger_timestamp() + "] " + String(event);
  Serial.println(String("[Logger] ") + line);

  if (!spiffs_ready) {
    return;
  }

  if (SPIFFS.exists(LOG_FILE)) {
    File oldFile = SPIFFS.open(LOG_FILE, FILE_READ);
    if (oldFile) {
      const size_t currentSize = oldFile.size();
      oldFile.close();
      if (currentSize > LOG_MAX_BYTES) {
        SPIFFS.remove(LOG_FILE);
        Serial.println("[Logger] Log rotated.");
      }
    }
  }

  File file = SPIFFS.open(LOG_FILE, FILE_APPEND);
  if (!file) {
    Serial.println("[Logger] Failed to open log file.");
    return;
  }
  file.println(line);
  file.close();
}

inline void logger_dump() {
  if (!spiffs_ready || !SPIFFS.exists(LOG_FILE)) {
    Serial.println("[Logger] No log file available.");
    return;
  }
  File file = SPIFFS.open(LOG_FILE, FILE_READ);
  if (!file) {
    Serial.println("[Logger] Failed to open log for dump.");
    return;
  }
  Serial.println("[Logger] Dump begin:");
  while (file.available()) {
    Serial.write(file.read());
  }
  file.close();
  Serial.println("\n[Logger] Dump end.");
}

inline void logger_clear() {
  if (spiffs_ready && SPIFFS.exists(LOG_FILE)) {
    SPIFFS.remove(LOG_FILE);
  }
  Serial.println("[Logger] Log cleared.");
}

inline size_t logger_size() {
  if (!spiffs_ready || !SPIFFS.exists(LOG_FILE)) {
    return 0;
  }
  File file = SPIFFS.open(LOG_FILE, FILE_READ);
  if (!file) {
    return 0;
  }
  const size_t sizeBytes = file.size();
  file.close();
  return sizeBytes;
}
