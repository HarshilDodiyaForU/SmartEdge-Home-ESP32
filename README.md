# SmartEdge Home — ESP32 IoT Automation System

**Author:** Harshil Dodiya  
**Version:** 1.0.0

![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Blynk](https://img.shields.io/badge/Blynk-IoT-brightgreen)
![MQTT](https://img.shields.io/badge/Protocol-MQTT-orange)
![OTA](https://img.shields.io/badge/OTA-Ready-success)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [System Architecture](#system-architecture)
- [Hardware Pin Mapping](#hardware-pin-mapping)
- [Virtual Pin Reference](#virtual-pin-reference)
- [Project Structure](#project-structure)
- [Getting Started](#getting-started)
- [Wokwi Simulation](#wokwi-simulation)
- [MQTT Topics](#mqtt-topics)
- [Scheduler Defaults](#scheduler-defaults)
- [Energy Monitor Ratings](#energy-monitor-ratings)
- [OTA Update Flow](#ota-update-flow)
- [Device Health Monitor](#device-health-monitor)
- [Event Logging](#event-logging)
- [License](#license)

## Overview

SmartEdge Home is an ESP32-based smart home automation firmware built with the Arduino framework.  
It combines Blynk IoT cloud control, MQTT interoperability, OTA updates, scheduler automation, and local persistence for robust day-to-day operation.

## Features

| # | Feature | Description |
|---|---------|-------------|
| 1 | Blynk App Control | Relay control from Blynk mobile/web dashboard |
| 2 | Active-Low Relay Logic | Safe and explicit relay driving for hardware modules |
| 3 | EEPROM State Persistence | Optional relay restore after reboot |
| 4 | MQTT Integration | Remote control and telemetry via HiveMQ public broker |
| 5 | OTA Updates | HTTP/HTTPS remote firmware update support |
| 6 | Factory Reset Button | Long-press BOOT pin to clear provisioning and states |
| 7 | LED Status Indicator | Visual status patterns for connectivity and OTA states |
| 8 | Energy Estimation | Runtime-based Wh tracking per device |
| 9 | Health Monitoring | Heap/RSSI/uptime reporting and low-heap auto-restart |
| 10 | Time Scheduler | Automated ON/OFF switching by clock time |
| 11 | SPIFFS Event Logs | Persistent timestamped operational logs |
| 12 | Wokwi Ready | Full simulation with ESP32 + LED relay representation |

## System Architecture

```text
 [Blynk App] ----> [Blynk Cloud] ----\
                                       \
                                        > [ESP32 SmartEdge Home Firmware] ---> [Relay GPIOs] ---> [Fan/Light/AC/Pump]
                                       /
 [MQTT Clients] <--> [broker.hivemq.com] 

 Inside ESP32:
 - Scheduler + Energy + Health + Logger
 - OTA Updater + ConfigStore (EEPROM)
```

## Hardware Pin Mapping

| GPIO | Function | Simulation Device | Notes |
|------|----------|-------------------|-------|
| 26 | Relay 0 | Blue LED (Fan) | Active LOW |
| 27 | Relay 1 | Yellow LED (Light) | Active LOW |
| 14 | Relay 2 | Cyan LED (AC) | Active LOW |
| 12 | Relay 3 | Green LED (Pump) | Active LOW |
| 2 | System Indicator | Red LED | Status LED |
| 0 | BOOT Button | Push button | Hold 10s for factory reset |

## Virtual Pin Reference

| Virtual Pin | Purpose | Direction |
|-------------|---------|-----------|
| V0 | Memory flag (restore states) | R/W |
| V1 | Fan control | R/W |
| V2 | Light control | R/W |
| V3 | AC control | R/W |
| V4 | Pump control | R/W |
| V5 | Uptime (minutes) | Read only |
| V6 | Free heap (bytes) | Read only |
| V7 | WiFi RSSI (dBm) | Read only |
| V8 | Fan energy (Wh) | Read only |
| V9 | Light energy (Wh) | Read only |
| V10 | AC energy (Wh) | Read only |
| V11 | Pump energy (Wh) | Read only |

## Project Structure

```text
SmartEdge-Home-ESP32/
├── SmartEdgeHome.ino
├── Settings.h
├── BlynkState.h
├── ConfigStore.h
├── OTA.h
├── ResetButton.h
├── Indicator.h
├── Logger.h
├── EnergyMonitor.h
├── DeviceHealth.h
├── Scheduler.h
├── MQTTManager.h
├── diagram.json
└── README.md
```

## Getting Started

1. **Install Arduino IDE** (2.x recommended).
2. **Install ESP32 board package**  
   - Open Boards Manager  
   - Search `esp32` by Espressif Systems  
   - Install latest stable release.
3. **Install required libraries** from Library Manager:
   - `Blynk` (Volodymyr Shymanskyy)
   - `PubSubClient` (Nick O'Leary)
   - `ArduinoJson` (Benoit Blanchon)
4. **Open project folder** and load `SmartEdgeHome.ino`.
5. **Set Blynk template values**:
   - Update `BLYNK_TEMPLATE_ID`
   - Keep template name `SmartEdgeHome`
6. **Blynk cloud setup**:
   - Create template and device in [Blynk Cloud](https://blynk.cloud/)
   - Add widgets for V0 to V11
   - Ensure V1–V4 are button widgets
7. **Build and flash** to ESP32.
8. **Provision WiFi** via Blynk Edgent flow on first boot.

## Wokwi Simulation

1. Open [Wokwi](https://wokwi.com/).
2. Create/import ESP32 Arduino project.
3. Replace `diagram.json` with this repo’s `diagram.json`.
4. Upload firmware files and run simulation.
5. Observe relay LEDs:
   - Blue = Fan (GPIO26)
   - Yellow = Light (GPIO27)
   - Cyan = AC (GPIO14)
   - Green = Pump (GPIO12)
   - Red = System status (GPIO2)

## MQTT Topics

| Topic | Direction | Payload |
|-------|-----------|---------|
| `smartedge/relay/0/set` | Inbound | `1/0`, `on/off`, `true/false` |
| `smartedge/relay/1/set` | Inbound | `1/0`, `on/off`, `true/false` |
| `smartedge/relay/2/set` | Inbound | `1/0`, `on/off`, `true/false` |
| `smartedge/relay/3/set` | Inbound | `1/0`, `on/off`, `true/false` |
| `smartedge/relay/0/state` | Outbound | `1` or `0` (retained) |
| `smartedge/relay/1/state` | Outbound | `1` or `0` (retained) |
| `smartedge/relay/2/state` | Outbound | `1` or `0` (retained) |
| `smartedge/relay/3/state` | Outbound | `1` or `0` (retained) |
| `smartedge/cmd` | Inbound | `restart`, `reset`, `log` |
| `smartedge/health/uptimeMin` | Outbound | integer minutes |
| `smartedge/health/heap` | Outbound | heap bytes |
| `smartedge/health/rssi` | Outbound | RSSI dBm |

## Scheduler Defaults

| Device | Enabled | ON Time | OFF Time |
|--------|---------|---------|----------|
| Fan | Yes | 22:00 | 06:00 |
| Light | Yes | 18:30 | 23:00 |
| AC | No | 14:00 | 16:00 |
| Pump | Yes | 07:00 | 07:15 |

## Energy Monitor Ratings

| Device | Rated Power (W) |
|--------|------------------|
| Fan | 75.0 |
| Light | 15.0 |
| AC | 1500.0 |
| Pump | 500.0 |

## OTA Update Flow

1. Push OTA URL from Blynk internal pin OTA channel.
2. Device stores URL and transitions to OTA mode.
3. Firmware downloads binary with HTTP/HTTPS client.
4. Content-Length and optional `x-md5` are validated.
5. Update is written in chunks with progress logging.
6. MCU restarts automatically on success.

## Device Health Monitor

- Reports every 60 seconds:
  - Uptime minutes (`V5`)
  - Free heap bytes (`V6`)
  - WiFi RSSI (`V7`)
- Logs periodic health summaries into SPIFFS log.
- Triggers auto-restart if free heap falls below safe threshold.

## Event Logging

- Stored in SPIFFS file: `/events.log`
- Includes relay actions, scheduler events, MQTT status, health data, OTA milestones.
- Auto-rotates when file grows above `8192` bytes.
- Supports dump and clear operations.

## License

MIT License
