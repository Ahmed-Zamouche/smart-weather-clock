#pragma once
#include <Arduino.h>

#define U_FLASH 0

class HostUpdater {
 public:
  bool begin(size_t, int = U_FLASH) {
    err_.clear();
    return true;
  }
  size_t write(uint8_t *, size_t len) { return len; }
  bool end(bool = false) { return true; }
  bool hasError() const { return !err_.empty(); }
  String getErrorString() const { return err_; }

 private:
  String err_;
};

inline HostUpdater Update;
