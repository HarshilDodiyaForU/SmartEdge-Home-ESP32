/*
 * Filename   : OTA.h
 * Description: HTTP/HTTPS OTA firmware update flow.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <Update.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <BlynkEdgent.h>

#define OTA_CHUNK_SIZE 256
#define OTA_PROGRESS_STEP 10
#define OTA_FATAL(msg)           \
  do {                           \
    Serial.println(msg);         \
    restartMCU();                \
  } while (0)

static String overTheAirURL;
extern BlynkTimer edgentTimer;
inline void logger_write(const char* event);

struct OTAUrlParts {
  String protocol;
  String host;
  uint16_t port;
  String uri;
};

inline bool parseURL(const String& url, OTAUrlParts& out) {
  int protoEnd = url.indexOf("://");
  if (protoEnd < 0) {
    return false;
  }
  out.protocol = url.substring(0, protoEnd);
  const int hostStart = protoEnd + 3;
  int pathStart = url.indexOf('/', hostStart);
  if (pathStart < 0) {
    pathStart = url.length();
  }

  String hostPort = url.substring(hostStart, pathStart);
  int colonPos = hostPort.indexOf(':');
  if (colonPos >= 0) {
    out.host = hostPort.substring(0, colonPos);
    out.port = static_cast<uint16_t>(hostPort.substring(colonPos + 1).toInt());
  } else {
    out.host = hostPort;
    out.port = (out.protocol == "https") ? 443 : 80;
  }
  out.uri = (pathStart < url.length()) ? url.substring(pathStart) : "/";
  return out.host.length() > 0;
}

inline bool connectSSL(WiFiClientSecure& client, const OTAUrlParts& parts) {
  client.setInsecure();
  return client.connect(parts.host.c_str(), parts.port);
}

inline bool connectTCP(WiFiClient& client, const OTAUrlParts& parts) {
  return client.connect(parts.host.c_str(), parts.port);
}

BLYNK_WRITE(InternalPinOTA) {
  overTheAirURL = param.asString();
  Serial.printf("[OTA] URL received: %s\n", overTheAirURL.c_str());
  logger_write("OTA request received from cloud.");
  edgentTimer.setTimeout(2000L, []() {
    logger_write("OTA process starting.");
    Blynk.disconnect();
    BlynkState::set(MODE_OTA_UPGRADE);
  });
}

inline void enterOTA() {
  BlynkState::set(MODE_OTA_UPGRADE);

  OTAUrlParts parts;
  if (!parseURL(overTheAirURL, parts)) {
    OTA_FATAL("[OTA] Invalid OTA URL.");
  }

  WiFiClient plainClient;
  WiFiClientSecure secureClient;
  Client* netClient = nullptr;

  if (parts.protocol == "https") {
    if (!connectSSL(secureClient, parts)) {
      OTA_FATAL("[OTA] HTTPS connection failed.");
    }
    netClient = &secureClient;
  } else if (parts.protocol == "http") {
    if (!connectTCP(plainClient, parts)) {
      OTA_FATAL("[OTA] HTTP connection failed.");
    }
    netClient = &plainClient;
  } else {
    OTA_FATAL("[OTA] Unsupported URL protocol.");
  }

  netClient->print(String("GET ") + parts.uri + " HTTP/1.1\r\n" +
                   "Host: " + parts.host + "\r\n" +
                   "Connection: close\r\n\r\n");

  const String headerEnd = "\r\n\r\n";
  String headerBlock;
  unsigned long startMs = millis();
  while (netClient->connected() && (millis() - startMs) < 10000UL) {
    while (netClient->available()) {
      char c = static_cast<char>(netClient->read());
      headerBlock += c;
      if (headerBlock.endsWith(headerEnd)) {
        goto header_done;
      }
    }
  }
header_done:
  if (headerBlock.length() == 0) {
    OTA_FATAL("[OTA] Empty HTTP response.");
  }

  int contentLength = -1;
  String md5;
  int lineStart = 0;
  while (lineStart >= 0 && lineStart < static_cast<int>(headerBlock.length())) {
    int lineEnd = headerBlock.indexOf('\n', lineStart);
    if (lineEnd < 0) {
      break;
    }
    String line = headerBlock.substring(lineStart, lineEnd);
    line.trim();
    if (line.startsWith("Content-Length:")) {
      contentLength = line.substring(String("Content-Length:").length()).toInt();
    }
    if (line.startsWith("x-md5:")) {
      md5 = line.substring(String("x-md5:").length());
      md5.trim();
    }
    lineStart = lineEnd + 1;
  }

  if (contentLength <= 0) {
    OTA_FATAL("[OTA] Missing or invalid Content-Length.");
  }

  if (!Update.begin(contentLength)) {
    OTA_FATAL("[OTA] Update.begin failed.");
  }
  if (md5.length() > 0 && !Update.setMD5(md5.c_str())) {
    OTA_FATAL("[OTA] Failed to set MD5.");
  }

  uint8_t buffer[OTA_CHUNK_SIZE];
  int written = 0;
  int lastPrintedProgress = -1;

  while (netClient->connected() || netClient->available()) {
    const size_t availableBytes = netClient->available();
    if (availableBytes == 0) {
      delay(1);
      continue;
    }
    const size_t readLen = netClient->readBytes(buffer, (availableBytes > OTA_CHUNK_SIZE) ? OTA_CHUNK_SIZE : availableBytes);
    if (readLen == 0) {
      continue;
    }
    if (Update.write(buffer, readLen) != readLen) {
      OTA_FATAL("[OTA] Flash write failed.");
    }
    written += static_cast<int>(readLen);

    int progress = (written * 100) / contentLength;
    if (progress >= (lastPrintedProgress + OTA_PROGRESS_STEP)) {
      lastPrintedProgress = progress;
      Serial.printf("[OTA] Progress %d%%\n", progress);
    }
    if (written >= contentLength) {
      break;
    }
  }

  if (!Update.end()) {
    OTA_FATAL("[OTA] Update.end failed.");
  }
  if (!Update.isFinished()) {
    OTA_FATAL("[OTA] Update not finished.");
  }

  logger_write("OTA completed successfully. Restarting.");
  Serial.println("[OTA] Success, restarting MCU.");
  restartMCU();
}
