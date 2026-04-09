/*
 * Filename   : Indicator.h
 * Description: Status LED behavior for system states.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <Ticker.h>
#include <BlynkEdgent.h>

#define DIMM(x) ((uint8_t)((x) * BOARD_LED_BRIGHTNESS / BOARD_PWM_MAX))
#define RGB(r, g, b) (uint8_t)(((uint16_t)(r) + (g) + (b)) / 3U)
#define TO_PWM(x) (BOARD_LED_INVERSE ? (BOARD_PWM_MAX - (x)) : (x))

class Indicator {
 public:
  enum Colors {
    BLACK = 0,
    WHITE = BOARD_PWM_MAX,
    BLUE = DIMM(RGB(0, 0, 255)),
    BLYNK = DIMM(RGB(0, 255, 0)),
    RED = DIMM(RGB(255, 0, 0)),
    MAGENTA = DIMM(RGB(255, 0, 255))
  };

  void init() {
    pinMode(BOARD_LED_PIN, OUTPUT);
    setLED(0);
    m_Counter = 0;
    m_PrevState = MODE_MAX_VALUE;
  }

  uint32_t run() {
    const State state = BlynkState::get();

    if (state != m_PrevState) {
      m_Counter = 0;
      m_PrevState = state;
    }

    if (g_buttonPressed) {
      const uint32_t held = millis() - g_buttonPressTime;
      if (held >= BUTTON_HOLD_TIME_INDICATION) {
        setLED(RED);
        return 100;
      }
    }

    switch (state) {
      case MODE_WAIT_CONFIG:
      case MODE_RESET_CONFIG:
        return beatLED(50, 500, BLYNK);
      case MODE_CONFIGURING:
        return beatLED(200, 200, BLUE);
      case MODE_CONNECTING_NET:
        return beatLED(50, 500, WHITE);
      case MODE_CONNECTING_CLOUD:
        return beatLED(100, 100, BLYNK);
      case MODE_RUNNING:
        return waveLED(5000, BLYNK);
      case MODE_OTA_UPGRADE:
        return beatLED(50, 50, MAGENTA);
      case MODE_ERROR:
        return beatLED(80, 100, 80, 1000, RED);
      default:
        setLED(0);
        return 200;
    }
  }

 private:
  void setLED(uint8_t brightness) {
    analogWrite(BOARD_LED_PIN, TO_PWM(brightness));
  }

  uint32_t beatLED(uint16_t onMs, uint16_t offMs, uint8_t level) {
    if ((m_Counter % 2) == 0) {
      setLED(level);
      m_Counter++;
      return onMs;
    }
    setLED(0);
    m_Counter++;
    return offMs;
  }

  uint32_t beatLED(uint16_t on1, uint16_t off1, uint16_t on2, uint16_t off2, uint8_t level) {
    const uint8_t step = m_Counter % 4;
    if (step == 0) {
      setLED(level);
      m_Counter++;
      return on1;
    }
    if (step == 1) {
      setLED(0);
      m_Counter++;
      return off1;
    }
    if (step == 2) {
      setLED(level);
      m_Counter++;
      return on2;
    }
    setLED(0);
    m_Counter++;
    return off2;
  }

  uint32_t waveLED(uint32_t periodMs, uint8_t peak) {
    const float phase = (2.0f * PI * (millis() % periodMs)) / static_cast<float>(periodMs);
    const float wave = (sin(phase - PI / 2.0f) + 1.0f) / 2.0f;
    setLED(static_cast<uint8_t>(wave * peak));
    return 30;
  }

  uint8_t m_Counter = 0;
  State m_PrevState = MODE_MAX_VALUE;
};

static Indicator indicator;
static Ticker blinker;

inline void indicator_run() {
  const uint32_t nextMs = indicator.run();
  blinker.once_ms(nextMs, indicator_run);
}

inline void indicator_init() {
  indicator.init();
  blinker.once_ms(100, indicator_run);
  Serial.println("[Indicator] Status indicator initialized.");
}
