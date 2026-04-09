/*
 * Filename   : EnergyMonitor.h
 * Description: Runtime energy and usage monitoring.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <BlynkEdgent.h>

#define ENERGY_REPORT_INTERVAL_MS 30000UL

static const float devicePowerW[4] = {75.0f, 15.0f, 1500.0f, 500.0f};
static unsigned long onStartTime[4] = {0, 0, 0, 0};
static float totalOnSec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
static bool deviceOn[4] = {false, false, false, false};
static unsigned long lastReportMs = 0;

inline void energy_onStateChange(int index, bool newState) {
  if (index < 0 || index > 3) {
    return;
  }
  const unsigned long nowMs = millis();
  if (newState && !deviceOn[index]) {
    onStartTime[index] = nowMs;
    deviceOn[index] = true;
    Serial.printf("[Energy] Device %d ON session started.\n", index);
  } else if (!newState && deviceOn[index]) {
    const float elapsedSec = (nowMs - onStartTime[index]) / 1000.0f;
    totalOnSec[index] += elapsedSec;
    deviceOn[index] = false;
    Serial.printf("[Energy] Device %d OFF. Session: %.2fs Total: %.2fs\n", index, elapsedSec, totalOnSec[index]);
  }
}

inline float energy_getWh(int index) {
  if (index < 0 || index > 3) {
    return 0.0f;
  }
  float effectiveSec = totalOnSec[index];
  if (deviceOn[index]) {
    effectiveSec += (millis() - onStartTime[index]) / 1000.0f;
  }
  return (devicePowerW[index] * effectiveSec) / 3600.0f;
}

inline float energy_getRuntimeMin(int index) {
  if (index < 0 || index > 3) {
    return 0.0f;
  }
  float effectiveSec = totalOnSec[index];
  if (deviceOn[index]) {
    effectiveSec += (millis() - onStartTime[index]) / 1000.0f;
  }
  return effectiveSec / 60.0f;
}

inline void energy_init() {
  lastReportMs = millis();
  Serial.println("[Energy] Energy monitor initialized.");
}

inline void energy_run() {
  const unsigned long nowMs = millis();
  if ((nowMs - lastReportMs) < ENERGY_REPORT_INTERVAL_MS) {
    return;
  }
  lastReportMs = nowMs;

  if (Blynk.connected()) {
    Blynk.virtualWrite(V8, energy_getWh(0));
    Blynk.virtualWrite(V9, energy_getWh(1));
    Blynk.virtualWrite(V10, energy_getWh(2));
    Blynk.virtualWrite(V11, energy_getWh(3));
  }

  Serial.printf("[Energy] Wh => Fan:%.2f Light:%.2f AC:%.2f Pump:%.2f\n",
                energy_getWh(0), energy_getWh(1), energy_getWh(2), energy_getWh(3));
}

inline void energy_reset() {
  for (int i = 0; i < 4; i++) {
    onStartTime[i] = 0;
    totalOnSec[i] = 0.0f;
    deviceOn[i] = false;
  }
  Serial.println("[Energy] Counters reset.");
}
