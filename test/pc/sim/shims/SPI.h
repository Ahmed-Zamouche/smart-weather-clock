// Host SPI shim that feeds ST7789 commands and pixel writes into the virtual 240x240 framebuffer.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../sim_runtime.h"

#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3
#define MSBFIRST 1

struct SPISettings {
  SPISettings(uint32_t = 0, uint8_t = MSBFIRST, uint8_t = SPI_MODE0) {}
};

class HostSPI {
 public:
  void begin() {}
  void beginTransaction(const SPISettings &) {}
  void endTransaction() {}
  void write(uint8_t b) { sim::lcdSpiWriteByte(b); }
  void writeBytes(const uint8_t *data, size_t n) { sim::lcdSpiWriteBytes(data, n); }
  void writePattern(const uint8_t *pattern, uint8_t size, uint32_t repeat) {
    sim::lcdSpiWritePattern(pattern, size, repeat);
  }
};

inline HostSPI SPI;
