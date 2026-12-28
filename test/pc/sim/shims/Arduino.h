// Host-side Arduino.h shim for the SmartClock simulator (zero #ifdefs in firmware src/).
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <string>

#include "../sim_runtime.h"

#define PROGMEM
#define PGM_P const char *
#define PSTR(s) (s)
#define pgm_read_byte(addr) (*reinterpret_cast<const uint8_t *>(addr))
#define pgm_read_word(addr) (*reinterpret_cast<const uint16_t *>(addr))
#define pgm_read_ptr(addr) (*reinterpret_cast<const void *const *>(addr))
#define strcpy_P strcpy
#define strncpy_P strncpy
#define strlen_P strlen
#define strcmp_P strcmp
#define snprintf_P snprintf
#define memcpy_P memcpy

class __FlashStringHelper;
#define FPSTR(p) (reinterpret_cast<const __FlashStringHelper *>(p))
#define F(s) FPSTR(s)

#ifndef LOW
#define LOW 0
#endif
#ifndef HIGH
#define HIGH 1
#endif
#ifndef OUTPUT
#define OUTPUT 1
#endif

#if defined(_MSC_VER)
inline struct tm *localtime_r(const time_t *timer, struct tm *buf) {
  return localtime_s(buf, timer) == 0 ? buf : nullptr;
}
#endif

#if !defined(__APPLE__) && !defined(__FreeBSD__) && !defined(HAVE_STRLCPY)
inline size_t strlcpy(char *dst, const char *src, size_t size) {
  size_t len = std::strlen(src);
  if (size > 0) {
    size_t copy = len >= size ? size - 1 : len;
    std::memcpy(dst, src, copy);
    dst[copy] = '\0';
  }
  return len;
}
#endif

class String : public std::string {
 public:
  using std::string::string;
  String() = default;
  String(const std::string &s) : std::string(s) {}
  String(const char *s) : std::string(s ? s : "") {}
  String(const __FlashStringHelper *s) : std::string(s ? reinterpret_cast<const char *>(s) : "") {}
  explicit String(int v) : std::string(std::to_string(v)) {}
  explicit String(unsigned int v) : std::string(std::to_string(v)) {}
  explicit String(long v) : std::string(std::to_string(v)) {}
  explicit String(unsigned long v) : std::string(std::to_string(v)) {}

  bool isEmpty() const { return empty(); }

  size_t write(uint8_t c) {
    push_back(static_cast<char>(c));
    return 1;
  }

  size_t write(const uint8_t *buf, size_t len) {
    if (buf && len) append(reinterpret_cast<const char *>(buf), len);
    return len;
  }

  void trim() {
    size_t start = 0;
    while (start < size() && std::isspace(static_cast<unsigned char>((*this)[start]))) start++;
    size_t end = size();
    while (end > start && std::isspace(static_cast<unsigned char>((*this)[end - 1]))) end--;
    assign(substr(start, end - start));
  }

  long toInt() const { return std::strtol(c_str(), nullptr, 10); }

  String substring(size_t beginIndex) const {
    if (beginIndex >= size()) return String();
    return String(substr(beginIndex));
  }

  String substring(size_t beginIndex, size_t endIndex) const {
    if (beginIndex >= size() || endIndex <= beginIndex) return String();
    return String(substr(beginIndex, endIndex - beginIndex));
  }

  int indexOf(char c, size_t from = 0) const {
    size_t pos = find(c, from);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
  }

  int indexOf(const char *s, size_t from = 0) const {
    size_t pos = find(s, from);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
  }

  int lastIndexOf(char c) const {
    size_t pos = rfind(c);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
  }

  bool endsWith(const char *suffix) const {
    if (!suffix) return false;
    size_t slen = std::strlen(suffix);
    return size() >= slen && compare(size() - slen, slen, suffix) == 0;
  }

  bool startsWith(const char *prefix) const {
    if (!prefix) return false;
    size_t plen = std::strlen(prefix);
    return size() >= plen && compare(0, plen, prefix) == 0;
  }

  String &operator+=(const String &s) {
    append(s);
    return *this;
  }
  String &operator+=(const char *s) {
    if (s) append(s);
    return *this;
  }
  String &operator+=(char c) {
    push_back(c);
    return *this;
  }
  String &operator+=(const __FlashStringHelper *s) { return *this += reinterpret_cast<const char *>(s); }
  String &operator+=(int v) {
    append(std::to_string(v));
    return *this;
  }
  String &operator+=(unsigned int v) {
    append(std::to_string(v));
    return *this;
  }
  String &operator+=(long v) {
    append(std::to_string(v));
    return *this;
  }
  String &operator+=(unsigned long v) {
    append(std::to_string(v));
    return *this;
  }

  bool operator==(const __FlashStringHelper *s) const {
    return *this == (s ? reinterpret_cast<const char *>(s) : "");
  }
  bool operator!=(const __FlashStringHelper *s) const { return !(*this == s); }
};

inline String operator+(const String &a, const String &b) {
  String r = a;
  r += b;
  return r;
}
inline String operator+(const String &a, const char *b) {
  String r = a;
  r += b;
  return r;
}
inline String operator+(const char *a, const String &b) {
  String r(a);
  r += b;
  return r;
}

inline const String emptyString;

template <typename T, typename L, typename H>
T constrain(T v, L lo, H hi) {
  return v < static_cast<T>(lo) ? static_cast<T>(lo) : (v > static_cast<T>(hi) ? static_cast<T>(hi) : v);
}

inline uint32_t millis() { return sim::hostMillis(); }
inline void delay(uint32_t ms) { sim::hostDelay(ms); }
inline void yield() {}

inline void pinMode(int8_t, uint8_t) {}
inline void digitalWrite(int8_t pin, uint8_t val) { sim::lcdDigitalWrite(pin, val); }
inline void analogWriteRange(uint32_t) {}
inline void analogWrite(int8_t, int val) {
  // Active-low backlight in board.h: 0 = 100%, 255 = 0%.
  int duty = 255 - constrain(val, 0, 255);
  sim::lcdSetBrightness(static_cast<uint8_t>((duty * 100 + 127) / 255));
}

class HostSerial {
 public:
  void begin(uint32_t) {}
  void println(const char *s) { std::fprintf(stderr, "%s\n", s ? s : ""); }
  void println(const String &s) { std::fprintf(stderr, "%s\n", s.c_str()); }
  void printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(stderr, fmt, ap);
    va_end(ap);
  }
};

inline HostSerial Serial;

class HostEsp {
 public:
  uint32_t getChipId() const { return 0x51A0C10C; }
  uint32_t getFreeHeap() const { return 38400; }
  uint32_t getFreeSketchSpace() const { return 1044464; }
  String getResetReason() const { return "Host Simulator"; }
  uint32_t random() const {
    static std::mt19937 rng(std::random_device{}());
    return rng();
  }
  void restart() const {
    std::fprintf(stderr, "[sim] ESP.restart() requested\n");
    sim::requestRestart();
  }
};

inline HostEsp ESP;
