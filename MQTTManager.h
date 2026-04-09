/*
 * Filename   : MQTTManager.h
 * Description: MQTT integration with public broker.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <BlynkEdgent.h>
#include <strings.h>

#define MQTT_BROKER "broker.hivemq.com"
#define MQTT_PORT 1883
#define MQTT_CLIENT_ID "SmartEdgeHome_HD"
#define MQTT_USER ""
#define MQTT_PASS ""
#define MQTT_MAX_RETRY 5
#define MQTT_RETRY_DELAY_MS 2000UL

extern void setRelay(int index, bool state);
extern void saveRelayState(int index, uint8_t val);
extern const char* DeviceName[4];
inline unsigned long health_uptimeMin();
inline void logger_dump();
inline void logger_write(const char* event);
inline void enterResetConfig();

static WiFiClient mqttWifiClient;
static PubSubClient mqttClient(mqttWifiClient);

inline void mqtt_publishRelay(int index, bool state);

inline void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  char msg[128];
  unsigned int copyLen = (length < (sizeof(msg) - 1)) ? length : (sizeof(msg) - 1);
  memcpy(msg, payload, copyLen);
  msg[copyLen] = '\0';

  Serial.printf("[MQTT] RX topic=%s payload=%s\n", topic, msg);

  for (int i = 0; i < 4; i++) {
    String relaySetTopic = String("smartedge/relay/") + i + "/set";
    if (String(topic) == relaySetTopic) {
      const bool turnOn = (strcmp(msg, "1") == 0 || strcasecmp(msg, "on") == 0 || strcasecmp(msg, "true") == 0);
      setRelay(i, turnOn);
      saveRelayState(i, turnOn ? 1 : 0);
      if (Blynk.connected()) {
        Blynk.virtualWrite(i + 1, turnOn ? 1 : 0);
      }
      return;
    }
  }

  if (String(topic) == "smartedge/cmd") {
    if (strcasecmp(msg, "restart") == 0) {
      logger_write("MQTT command restart.");
      ESP.restart();
    } else if (strcasecmp(msg, "reset") == 0) {
      logger_write("MQTT command reset.");
      enterResetConfig();
      ESP.restart();
    } else if (strcasecmp(msg, "log") == 0) {
      logger_write("MQTT command log dump.");
      logger_dump();
    }
  }
}

inline bool mqtt_connect() {
  if (mqttClient.connected()) {
    return true;
  }

  for (int retry = 1; retry <= MQTT_MAX_RETRY; retry++) {
    Serial.printf("[MQTT] Connecting attempt %d/%d...\n", retry, MQTT_MAX_RETRY);
    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)) {
      Serial.println("[MQTT] Connected.");
      logger_write("MQTT connected.");
      mqttClient.subscribe("smartedge/cmd");
      for (int i = 0; i < 4; i++) {
        String topic = String("smartedge/relay/") + i + "/set";
        mqttClient.subscribe(topic.c_str());
      }
      return true;
    }
    delay(MQTT_RETRY_DELAY_MS);
  }
  Serial.println("[MQTT] Connection failed.");
  logger_write("MQTT connection failed.");
  return false;
}

inline void mqtt_init() {
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(mqtt_callback);
  Serial.println("[MQTT] Manager initialized.");
}

inline void mqtt_publishRelay(int index, bool state) {
  if (!mqttClient.connected() || index < 0 || index > 3) {
    return;
  }
  const String topic = String("smartedge/relay/") + index + "/state";
  const char* payload = state ? "1" : "0";
  mqttClient.publish(topic.c_str(), payload, true);
  Serial.printf("[MQTT] Published %s => %s\n", topic.c_str(), payload);
}

inline void mqtt_publishHealth() {
  if (!mqttClient.connected()) {
    return;
  }
  const String uptime = String(health_uptimeMin());
  const String heap = String(ESP.getFreeHeap());
  const String rssi = String(WiFi.RSSI());
  mqttClient.publish("smartedge/health/uptimeMin", uptime.c_str(), true);
  mqttClient.publish("smartedge/health/heap", heap.c_str(), true);
  mqttClient.publish("smartedge/health/rssi", rssi.c_str(), true);
  Serial.println("[MQTT] Published health snapshot.");
}

inline void mqtt_run() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  if (!mqttClient.connected()) {
    mqtt_connect();
  }
  mqttClient.loop();
}
