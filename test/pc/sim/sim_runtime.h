#pragma once
#include <cstdint>
#include <cstddef>
#include <string>

namespace sim {

constexpr int16_t LCD_W = 240;
constexpr int16_t LCD_H = 240;

struct Config {
  bool videoStdout = false;
  uint16_t videoPort = 9000;
  uint16_t httpPort = 8080;
  int fps = 10;
  std::string dataDir = ".sim-fs";
  bool noAuth = false;
  bool mockWeather = false;
};

Config &config();

// Virtual ST7789 display state (240x240 big-endian RGB565)
void lcdSetDcPin(int8_t pin);
void lcdDigitalWrite(int8_t pin, int val);
void lcdSetBrightness(uint8_t percent);
void lcdSpiWriteByte(uint8_t b);
void lcdSpiWriteBytes(const uint8_t *data, size_t n);
void lcdSpiWritePattern(const uint8_t *pattern, uint8_t size, uint32_t repeat);
const uint8_t *lcdFramebuffer();
uint8_t lcdBrightness();

// Applies brightness scaling into outBuf (LCD_W * LCD_H * 2 bytes, rgb565be).
void lcdCopyScaledFrame(uint8_t *outBuf);

// Restart signal (for ESP.restart() in web handlers)
bool restartRequested();
void requestRestart();
void clearRestart();

// Video streaming (TCP server or binary stdout)
bool videoStart();
void videoPushFrame();
void videoStop();

// Host timing
uint32_t hostMillis();
void hostDelay(uint32_t ms);

}  // namespace sim
