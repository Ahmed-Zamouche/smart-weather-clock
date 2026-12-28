// Host HTTPClient shim for src/weather.cpp (live HTTP GET with graceful mock fallback).
#pragma once

#include <Arduino.h>
#include <WiFiClient.h>

#include "../sim_runtime.h"

#define HTTP_CODE_OK 200

namespace sim {
// Implemented in sim_runtime.cpp using Winsock2 / POSIX sockets.
int httpGetPlain(const std::string &url, uint16_t timeoutMs, std::string &outBody);
}  // namespace sim

class HTTPClient {
 public:
  void setTimeout(uint16_t ms) { timeoutMs_ = ms; }

  bool begin(WiFiClient &, const char *url) {
    url_ = url ? url : "";
    body_.clear();
    return !url_.empty();
  }

  int GET() {
    static constexpr const char *MOCK_JSON =
        R"({"current":{"temperature_2m":18.4,"relative_humidity_2m":64,"weather_code":2,"is_day":1},)"
        R"("hourly":{"temperature_2m":[18.4,17.9,16.8,15.5,14.2,13.6,13.1,12.8]}})";
    if (sim::config().mockWeather) {
      body_ = MOCK_JSON;
      return HTTP_CODE_OK;
    }
    int status = sim::httpGetPlain(url_, timeoutMs_, body_);
    if (status == HTTP_CODE_OK && !body_.empty()) return HTTP_CODE_OK;
    // Graceful fallback when offline or blocked.
    body_ = MOCK_JSON;
    return HTTP_CODE_OK;
  }

  String getString() const { return String(body_); }
  String errorToString(int code) const { return String("HTTP ") + String(code); }
  void end() {}

 private:
  uint16_t timeoutMs_ = 5000;
  std::string url_;
  std::string body_;
};
