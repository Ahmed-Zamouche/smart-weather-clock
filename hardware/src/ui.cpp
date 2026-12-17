#include "ui.h"

#include <time.h>

namespace ui {
namespace {

constexpr uint16_t BG = rgb565(0, 0, 0);
constexpr uint16_t FG = rgb565(255, 255, 255);
constexpr uint16_t DIM = rgb565(160, 166, 180);
constexpr uint16_t WARN = rgb565(255, 170, 40);
constexpr uint16_t ACCENT = rgb565(120, 200, 255);
constexpr int16_t MARGIN = 8;
constexpr int16_t INNER_W = Lcd::W - 2 * MARGIN;

const char WEEKDAYS_EN[] PROGMEM = "SunMonTueWedThuFriSat";
const char WD_SV_0[] PROGMEM = "Sön";
const char WD_SV_1[] PROGMEM = "Mån";
const char WD_SV_2[] PROGMEM = "Tis";
const char WD_SV_3[] PROGMEM = "Ons";
const char WD_SV_4[] PROGMEM = "Tor";
const char WD_SV_5[] PROGMEM = "Fre";
const char WD_SV_6[] PROGMEM = "Lör";
const char *const WEEKDAYS_SV[] PROGMEM = {WD_SV_0, WD_SV_1, WD_SV_2, WD_SV_3, WD_SV_4, WD_SV_5, WD_SV_6};
const char MONTHS_EN[] PROGMEM = "JanFebMarAprMayJunJulAugSepOctNovDec";
const char MONTHS_SV[] PROGMEM = "janfebmaraprmajjunjulaugsepoktnovdec";

Lcd *lcd = nullptr;
Lang lang = Lang::En;
bool dirty = true;
bool messageActive = false;
char lastHm[8];
char lastDate[40];
char lastStatus[32];
char lastWxTemp[16];
char lastWxDesc[48];
int lastWxCode = -1;
bool lastWxDay = true;
bool lastHasWeather = false;
uint16_t lastStatusColor = 0;

void resetCache() {
  lastHm[0] = lastDate[0] = lastStatus[0] = lastWxTemp[0] = lastWxDesc[0] = '\0';
  lastWxCode = -1;
  lastStatusColor = 0;
}

void drawCloud(int16_t cx, int16_t cy, uint16_t color) {
  lcd->fillCircle(cx - 6, cy + 2, 6, color);
  lcd->fillCircle(cx + 1, cy - 2, 8, color);
  lcd->fillCircle(cx + 8, cy + 2, 6, color);
  lcd->fillRect(cx - 6, cy + 2, 15, 7, color);
}

void drawSun(int16_t cx, int16_t cy, int16_t r) {
  const uint16_t sunCol = rgb565(255, 200, 40);
  lcd->fillCircle(cx, cy, r, sunCol);
  lcd->fillRect(cx - 1, cy - r - 4, 2, 3, sunCol);
  lcd->fillRect(cx - 1, cy + r + 2, 2, 3, sunCol);
  lcd->fillRect(cx - r - 4, cy - 1, 3, 2, sunCol);
  lcd->fillRect(cx + r + 2, cy - 1, 3, 2, sunCol);
}

void drawMoon(int16_t cx, int16_t cy, int16_t r) {
  lcd->fillCircle(cx, cy, r, rgb565(235, 225, 145));
  lcd->fillCircle(cx + r / 2, cy - r / 3, r - 1, BG);
}

void drawWeatherIcon(int16_t x, int16_t y, int code, bool isDay) {
  lcd->fillRect(x, y, 36, 34, BG);
  if (code == 0) {
    if (isDay) drawSun(x + 18, y + 17, 7);
    else drawMoon(x + 18, y + 17, 8);
  } else if (code <= 2) {
    if (isDay) drawSun(x + 25, y + 10, 5);
    else drawMoon(x + 25, y + 10, 5);
    drawCloud(x + 15, y + 19, rgb565(225, 232, 242));
  } else if (code == 3) {
    drawCloud(x + 18, y + 17, rgb565(190, 200, 212));
  } else if (code == 45 || code == 48) {
    const uint16_t fogCol = rgb565(170, 180, 195);
    lcd->fillRect(x + 5, y + 9, 26, 3, fogCol);
    lcd->fillRect(x + 8, y + 16, 22, 3, fogCol);
    lcd->fillRect(x + 4, y + 23, 25, 3, fogCol);
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    drawCloud(x + 18, y + 13, rgb565(175, 185, 200));
    const uint16_t rainCol = rgb565(80, 170, 255);
    lcd->fillRect(x + 10, y + 24, 2, 6, rainCol);
    lcd->fillRect(x + 17, y + 26, 2, 6, rainCol);
    lcd->fillRect(x + 24, y + 24, 2, 6, rainCol);
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    drawCloud(x + 18, y + 13, rgb565(210, 220, 235));
    const uint16_t snowCol = rgb565(220, 245, 255);
    lcd->fillRect(x + 9, y + 25, 3, 3, snowCol);
    lcd->fillRect(x + 17, y + 28, 3, 3, snowCol);
    lcd->fillRect(x + 24, y + 25, 3, 3, snowCol);
  } else if (code >= 95) {
    drawCloud(x + 18, y + 12, rgb565(140, 150, 165));
    const uint16_t boltCol = rgb565(255, 220, 40);
    lcd->fillRect(x + 17, y + 21, 5, 3, boltCol);
    lcd->fillRect(x + 15, y + 24, 5, 3, boltCol);
    lcd->fillRect(x + 17, y + 27, 3, 4, boltCol);
  } else {
    drawCloud(x + 18, y + 17, rgb565(190, 200, 212));
  }
}

void formatDate(const struct tm &t, char *out, size_t n) {
  char weekday[8], month[4];
  const uint8_t day = t.tm_wday % 7;
  if (lang == Lang::En) {
    memcpy_P(weekday, WEEKDAYS_EN + 3 * day, 3);
    memcpy_P(month, MONTHS_EN + 3 * (t.tm_mon % 12), 3);
    weekday[3] = month[3] = '\0';
    snprintf_P(out, n, PSTR("%s, %s %d"), weekday, month, t.tm_mday);
  } else {
    strcpy_P(weekday, reinterpret_cast<PGM_P>(pgm_read_ptr(&WEEKDAYS_SV[day])));
    memcpy_P(month, MONTHS_SV + 3 * (t.tm_mon % 12), 3);
    month[3] = '\0';
    snprintf_P(out, n, PSTR("%s %d %s"), weekday, t.tm_mday, month);
  }
}

}  // namespace

void begin(Lcd &display) {
  lcd = &display;
  invalidate();
}

void invalidate() {
  messageActive = false;
  dirty = true;
  resetCache();
  if (lcd) lcd->fillScreen(BG);
}

void setLang(Lang next) {
  if (next == lang) return;
  lang = next;
  dirty = true;
}

void showMessage(const char *title, const char *line1, const char *line2, const char *line3) {
  messageActive = true;
  lcd->fillScreen(BG);
  lcd->drawText(FONT_M, MARGIN, 40, INNER_W, ALIGN_CENTER, title, ACCENT, BG);
  lcd->drawText(FONT_S, MARGIN, 96, INNER_W, ALIGN_CENTER, line1, FG, BG);
  lcd->drawText(FONT_S, MARGIN, 124, INNER_W, ALIGN_CENTER, line2, FG, BG);
  lcd->drawText(FONT_S, MARGIN, 152, INNER_W, ALIGN_CENTER, line3, DIM, BG);
}

void showMessage(Msg title, const char *line1) {
  char t[32];
  i18n::copy(lang, title, t, sizeof(t));
  showMessage(t, line1);
}

void showMessage(Msg title, Msg line1) {
  char l[32];
  i18n::copy(lang, line1, l, sizeof(l));
  showMessage(title, l);
}

void showSetup(const char *apName, const char *apPass, const char *adminPass) {
  char buf[64];
  messageActive = true;
  lcd->fillScreen(BG);
  i18n::copy(lang, Msg::SetupMode, buf, sizeof(buf));
  lcd->drawText(FONT_M, MARGIN, 6, INNER_W, ALIGN_CENTER, buf, ACCENT, BG);
  lcd->drawText(FONT_S, MARGIN, 44, INNER_W, ALIGN_LEFT, "Wi-Fi", DIM, BG);
  lcd->drawText(FONT_M, MARGIN, 64, INNER_W, ALIGN_LEFT, apName, FG, BG);
  i18n::copy(lang, Msg::Password, buf, sizeof(buf));
  lcd->drawText(FONT_S, MARGIN, 96, INNER_W, ALIGN_LEFT, buf, DIM, BG);
  lcd->drawText(FONT_M, MARGIN, 116, INNER_W, ALIGN_LEFT, apPass, FG, BG);
  i18n::copy(lang, Msg::OpenAddress, buf, sizeof(buf));
  lcd->drawText(FONT_S, MARGIN, 150, INNER_W, ALIGN_LEFT, buf, DIM, BG);
  snprintf_P(buf, sizeof(buf), i18n::text(lang, Msg::AdminLogin), adminPass);
  lcd->drawText(FONT_S, MARGIN, 176, INNER_W, ALIGN_LEFT, buf, WARN, BG);
}

void draw(bool timeValid, bool wifiUp, const WeatherData &wx, bool fahrenheit, const char *city) {
  if (messageActive) return;
  if (dirty || wx.valid != lastHasWeather) {
    resetCache();
    lcd->fillScreen(BG);
    dirty = false;
    lastHasWeather = wx.valid;
  }

  char hm[8], date[40], status[32];
  uint16_t statusColor = DIM;
  if (timeValid) {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
    formatDate(t, date, sizeof(date));
    if (wifiUp) {
      status[0] = '\0';
    } else {
      i18n::copy(lang, Msg::WifiLost, status, sizeof(status));
      statusColor = WARN;
    }
  } else {
    strlcpy(hm, "--:--", sizeof(hm));
    i18n::copy(lang, wifiUp ? Msg::SyncingTime : Msg::ConnectingWifi, date, sizeof(date));
    status[0] = '\0';
    statusColor = WARN;
  }

  const int16_t hmY = wx.valid ? 26 : 67;
  const int16_t dateY = wx.valid ? 90 : 132;

  if (strcmp(hm, lastHm)) {
    strlcpy(lastHm, hm, sizeof(lastHm));
    lcd->drawText(FONT_L, 0, hmY, Lcd::W, ALIGN_CENTER, hm, timeValid ? FG : DIM, BG);
  }
  if (strcmp(date, lastDate)) {
    strlcpy(lastDate, date, sizeof(lastDate));
    lcd->drawText(FONT_S, MARGIN, dateY, INNER_W, ALIGN_CENTER, date, timeValid ? DIM : WARN, BG);
  }
  if (wx.valid) {
    char wxTemp[16], wxCond[24], wxDesc[48];
    const float tVal = fahrenheit ? (wx.tempC * 1.8f + 32.0f) : wx.tempC;
    const int tInt = static_cast<int>(tVal >= 0 ? tVal + 0.5f : tVal - 0.5f);
    snprintf(wxTemp, sizeof(wxTemp), "%d°%c", tInt, fahrenheit ? 'F' : 'C');
    i18n::copy(lang, weather::conditionMsg(wx.code), wxCond, sizeof(wxCond));
    if (city && city[0]) {
      snprintf(wxDesc, sizeof(wxDesc), "%s · %s", city, wxCond);
    } else {
      strlcpy(wxDesc, wxCond, sizeof(wxDesc));
    }
    if (strcmp(wxTemp, lastWxTemp) || wx.code != lastWxCode || wx.isDay != lastWxDay) {
      strlcpy(lastWxTemp, wxTemp, sizeof(lastWxTemp));
      lastWxCode = wx.code;
      lastWxDay = wx.isDay;
      lcd->fillRect(MARGIN, 122, INNER_W, 36, BG);
      const int16_t tw = lcd->textWidth(FONT_M, wxTemp);
      const int16_t startX = (Lcd::W - (36 + 8 + tw)) / 2;
      drawWeatherIcon(startX, 122, wx.code, wx.isDay);
      lcd->drawText(FONT_M, startX + 44, 127, tw + 2, ALIGN_LEFT, wxTemp, ACCENT, BG);
    }
    if (strcmp(wxDesc, lastWxDesc)) {
      strlcpy(lastWxDesc, wxDesc, sizeof(lastWxDesc));
      lcd->drawText(FONT_S, MARGIN, 160, INNER_W, ALIGN_CENTER, wxDesc, FG, BG);
    }
  }
  if (strcmp(status, lastStatus) || statusColor != lastStatusColor) {
    strlcpy(lastStatus, status, sizeof(lastStatus));
    lastStatusColor = statusColor;
    lcd->drawText(FONT_XS, MARGIN, 205, INNER_W, ALIGN_CENTER, status, statusColor, BG);
  }
}

}  // namespace ui
