#include "settings.h"

namespace settings {
namespace {

const char *const LANG_NAMES[] = {"en", "sv", "ar"};

template <typename E, size_t N>
bool parseName(const char *name, const char *const (&names)[N], E &out) {
  if (!name) return false;
  for (uint8_t i = 0; i < N; i++) {
    if (!strcmp(name, names[i])) {
      out = static_cast<E>(i);
      return true;
    }
  }
  return false;
}

}  // namespace

const char *langName(Lang lang) { return LANG_NAMES[static_cast<uint8_t>(lang)]; }

bool parseLang(const char *name, Lang &out) { return parseName(name, LANG_NAMES, out); }

void fromJson(JsonVariantConst doc, Settings &s) {
  s.adminPass = doc["admin_pass"] | "";
  s.apPass = doc["ap_pass"] | "";
  s.tz = doc["tz"] | "CET-1CEST,M3.5.0,M10.5.0/3";
  s.brightness = doc["brightness"] | 80;
  if (!parseLang(doc["lang"].as<const char *>(), s.lang)) s.lang = Lang::En;
  s.analogClock = doc["analog_clock"] | false;
  s.weatherEnabled = doc["weather_enabled"] | true;
  s.weatherCity = doc["weather_city"] | "Stockholm";
  s.weatherLat = doc["weather_lat"] | 59.3293f;
  s.weatherLon = doc["weather_lon"] | 18.0686f;
  s.weatherFahrenheit = doc["weather_fahrenheit"] | false;
  s.clockSec = doc["clock_sec"] | 10;
  s.weatherSec = doc["weather_sec"] | 6;
  s.calSec = doc["cal_sec"] | 5;
  s.msgSec = doc["msg_sec"] | 6;
  s.slideSec = doc["slide_sec"] | 10;
  s.msgTitle = doc["msg_title"] | "";
  s.msgBody = doc["msg_body"] | "";
}

void toJson(const Settings &s, JsonVariant doc) {
  doc["admin_pass"] = s.adminPass.c_str();
  doc["ap_pass"] = s.apPass.c_str();
  doc["tz"] = s.tz.c_str();
  doc["brightness"] = s.brightness;
  doc["lang"] = langName(s.lang);
  doc["analog_clock"] = s.analogClock;
  doc["weather_enabled"] = s.weatherEnabled;
  doc["weather_city"] = s.weatherCity.c_str();
  doc["weather_lat"] = s.weatherLat;
  doc["weather_lon"] = s.weatherLon;
  doc["weather_fahrenheit"] = s.weatherFahrenheit;
  doc["clock_sec"] = s.clockSec;
  doc["weather_sec"] = s.weatherSec;
  doc["cal_sec"] = s.calSec;
  doc["msg_sec"] = s.msgSec;
  doc["slide_sec"] = s.slideSec;
  doc["msg_title"] = s.msgTitle.c_str();
  doc["msg_body"] = s.msgBody.c_str();
}

}  // namespace settings
