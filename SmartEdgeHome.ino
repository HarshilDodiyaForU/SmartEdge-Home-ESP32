/*
 * Filename   : SmartEdgeHome.ino
 * Description: Main firmware entry point for SmartEdge Home.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#define BLYNK_FIRMWARE_VERSION "1.0.0"
#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "SmartEdgeHome"
#define BLYNK_PRINT Serial
#define APP_DEBUG

#include "Settings.h"
#include "ConfigStore.h"
#include <BlynkEdgent.h>
#include "OTA.h"
#include "ResetButton.h"
#include "Indicator.h"
#include "DeviceHealth.h"
#include "EnergyMonitor.h"
#include "Scheduler.h"
#include "MQTTManager.h"
#include "Logger.h"

#define VPIN_MEM_FLAG V0
#define VPIN_FAN V1
#define VPIN_LIGHT V2
#define VPIN_AC V3
#define VPIN_PUMP V4
#define VPIN_UPTIME V5
#define VPIN_HEAP V6
#define VPIN_RSSI V7
#define VPIN_ENERGY_FAN V8
#define VPIN_ENERGY_LIGHT V9
#define VPIN_ENERGY_AC V10
#define VPIN_ENERGY_PUMP V11

int RelayPin[4] = {26, 27, 14, 12};
const char* DeviceName[4] = {"Fan", "Light", "AC", "Pump"};
bool relayState[4] = {false, false, false, false};

static bool otaStarted = false;

void setRelay(int index, bool state) {
  if (index < 0 || index > 3) {
    return;
  }
  digitalWrite(RelayPin[index], state ? LOW : HIGH);
  relayState[index] = state;
  energy_onStateChange(index, state);
  mqtt_publishRelay(index, state);

  const String event = String(DeviceName[index]) + (state ? " turned ON" : " turned OFF");
  logger_write(event.c_str());
  Serial.printf("[Main] %s -> %s\n", DeviceName[index], state ? "ON" : "OFF");
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V0, V1, V2, V3, V4);
  Serial.println("[Main] Blynk connected.");
}

BLYNK_WRITE(V0) {
  const uint8_t memFlag = param.asInt() ? 1 : 0;
  saveMemoryFlag(memFlag);
  Serial.printf("[Main] Memory flag set to %u\n", memFlag);
}

BLYNK_WRITE(V1) {
  const bool state = param.asInt();
  setRelay(0, state);
  saveRelayState(0, state ? 1 : 0);
}

BLYNK_WRITE(V2) {
  const bool state = param.asInt();
  setRelay(1, state);
  saveRelayState(1, state ? 1 : 0);
}

BLYNK_WRITE(V3) {
  const bool state = param.asInt();
  setRelay(2, state);
  saveRelayState(2, state ? 1 : 0);
}

BLYNK_WRITE(V4) {
  const bool state = param.asInt();
  setRelay(3, state);
  saveRelayState(3, state ? 1 : 0);
}

void restoreRelaysOnBoot() {
  uint8_t memFlag = 0;
  uint8_t r0 = 0;
  uint8_t r1 = 0;
  uint8_t r2 = 0;
  uint8_t r3 = 0;
  loadAllStates(memFlag, r0, r1, r2, r3);

  if (memFlag == 0) {
    Serial.println("[Main] Memory disabled; keeping relays OFF.");
    return;
  }

  const uint8_t states[4] = {r0, r1, r2, r3};
  for (int i = 0; i < 4; i++) {
    setRelay(i, states[i] != 0);
  }
  Serial.println("[Main] Relay states restored from EEPROM.");
}

void setup() {
  Serial.begin(115200);
  EEPROM.begin(512);
  config_init();

  for (int i = 0; i < 4; i++) {
    pinMode(RelayPin[i], OUTPUT);
    digitalWrite(RelayPin[i], HIGH);
  }

  restoreRelaysOnBoot();

  logger_init();
  energy_init();
  scheduler_init();
  mqtt_init();
  health_init();
  button_init();
  indicator_init();

  BlynkEdgent.begin();
  logger_write("System setup complete.");
}

void loop() {
  if (!otaStarted && BlynkState::is(MODE_OTA_UPGRADE)) {
    otaStarted = true;
    enterOTA();
  }

  BlynkEdgent.run();
  scheduler_run();
  health_run();
  mqtt_run();
  energy_run();
}
