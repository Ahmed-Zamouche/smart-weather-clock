#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
// Language of the web pages and the clock screen.
enum class Lang : uint8_t { En, Sv };
constexpr uint8_t LANG_COUNT = 2;

struct Settings {
  String adminPass;
  String apPass;
  String tz = "KST-9";
  uint8_t brightness = 80;
  Lang lang = Lang::En;
  bool weatherEnabled = true;
  String weatherCity = "Stockholm";
  float weatherLat = 59.3293f;
  float weatherLon = 18.0686f;
  bool weatherFahrenheit = false;
  uint16_t clockSec = 15;
  uint16_t slideSec = 10;
};

namespace settings {

constexpr size_t MIN_ADMIN_PASS = 8;

bool begin(Settings &s);
bool save(const Settings &s);
void factoryReset();
String randomPassword(size_t len);
bool validTz(const String &tz);
const char *langName(Lang lang);
bool parseLang(const char *name, Lang &out);
void fromJson(JsonVariantConst doc, Settings &s);
void toJson(const Settings &s, JsonVariant doc);

}  // namespace settings
