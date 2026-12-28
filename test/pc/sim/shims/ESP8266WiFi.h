#pragma once
#include <Arduino.h>

enum WiFiMode { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3 };
enum wl_status_t { WL_IDLE_STATUS = 0, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };

class IPAddress {
 public:
  IPAddress() : a_(127), b_(0), c_(0), d_(1) {}
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : a_(a), b_(b), c_(c), d_(d) {}
  String toString() const {
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u", a_, b_, c_, d_);
    return String(buf);
  }

 private:
  uint8_t a_, b_, c_, d_;
};

class HostWiFi {
 public:
  void persistent(bool) {}
  void mode(WiFiMode) {}
  void hostname(const String &) {}
  void setAutoReconnect(bool) {}
  void begin() {}
  void begin(const char *, const char *) {}
  void disconnect(bool = false) {}
  bool softAPConfig(IPAddress, IPAddress, IPAddress) { return true; }
  bool softAP(const char *, const char * = nullptr) { return true; }
  int scanNetworks(bool = false) { return 2; }
  int scanComplete() const { return 2; }

  wl_status_t status() const { return WL_CONNECTED; }
  String SSID() const { return "SimWiFi-2.4G"; }
  String SSID(int i) const { return i == 0 ? "SimWiFi-2.4G" : "GuestNet"; }
  int32_t RSSI() const { return -48; }
  int32_t RSSI(int i) const { return i == 0 ? -48 : -67; }
  IPAddress localIP() const { return IPAddress(127, 0, 0, 1); }
};

inline HostWiFi WiFi;
