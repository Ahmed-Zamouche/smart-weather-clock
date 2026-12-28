// Host ESP8266WebServer shim backed by a localhost TCP HTTP server (implemented in sim_runtime.cpp).
#pragma once

#include <Arduino.h>

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

enum HTTPMethod { HTTP_ANY = 0, HTTP_GET = 1, HTTP_POST = 2 };
enum HTTPAuthMethod { BASIC_AUTH = 0, DIGEST_AUTH = 1 };
enum HTTPUploadStatus { UPLOAD_FILE_START = 0, UPLOAD_FILE_WRITE = 1, UPLOAD_FILE_END = 2, UPLOAD_FILE_ABORTED = 3 };

constexpr size_t CONTENT_LENGTH_UNKNOWN = static_cast<size_t>(-1);

struct HTTPUpload {
  HTTPUploadStatus status = UPLOAD_FILE_START;
  String filename;
  String name;
  String type;
  size_t totalSize = 0;
  size_t currentSize = 0;
  uint8_t buf[4096];
};

class ESP8266WebServer {
 public:
  using THandlerFunction = std::function<void()>;

  explicit ESP8266WebServer(uint16_t port = 80);
  ~ESP8266WebServer();

  void on(const String &uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn = nullptr);
  void on(const __FlashStringHelper *uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn = nullptr) {
    on(String(uri), method, std::move(fn), std::move(ufn));
  }
  void onNotFound(THandlerFunction fn);

  void begin();
  void handleClient();

  bool hasArg(const String &name) const;
  bool hasArg(const __FlashStringHelper *name) const { return hasArg(String(name)); }
  String arg(const String &name) const;
  String arg(const __FlashStringHelper *name) const { return arg(String(name)); }

  bool hasHeader(const String &name) const;
  bool hasHeader(const __FlashStringHelper *name) const { return hasHeader(String(name)); }

  bool authenticate(const char *username, const char *password);
  void requestAuthentication(HTTPAuthMethod mode = BASIC_AUTH, const char *realm = nullptr,
                             const String &authFailMsg = String());
  void requestAuthentication(HTTPAuthMethod mode, const char *realm, const __FlashStringHelper *authFailMsg) {
    requestAuthentication(mode, realm, String(authFailMsg));
  }

  void sendHeader(const String &name, const String &value);
  void sendHeader(const __FlashStringHelper *name, const String &value) { sendHeader(String(name), value); }
  void sendHeader(const __FlashStringHelper *name, const __FlashStringHelper *value) {
    sendHeader(String(name), String(value));
  }

  void setContentLength(size_t len);
  void send(int code, const String &contentType, const String &content);
  void send(int code, const __FlashStringHelper *contentType, const String &content) {
    send(code, String(contentType), content);
  }
  void send(int code, const __FlashStringHelper *contentType, const __FlashStringHelper *content) {
    send(code, String(contentType), String(content));
  }
  void sendContent(const String &chunk);

  HTTPUpload &upload() { return upload_; }

 private:
  struct Route {
    std::string uri;
    HTTPMethod method;
    THandlerFunction handler;
    THandlerFunction uploadHandler;
  };

  void dispatchRequest(uintptr_t clientSock);
  void flushResponse(uintptr_t clientSock);

  uint16_t configuredPort_ = 80;
  uintptr_t listenSock_ = static_cast<uintptr_t>(-1);
  std::vector<Route> routes_;
  THandlerFunction notFound_;

  // Per-request state
  std::map<std::string, std::string> args_;
  std::map<std::string, std::string> reqHeaders_;
  HTTPUpload upload_;

  // Per-response state
  int respCode_ = 200;
  std::string respContentType_ = "text/plain";
  std::vector<std::pair<std::string, std::string>> respHeaders_;
  std::string respBody_;
  bool respStarted_ = false;
};
