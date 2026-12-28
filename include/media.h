#pragma once
#include <Arduino.h>

#include "lcd.h"
#include "settings.h"

namespace media {

constexpr const char *DIR_PATH = "/media";

void begin();
void rescan();
size_t count();
String nameAt(size_t i);
size_t sizeAt(size_t i);
String sanitizeName(const String &raw);
bool remove(const String &name);
void fsInfo(size_t &usedBytes, size_t &totalBytes);

// Advances slideshow state; returns true while a slide is displayed (caller should skip clock ui::draw).
bool tick(Lcd &lcd, const Settings &s, bool blocked);
void reset();

}  // namespace media
