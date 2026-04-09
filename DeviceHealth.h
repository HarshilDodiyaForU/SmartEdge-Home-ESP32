/*
 * Filename   : DeviceHealth.h
 * Description: Device diagnostics and watchdog checks.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkEdgent.h>

#define HEALTH_REPORT_INTERVAL_MS 60000UL
#define HEALTH_MIN_HEAP_BYTES 10240UL

inline void logger_write(const char* event);

static unsigned long lastHealthMs = 0;
static unsigned long bootTimeMs = 0;

inline void health_init() {
  bootTimeMs = millis();
  lastHealthMs = 0;
  Serial.println("[Health] Health monitor initialized.");
}

inline unsigned long health_uptimeMin() {
  return (millis() - bootTimeMs) / 60000UL;
}

inline String health_uptimeStr() {
  const unsigned long sec = (millis() - bootTimeMs) / 1000UL;
  const unsigned long days = sec / 86400UL;
  const unsigned long hrs = (sec % 86400UL) / 3600UL;
  const unsigned long mins = (sec % 3600UL) / 60UL;
  const unsigned long secs = sec % 60UL;
  return String(days) + "d " + String(hrs) + "h " + String(mins) + "m " + String(secs) + "s";
}

inline void health_run() {
  const unsigned long nowMs = millis();
  if ((nowMs - lastHealthMs) < HEALTH_REPORT_INTERVAL_MS) {
    return;
  }
  lastHealthMs = nowMs;

  const uint32_t freeHeap = ESP.getFreeHeap();
  const int32_t rssi = WiFi.RSSI();
  const unsigned long uptimeMin = health_uptimeMin();
  const String uptimeTxt = health_uptimeStr();

  Serial.printf("[Health] Uptime:%s Heap:%lu RSSI:%ld\n", uptimeTxt.c_str(), static_cast<unsigned long>(freeHeap), static_cast<long>(rssi));

  if (Blynk.connected()) {
    Blynk.virtualWrite(5, uptimeMin);
    Blynk.virtualWrite(6, freeHeap);
    Blynk.virtualWrite(7, rssi);
  }

  const String info = String("Health uptime=") + uptimeTxt + " heap=" + String(freeHeap) + " rssi=" + String(rssi);
  logger_write(info.c_str());

  if (freeHeap < HEALTH_MIN_HEAP_BYTES) {
    logger_write("Critical heap low. Restarting MCU.");
    Serial.println("[Health] Heap below threshold, restarting.");
    ESP.restart();
  }
}
