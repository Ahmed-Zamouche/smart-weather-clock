#pragma once
#include "i18n.h"
#include "lcd.h"
#include "settings.h"
#include "weather.h"

namespace ui {

void begin(Lcd &lcd);
void showMessage(const char *title, const char *line1 = "", const char *line2 = "", const char *line3 = "");
void showMessage(Msg title, const char *line1 = "");
void showMessage(Msg title, Msg line1);
void showSetup(const char *apName, const char *apPass, const char *adminPass);
void invalidate();
// Selects the screen language; the next draw() repaints the whole screen only when it changed.
void setLang(Lang lang);
void draw(bool timeValid, bool wifiUp, const WeatherData &wx, bool fahrenheit, const char *city);

}  // namespace ui
