/*
 * Filename   : Scheduler.h
 * Description: Time-based relay automation.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <time.h>
#include <BlynkEdgent.h>

#define SCHEDULER_CHECK_INTERVAL_MS 30000UL

extern void setRelay(int index, bool state);
extern void saveRelayState(int index, uint8_t val);
extern const char* DeviceName[4];
inline void logger_write(const char* event);

struct Schedule {
  bool enabled;
  uint8_t onHour;
  uint8_t onMin;
  uint8_t offHour;
  uint8_t offMin;
};

static Schedule deviceSchedule[4] = {
  {true, 22, 0, 6, 0},
  {true, 18, 30, 23, 0},
  {false, 14, 0, 16, 0},
  {true, 7, 0, 7, 15}
};

static unsigned long lastSchedulerMs = 0;
static int lastSchedulerMin = -1;

inline bool timeMatches(struct tm& t, uint8_t hour, uint8_t minute) {
  return (t.tm_hour == hour && t.tm_min == minute);
}

inline void scheduler_init() {
  Serial.println("[Scheduler] Loaded schedules:");
  for (int i = 0; i < 4; i++) {
    if (deviceSchedule[i].enabled) {
      Serial.printf("[Scheduler] %s ON %02u:%02u OFF %02u:%02u\n",
                    DeviceName[i],
                    deviceSchedule[i].onHour, deviceSchedule[i].onMin,
                    deviceSchedule[i].offHour, deviceSchedule[i].offMin);
    }
  }
}

inline void scheduler_run() {
  const unsigned long nowMs = millis();
  if ((nowMs - lastSchedulerMs) < SCHEDULER_CHECK_INTERVAL_MS) {
    return;
  }
  lastSchedulerMs = nowMs;

  struct tm timeInfo;
  if (!getLocalTime(&timeInfo)) {
    return;
  }

  const int currentMinute = (timeInfo.tm_hour * 60) + timeInfo.tm_min;
  if (currentMinute == lastSchedulerMin) {
    return;
  }
  lastSchedulerMin = currentMinute;

  for (int i = 0; i < 4; i++) {
    if (!deviceSchedule[i].enabled) {
      continue;
    }

    if (timeMatches(timeInfo, deviceSchedule[i].onHour, deviceSchedule[i].onMin)) {
      setRelay(i, true);
      saveRelayState(i, 1);
      if (Blynk.connected()) {
        Blynk.virtualWrite(i + 1, 1);
      }
      const String msg = String("Scheduler ON -> ") + DeviceName[i];
      logger_write(msg.c_str());
      Serial.printf("[Scheduler] %s turned ON by schedule.\n", DeviceName[i]);
    }

    if (timeMatches(timeInfo, deviceSchedule[i].offHour, deviceSchedule[i].offMin)) {
      setRelay(i, false);
      saveRelayState(i, 0);
      if (Blynk.connected()) {
        Blynk.virtualWrite(i + 1, 0);
      }
      const String msg = String("Scheduler OFF -> ") + DeviceName[i];
      logger_write(msg.c_str());
      Serial.printf("[Scheduler] %s turned OFF by schedule.\n", DeviceName[i]);
    }
  }
}

inline void scheduler_setSchedule(int index, bool enabled, uint8_t onHour, uint8_t onMin, uint8_t offHour, uint8_t offMin) {
  if (index < 0 || index > 3) {
    return;
  }
  deviceSchedule[index].enabled = enabled;
  deviceSchedule[index].onHour = onHour;
  deviceSchedule[index].onMin = onMin;
  deviceSchedule[index].offHour = offHour;
  deviceSchedule[index].offMin = offMin;
  Serial.printf("[Scheduler] Updated schedule for %s.\n", DeviceName[index]);
}
