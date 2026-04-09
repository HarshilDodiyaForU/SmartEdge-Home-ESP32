/*
 * Filename   : ResetButton.h
 * Description: Factory reset button interrupt handling.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>
#include <BlynkEdgent.h>

#ifdef BOARD_BUTTON_PIN
volatile bool g_buttonPressed = false;
volatile uint32_t g_buttonPressTime = 0;

inline void button_action() {
  Serial.println("[Button] Factory reset action triggered.");
  enterResetConfig();
  BlynkState::set(MODE_WAIT_CONFIG);
}

void IRAM_ATTR button_change() {
  const bool rawState = digitalRead(BOARD_BUTTON_PIN);
  const bool isPressed = BOARD_BUTTON_ACTIVE_LOW ? !rawState : rawState;

  if (isPressed) {
    g_buttonPressTime = millis();
    g_buttonPressed = true;
  } else {
    if (g_buttonPressed) {
      const uint32_t heldMs = millis() - g_buttonPressTime;
      g_buttonPressed = false;
      if (heldMs >= BUTTON_HOLD_TIME_ACTION) {
        button_action();
      }
    }
  }
}

inline void button_init() {
  pinMode(BOARD_BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOARD_BUTTON_PIN), button_change, CHANGE);
  Serial.println("[Button] Button interrupt initialized.");
}
#else
volatile bool g_buttonPressed = false;
volatile uint32_t g_buttonPressTime = 0;
inline void button_init() {}
#endif
