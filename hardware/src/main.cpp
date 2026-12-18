#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <time.h>

#include "board.h"
#include "media.h"
#include "settings.h"
#include "ui.h"
#include "weather.h"
#include "web.h"

namespace {

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 30000;
constexpr uint32_t PORTAL_RETRY_TIMEOUT_MS = 5 * 60 * 1000;
constexpr time_t VALID_TIME_EPOCH = 1700000000;

Lcd lcd;
Settings cfg;
AppHooks hooks;
uint32_t lastUiMs = 0;

String chipSuffix() {
  char buf[8];
  snprintf(buf, sizeof(buf), "%04X", static_cast<unsigned>(ESP.getChipId() & 0xFFFF));
  return buf;
}

void applySettings() {
  lcd.setBrightness(cfg.brightness);
  ui::setLang(cfg.lang);
  configTime(cfg.tz.c_str(), "pool.ntp.org", "time.google.com");
  weather::invalidate();
}

bool connectSavedWifi() {
  WiFi.begin();
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - started > WIFI_CONNECT_TIMEOUT_MS) return false;
    delay(100);
  }
  return true;
}

void setupOta(const String &hostname) {
  ArduinoOTA.setHostname(hostname.c_str());
  ArduinoOTA.setPassword(cfg.adminPass.c_str());
  ArduinoOTA.onStart([] { ui::showMessage(Msg::Updating, "ArduinoOTA"); });
  ArduinoOTA.onEnd([] { ui::showMessage(Msg::Done, Msg::Restarting); });
  ArduinoOTA.onError([](ota_error_t error) {
    char buf[24];
    snprintf(buf, sizeof(buf), "OTA error %d", static_cast<int>(error));
    ui::showMessage(Msg::Error, buf);
    delay(2000);
    ui::invalidate();
  });
  ArduinoOTA.begin(true);
  MDNS.addService("http", "tcp", 80);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("\n\n=== SmartClock %s ===\n", FW_VERSION);
  Serial.printf("Reset reason: %s | Free heap: %u bytes\n", ESP.getResetReason().c_str(), ESP.getFreeHeap());

  lcd.begin(boardLcdPins());
  if (!settings::begin(cfg)) Serial.println("LittleFS mount failed; settings are not persisted");
  media::begin();
  lcd.setBrightness(cfg.brightness);
  ui::setLang(cfg.lang);
  ui::begin(lcd);

  const String suffix = chipSuffix();
  const String hostname = "smartclock-" + suffix;
  const String apName = "SmartClock-" + suffix;

  Serial.printf("Config: lang=%s tz=%s brightness=%u%%\n", settings::langName(cfg.lang), cfg.tz.c_str(),
                cfg.brightness);
  Serial.printf("Weather: %s (%s %.4f, %.4f)\n", cfg.weatherEnabled ? "enabled" : "disabled",
                cfg.weatherCity.c_str(), static_cast<double>(cfg.weatherLat), static_cast<double>(cfg.weatherLon));
  Serial.printf("Setup AP: %s | Wi-Fi key: %s | Admin: admin / %s\n", apName.c_str(), cfg.apPass.c_str(),
                cfg.adminPass.c_str());

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(hostname);
  WiFi.setAutoReconnect(true);

  if (WiFi.SSID().isEmpty()) {
    Serial.println("No saved Wi-Fi; starting setup portal...");
    web::runPortal(cfg, apName, 0);
  }
  Serial.printf("Connecting to Wi-Fi: %s...\n", WiFi.SSID().c_str());
  ui::showMessage(Msg::ConnectingWifi, WiFi.SSID().c_str());
  if (!connectSavedWifi()) {
    Serial.println("Wi-Fi connect timed out; starting setup portal...");
    web::runPortal(cfg, apName, PORTAL_RETRY_TIMEOUT_MS);
  }
  Serial.printf("Wi-Fi connected: http://%s (http://%s.local, RSSI %d dBm)\n", WiFi.localIP().toString().c_str(),
                hostname.c_str(), WiFi.RSSI());

  applySettings();
  setupOta(hostname);
  hooks = AppHooks{&cfg, applySettings};
  web::beginAdmin(hooks);
  Serial.println("Web admin & OTA ready.");

  char ip[40];
  snprintf(ip, sizeof(ip), "http://%s", WiFi.localIP().toString().c_str());
  ui::showMessage("SmartClock", ip, hostname.c_str(), FW_VERSION);
  delay(3000);
  ui::invalidate();
}

void loop() {
  ArduinoOTA.handle();
  web::handle();
  const bool wifiUp = WiFi.status() == WL_CONNECTED;
  weather::tick(cfg, wifiUp);
  if (!media::tick(lcd, cfg, false)) {
    if (millis() - lastUiMs >= 100) {
      lastUiMs = millis();
      ui::draw(time(nullptr) > VALID_TIME_EPOCH, wifiUp, weather::data(), cfg.weatherFahrenheit,
               cfg.weatherCity.c_str());
    }
  }
  delay(5);
}
