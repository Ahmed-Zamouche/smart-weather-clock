#pragma once
#include <ESP8266WiFi.h>

enum class DNSReplyCode : uint8_t { NoError = 0 };

class DNSServer {
 public:
  void setErrorReplyCode(DNSReplyCode) {}
  bool start(uint16_t, const char *, const IPAddress &) { return true; }
  void processNextRequest() {}
};
