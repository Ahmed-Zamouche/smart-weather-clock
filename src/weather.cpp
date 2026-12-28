#include "weather.h"

#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

namespace weather {
namespace {

constexpr uint32_t REFRESH_OK_MS = 15UL * 60UL * 1000UL;
constexpr uint32_t REFRESH_RETRY_MS = 60UL * 1000UL;
constexpr uint16_t HTTP_TIMEOUT_MS = 5000;

WeatherData current;
bool hasFetched = false;
bool forceFetch = true;
uint32_t lastAttemptMs = 0;
uint32_t nextIntervalMs = 0;

bool fetchOnce(float lat, float lon) {
  char url[224];
  snprintf(url, sizeof(url),
           "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,weather_code,is_day"
           "&hourly=temperature_2m&forecast_hours=8",
           static_cast<double>(lat), static_cast<double>(lon));

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(client, url)) {
    Serial.println("Weather fetch failed: http.begin failed");
    return false;
  }

  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("Weather fetch failed: HTTP %d (%s)\n", status, http.errorToString(status).c_str());
    http.end();
    return false;
  }

  const String payload = http.getString();
  http.end();

  JsonDocument filter;
  filter["current"]["temperature_2m"] = true;
  filter["current"]["relative_humidity_2m"] = true;
  filter["current"]["weather_code"] = true;
  filter["current"]["is_day"] = true;
  filter["hourly"]["temperature_2m"] = true;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("Weather JSON error: %s\n", err.c_str());
    return false;
  }

  JsonVariantConst cur = doc["current"];
  if (!cur["temperature_2m"].is<float>()) {
    Serial.println("Weather JSON error: missing temperature_2m");
    return false;
  }

  current.tempC = cur["temperature_2m"].as<float>();
  current.humidity = cur["relative_humidity_2m"].is<int>() ? cur["relative_humidity_2m"].as<int>() : -1;
  current.code = cur["weather_code"] | 0;
  current.isDay = (cur["is_day"] | 1) != 0;

  current.hourlyCount = 0;
  JsonArrayConst hourly = doc["hourly"]["temperature_2m"].as<JsonArrayConst>();
  if (!hourly.isNull()) {
    for (JsonVariantConst v : hourly) {
      if (current.hourlyCount >= WeatherData::HOURLY_MAX) break;
      if (v.is<float>()) current.hourlyTempC[current.hourlyCount++] = v.as<float>();
    }
  }
  current.valid = true;
  return true;
}

}  // namespace

void invalidate() {
  forceFetch = true;
  current.valid = false;
}

const WeatherData &data() { return current; }

void tick(const Settings &s, bool wifiConnected) {
  if (!s.weatherEnabled) {
    current.valid = false;
    return;
  }
  if (!wifiConnected) return;

  const uint32_t now = millis();
  if (!forceFetch && hasFetched && (now - lastAttemptMs < nextIntervalMs)) return;

  forceFetch = false;
  hasFetched = true;
  lastAttemptMs = now;

  if (fetchOnce(s.weatherLat, s.weatherLon)) {
    nextIntervalMs = REFRESH_OK_MS;
    Serial.printf("Weather: %.1f C, WMO %d\n", static_cast<double>(current.tempC), current.code);
  } else {
    nextIntervalMs = REFRESH_RETRY_MS;
  }
}

Msg conditionMsg(int code) {
  if (code == 0) return Msg::WmoClear;
  if (code <= 2) return Msg::WmoPartlyCloudy;
  if (code == 3) return Msg::WmoCloudy;
  if (code == 45 || code == 48) return Msg::WmoFog;
  if (code >= 51 && code <= 57) return Msg::WmoDrizzle;
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return Msg::WmoRain;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return Msg::WmoSnow;
  if (code >= 95) return Msg::WmoThunder;
  return Msg::WmoCloudy;
}

}  // namespace weather
