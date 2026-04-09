/*
 * Filename   : ConfigStore.h
 * Description: EEPROM-based config and relay persistence.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <string.h>
#include "Settings.h"

#define BLYNK_PROV_ERR_NONE 0
#define BLYNK_PROV_ERR_CONFIG 700
#define BLYNK_PROV_ERR_NETWORK 701
#define BLYNK_PROV_ERR_CLOUD 702
#define BLYNK_PROV_ERR_TOKEN 703
#define BLYNK_PROV_ERR_INTERNAL 704

#define CONFIG_FLAG_VALID 0x01
#define CONFIG_FLAG_STATIC_IP 0x02

static const uint16_t EEPROM_CONFIG_START = 0;
static const uint16_t EEPROM_RELAY_BASE = 256;
static const uint16_t EEPROM_ADDR_MEM = 256;
static const uint16_t EEPROM_ADDR_R0 = 257;
static const uint16_t EEPROM_ADDR_R1 = 258;
static const uint16_t EEPROM_ADDR_R2 = 259;
static const uint16_t EEPROM_ADDR_R3 = 260;

struct __attribute__((packed)) ConfigStore {
  uint32_t magic;
  char version[15];
  uint8_t flags;
  char wifiSSID[34];
  char wifiPass[64];
  char cloudToken[34];
  char cloudHost[34];
  uint16_t cloudPort;
  uint32_t staticIP;
  uint32_t staticMask;
  uint32_t staticGW;
  uint32_t staticDNS;
  uint32_t staticDNS2;
  int last_error;

  void setFlag(uint8_t mask, bool value) {
    if (value) {
      flags |= mask;
    } else {
      flags &= ~mask;
    }
  }

  bool getFlag(uint8_t mask) const {
    return (flags & mask) != 0;
  }
};

static ConfigStore configStore;
static const ConfigStore configDefault = {
  0x736D6874,
  BLYNK_FIRMWARE_VERSION,
  0,
  "",
  "",
  "",
  CONFIG_DEFAULT_SERVER,
  CONFIG_DEFAULT_PORT,
  0,
  0,
  0,
  0,
  0,
  BLYNK_PROV_ERR_NONE
};

template <size_t N>
inline void CopyString(char (&dst)[N], const char* src) {
  if (!src) {
    dst[0] = '\0';
    return;
  }
  strncpy(dst, src, N - 1);
  dst[N - 1] = '\0';
}

inline void config_load() {
  EEPROM.get(EEPROM_CONFIG_START, configStore);
}

inline void config_save() {
  EEPROM.put(EEPROM_CONFIG_START, configStore);
  EEPROM.commit();
}

inline void config_init() {
  config_load();
  if (configStore.magic != configDefault.magic) {
    configStore = configDefault;
    configStore.setFlag(CONFIG_FLAG_VALID, true);
    config_save();
    Serial.println("[Config] Initialized default config.");
  }
}

inline void config_set_last_error(int errorCode) {
  configStore.last_error = errorCode;
  config_save();
}

inline void enterResetConfig() {
  configStore = configDefault;
  configStore.setFlag(CONFIG_FLAG_VALID, true);
  config_save();

  EEPROM.write(EEPROM_ADDR_MEM, 0);
  EEPROM.write(EEPROM_ADDR_R0, 0);
  EEPROM.write(EEPROM_ADDR_R1, 0);
  EEPROM.write(EEPROM_ADDR_R2, 0);
  EEPROM.write(EEPROM_ADDR_R3, 0);
  EEPROM.commit();
  Serial.println("[Config] Factory reset requested.");
}

inline void saveMemoryFlag(uint8_t val) {
  EEPROM.write(EEPROM_ADDR_MEM, val);
  EEPROM.commit();
}

inline void saveRelayState(int index, uint8_t val) {
  if (index < 0 || index > 3) {
    return;
  }
  EEPROM.write(EEPROM_RELAY_BASE + 1 + index, val);
  EEPROM.commit();
}

inline void loadAllStates(uint8_t& memFlag, uint8_t& r0, uint8_t& r1, uint8_t& r2, uint8_t& r3) {
  memFlag = EEPROM.read(EEPROM_ADDR_MEM);
  r0 = EEPROM.read(EEPROM_ADDR_R0);
  r1 = EEPROM.read(EEPROM_ADDR_R1);
  r2 = EEPROM.read(EEPROM_ADDR_R2);
  r3 = EEPROM.read(EEPROM_ADDR_R3);
}
