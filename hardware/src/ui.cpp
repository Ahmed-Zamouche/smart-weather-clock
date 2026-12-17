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
const char WEEKDAYS_KO[] PROGMEM = "일월화수목금토";
const char MONTHS_EN[] PROGMEM = "JanFebMarAprMayJunJulAugSepOctNovDec";

Lcd *lcd = nullptr;
Lang lang = Lang::Ko;
bool dirty = true;
bool messageActive = false;
char lastHm[8];
char lastDate[40];
char lastStatus[32];
uint16_t lastStatusColor = 0;

void resetCache() {
  lastHm[0] = lastDate[0] = lastStatus[0] = '\0';
  lastStatusColor = 0;
}

void formatDate(const struct tm &t, char *out, size_t n) {
  char weekday[4], month[4];
  const uint8_t day = t.tm_wday % 7;
  if (lang == Lang::En) {
    memcpy_P(weekday, WEEKDAYS_EN + 3 * day, 3);
    memcpy_P(month, MONTHS_EN + 3 * (t.tm_mon % 12), 3);
    weekday[3] = month[3] = '\0';
    snprintf_P(out, n, PSTR("%s, %s %d"), weekday, month, t.tm_mday);
  } else {
    memcpy_P(weekday, WEEKDAYS_KO + 3 * day, 3);
    weekday[3] = '\0';
    snprintf_P(out, n, PSTR("%d월 %d일 %s요일"), t.tm_mon + 1, t.tm_mday, weekday);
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

void draw(bool timeValid, bool wifiUp) {
  if (messageActive) return;
  if (dirty) {
    resetCache();
    lcd->fillScreen(BG);
    dirty = false;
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

  if (strcmp(hm, lastHm)) {
    strlcpy(lastHm, hm, sizeof(lastHm));
    lcd->drawText(FONT_L, 0, 67, Lcd::W, ALIGN_CENTER, hm, timeValid ? FG : DIM, BG);
  }
  if (strcmp(date, lastDate)) {
    strlcpy(lastDate, date, sizeof(lastDate));
    lcd->drawText(FONT_S, MARGIN, 132, INNER_W, ALIGN_CENTER, date, timeValid ? DIM : WARN, BG);
  }
  if (strcmp(status, lastStatus) || statusColor != lastStatusColor) {
    strlcpy(lastStatus, status, sizeof(lastStatus));
    lastStatusColor = statusColor;
    lcd->drawText(FONT_XS, MARGIN, 205, INNER_W, ALIGN_CENTER, status, statusColor, BG);
  }
}

}  // namespace ui
