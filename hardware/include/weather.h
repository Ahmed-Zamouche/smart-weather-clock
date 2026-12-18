#pragma once
#include <Arduino.h>

#include "i18n.h"
#include "settings.h"

struct WeatherData {
  bool valid = false;
  float tempC = 0.0f;
  int code = 0;
  bool isDay = true;
};

namespace weather {

// Periodically fetches current weather from Open-Meteo when enabled and Wi-Fi is connected.
void tick(const Settings &s, bool wifiConnected);

// Forces the next tick() to fetch immediately (e.g. after settings change).
void invalidate();

const WeatherData &data();

// Maps a WMO weather code to a localized Msg.
Msg conditionMsg(int code);

}  // namespace weather
