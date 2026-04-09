/*
 * Filename   : BlynkState.h
 * Description: Runtime state machine definitions.
 * Project    : SmartEdge Home
 * Author     : Harshil Dodiya
 */

#pragma once

#include <Arduino.h>

enum State {
  MODE_WAIT_CONFIG = 0,
  MODE_CONFIGURING,
  MODE_CONNECTING_NET,
  MODE_CONNECTING_CLOUD,
  MODE_RUNNING,
  MODE_OTA_UPGRADE,
  MODE_SWITCH_TO_STA,
  MODE_RESET_CONFIG,
  MODE_ERROR,
  MODE_MAX_VALUE
};

#if defined(APP_DEBUG)
static const char* StateStr[] = {
  "WAIT_CONFIG",
  "CONFIGURING",
  "CONNECTING_NET",
  "CONNECTING_CLOUD",
  "RUNNING",
  "OTA_UPGRADE",
  "SWITCH_TO_STA",
  "RESET_CONFIG",
  "ERROR",
  "MAX_VALUE"
};
#endif

namespace BlynkState {
  static volatile State state = MODE_MAX_VALUE;

  inline State get() {
    return state;
  }

  inline bool is(State m) {
    return (state == m);
  }

  inline void set(State m) {
    state = m;
#if defined(APP_DEBUG)
    Serial.print("[State] ");
    if (m <= MODE_MAX_VALUE) {
      Serial.println(StateStr[m]);
    } else {
      Serial.println("UNKNOWN");
    }
#endif
  }
}
