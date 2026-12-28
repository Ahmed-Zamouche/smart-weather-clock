#include "ui.h"

#include <time.h>

namespace ui {
namespace {

// Modern OLED/IPS dark dashboard palette
constexpr uint16_t BG = rgb565(0, 0, 0);
constexpr uint16_t FG = rgb565(245, 248, 255);
constexpr uint16_t DIM = rgb565(135, 150, 175);
constexpr uint16_t WARN = rgb565(255, 176, 48);
constexpr uint16_t ACCENT = rgb565(56, 210, 255);
constexpr uint16_t GOLD = rgb565(255, 200, 62);
constexpr uint16_t CORAL = rgb565(242, 62, 74);
constexpr uint16_t CORAL_HI = rgb565(255, 150, 155);
constexpr uint16_t MINT = rgb565(52, 224, 160);
constexpr uint16_t INDIGO = rgb565(72, 92, 215);
constexpr uint16_t CARD_BG = rgb565(18, 23, 34);
constexpr uint16_t CARD_BORDER = rgb565(42, 54, 76);
constexpr uint16_t TRACK_BG = rgb565(28, 36, 52);
constexpr int16_t MARGIN = 8;
constexpr int16_t INNER_W = Lcd::W - 2 * MARGIN;

const char WEEKDAYS_EN[] PROGMEM = "SUNMONTUEWEDTHUFRISAT";
const char WD_SV_0[] PROGMEM = "SÖN";
const char WD_SV_1[] PROGMEM = "MÅN";
const char WD_SV_2[] PROGMEM = "TIS";
const char WD_SV_3[] PROGMEM = "ONS";
const char WD_SV_4[] PROGMEM = "TOR";
const char WD_SV_5[] PROGMEM = "FRE";
const char WD_SV_6[] PROGMEM = "LÖR";
const char *const WEEKDAYS_SV[] PROGMEM = {WD_SV_0, WD_SV_1, WD_SV_2, WD_SV_3, WD_SV_4, WD_SV_5, WD_SV_6};
const char MONTHS_EN[] PROGMEM = "JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC";
const char MONTHS_SV[] PROGMEM = "JANFEBMARAPRMAJJUNJULAUGSEPOKTNOVDEC";

const char WD_AR_0[] PROGMEM = "الأحد";
const char WD_AR_1[] PROGMEM = "الإثنين";
const char WD_AR_2[] PROGMEM = "الثلاثاء";
const char WD_AR_3[] PROGMEM = "الأربعاء";
const char WD_AR_4[] PROGMEM = "الخميس";
const char WD_AR_5[] PROGMEM = "الجمعة";
const char WD_AR_6[] PROGMEM = "السبت";
const char *const WEEKDAYS_AR[] PROGMEM = {WD_AR_0, WD_AR_1, WD_AR_2, WD_AR_3, WD_AR_4, WD_AR_5, WD_AR_6};

const char MO_AR_0[] PROGMEM = "يناير";
const char MO_AR_1[] PROGMEM = "فبراير";
const char MO_AR_2[] PROGMEM = "مارس";
const char MO_AR_3[] PROGMEM = "أبريل";
const char MO_AR_4[] PROGMEM = "مايو";
const char MO_AR_5[] PROGMEM = "يونيو";
const char MO_AR_6[] PROGMEM = "يوليو";
const char MO_AR_7[] PROGMEM = "أغسطس";
const char MO_AR_8[] PROGMEM = "سبتمبر";
const char MO_AR_9[] PROGMEM = "أكتوبر";
const char MO_AR_10[] PROGMEM = "نوفمبر";
const char MO_AR_11[] PROGMEM = "ديسمبر";
const char *const MONTHS_AR[] PROGMEM = {MO_AR_0, MO_AR_1, MO_AR_2, MO_AR_3, MO_AR_4, MO_AR_5,
                                         MO_AR_6, MO_AR_7, MO_AR_8, MO_AR_9, MO_AR_10, MO_AR_11};

enum class Frame : uint8_t { Time, Weather, Calendar, Message, Count };

Lcd *lcd = nullptr;
Lang lang = Lang::En;
bool dirty = true;
bool messageActive = false;

Frame activeFrame = Frame::Time;
uint32_t frameStartMs = 0;

char liveTitle[48];
char liveBody[128];
uint32_t liveSetMs = 0;
uint32_t liveTtlMs = 0;

// Per-frame render caches so static regions don't flicker on 100-250ms ticks.
char lastHm[8];
int lastDay = -1;
int lastMinute = -1;
bool lastWifiUp = true;
bool lastTimeValid = false;
bool lastAnalogClock = false;
int lastAnalogHour = -1;
int lastAnalogMin = -1;
int lastAnalogSec = -1;
char lastWxTemp[16];
char lastWxDesc[80];
int lastWxHum = -99;
int lastWxCode = -1;
bool lastWxDay = true;
bool lastWxValid = false;
uint8_t lastHourlyCount = 0;
char lastMsgTitle[48];
char lastMsgBody[128];

void resetCache() {
  lastHm[0] = lastWxTemp[0] = lastWxDesc[0] = lastMsgTitle[0] = lastMsgBody[0] = '\0';
  lastDay = -1;
  lastMinute = -1;
  lastAnalogHour = -1;
  lastAnalogMin = -1;
  lastAnalogSec = -1;
  lastWxHum = -99;
  lastWxCode = -1;
  lastWxValid = false;
  lastHourlyCount = 0;
}

bool hasLiveMessage() {
  if (!liveBody[0]) return false;
  if (liveTtlMs && (millis() - liveSetMs >= liveTtlMs)) {
    liveTitle[0] = liveBody[0] = '\0';
    liveTtlMs = 0;
    return false;
  }
  return true;
}

bool hasAnyMessage(const Settings &cfg) { return hasLiveMessage() || !cfg.msgBody.isEmpty(); }

uint32_t frameDurationMs(Frame f, const Settings &cfg, bool timeValid, const WeatherData &wx) {
  switch (f) {
    case Frame::Time: return static_cast<uint32_t>(cfg.clockSec) * 1000UL;
    case Frame::Weather: return (cfg.weatherEnabled && wx.valid) ? static_cast<uint32_t>(cfg.weatherSec) * 1000UL : 0;
    case Frame::Calendar: return timeValid ? static_cast<uint32_t>(cfg.calSec) * 1000UL : 0;
    case Frame::Message: return hasAnyMessage(cfg) ? static_cast<uint32_t>(cfg.msgSec) * 1000UL : 0;
    default: return 0;
  }
}

// --- Modern geometric drawing primitives ---

void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  if (r <= 0) {
    lcd->fillRect(x, y, w, h, color);
    return;
  }
  lcd->fillRect(x + r, y, w - 2 * r, h, color);
  lcd->fillRect(x, y + r, w, h - 2 * r, color);
  lcd->fillCircle(x + r, y + r, r, color);
  lcd->fillCircle(x + w - r - 1, y + r, r, color);
  lcd->fillCircle(x + r, y + h - r - 1, r, color);
  lcd->fillCircle(x + w - r - 1, y + h - r - 1, r, color);
}

void fillRoundRectTop(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  if (r * 2 > w) r = w / 2;
  if (r > h) r = h;
  lcd->fillRect(x + r, y, w - 2 * r, h, color);
  lcd->fillRect(x, y + r, w, h - r, color);
  lcd->fillCircle(x + r, y + r, r, color);
  lcd->fillCircle(x + w - r - 1, y + r, r, color);
}

void drawCard(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fill = CARD_BG,
              uint16_t border = CARD_BORDER) {
  fillRoundRect(x, y, w, h, r, border);
  fillRoundRect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, fill);
}

// --- Modern layered weather & sensor symbols ---

void drawLayeredCloud(int16_t cx, int16_t cy, uint16_t topCol, uint16_t shadeCol) {
  // Subtle cool underside shadow
  lcd->fillCircle(cx - 15, cy + 7, 12, shadeCol);
  lcd->fillCircle(cx + 18, cy + 7, 12, shadeCol);
  lcd->fillRect(cx - 15, cy + 7, 34, 12, shadeCol);
  // Crisp bright upper puffs
  lcd->fillCircle(cx - 14, cy + 4, 12, topCol);
  lcd->fillCircle(cx + 2, cy - 6, 17, topCol);
  lcd->fillCircle(cx + 17, cy + 4, 12, topCol);
  lcd->fillRect(cx - 14, cy + 3, 32, 13, topCol);
}

void drawModernSun(int16_t cx, int16_t cy, int16_t r, uint16_t bgCol) {
  // Soft warm glow halo via antialiased ring
  const ArcSpan glow = {0.0f, 360.0f, rgb565(95, 62, 12)};
  lcd->drawRing(static_cast<float>(cx), static_cast<float>(cy), static_cast<float>(r + 5), 2.2f, &glow, 1, bgCol);
  // Sun rays (rounded pills/dots)
  const uint16_t rayCol = rgb565(255, 190, 45);
  lcd->fillCircle(cx, cy - r - 7, 2, rayCol);
  lcd->fillCircle(cx, cy + r + 7, 2, rayCol);
  lcd->fillCircle(cx - r - 7, cy, 2, rayCol);
  lcd->fillCircle(cx + r + 7, cy, 2, rayCol);
  const int16_t d = static_cast<int16_t>((r + 7) * 0.71f);
  lcd->fillCircle(cx - d, cy - d, 2, rayCol);
  lcd->fillCircle(cx + d, cy - d, 2, rayCol);
  lcd->fillCircle(cx - d, cy + d, 2, rayCol);
  lcd->fillCircle(cx + d, cy + d, 2, rayCol);
  // Warm orange rim + golden core
  lcd->fillCircle(cx, cy, r, rgb565(255, 165, 30));
  lcd->fillCircle(cx - 1, cy - 1, r - 2, GOLD);
}

void drawModernMoon(int16_t cx, int16_t cy, int16_t r, uint16_t bgCol) {
  lcd->fillCircle(cx, cy, r, rgb565(245, 232, 155));
  lcd->fillCircle(cx + r / 2 + 1, cy - r / 3, r - 2, bgCol);
  // Tiny twinkling stars
  lcd->fillCircle(cx + r - 2, cy - r + 4, 1, rgb565(180, 210, 255));
  lcd->fillCircle(cx - r + 1, cy - r + 6, 1, rgb565(180, 210, 255));
}

void drawBigWeatherIcon(int16_t cx, int16_t cy, int code, bool isDay) {
  lcd->fillRect(cx - 48, cy - 36, 96, 72, BG);
  if (code == 0) {
    if (isDay) drawModernSun(cx, cy, 15, BG);
    else drawModernMoon(cx, cy, 17, BG);
  } else if (code <= 2) {
    if (isDay) drawModernSun(cx + 15, cy - 11, 10, BG);
    else drawModernMoon(cx + 15, cy - 11, 10, BG);
    drawLayeredCloud(cx - 5, cy + 6, rgb565(236, 242, 252), rgb565(150, 170, 198));
  } else if (code == 3) {
    drawLayeredCloud(cx, cy + 2, rgb565(205, 215, 230), rgb565(125, 140, 162));
  } else if (code == 45 || code == 48) {
    const uint16_t fog1 = rgb565(185, 200, 220);
    const uint16_t fog2 = rgb565(125, 140, 165);
    fillRoundRect(cx - 30, cy - 16, 60, 6, 3, fog1);
    fillRoundRect(cx - 22, cy - 3, 50, 6, 3, fog2);
    fillRoundRect(cx - 28, cy + 10, 56, 6, 3, fog1);
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    drawLayeredCloud(cx, cy - 9, rgb565(190, 204, 222), rgb565(115, 130, 152));
    const uint16_t rainCol = ACCENT;
    fillRoundRect(cx - 18, cy + 15, 4, 13, 2, rainCol);
    fillRoundRect(cx - 2, cy + 19, 4, 13, 2, rainCol);
    fillRoundRect(cx + 14, cy + 15, 4, 13, 2, rainCol);
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    drawLayeredCloud(cx, cy - 9, rgb565(225, 236, 250), rgb565(150, 170, 196));
    const uint16_t snowCol = rgb565(210, 245, 255);
    lcd->fillCircle(cx - 16, cy + 20, 3, snowCol);
    lcd->fillCircle(cx, cy + 26, 3, snowCol);
    lcd->fillCircle(cx + 16, cy + 20, 3, snowCol);
  } else if (code >= 95) {
    drawLayeredCloud(cx, cy - 11, rgb565(150, 162, 182), rgb565(90, 100, 118));
    const uint16_t boltCol = GOLD;
    lcd->fillRect(cx - 1, cy + 10, 9, 6, boltCol);
    lcd->fillRect(cx - 5, cy + 16, 9, 6, boltCol);
    lcd->fillRect(cx - 2, cy + 22, 6, 8, boltCol);
  } else {
    drawLayeredCloud(cx, cy + 2, rgb565(205, 215, 230), rgb565(125, 140, 162));
  }
}

void drawMiniWeatherIcon(int16_t cx, int16_t cy, int code, bool isDay, uint16_t bgCol) {
  if (code == 0) {
    if (isDay) {
      lcd->fillCircle(cx, cy, 8, GOLD);
      lcd->fillCircle(cx, cy - 11, 1, GOLD);
      lcd->fillCircle(cx, cy + 11, 1, GOLD);
      lcd->fillCircle(cx - 11, cy, 1, GOLD);
      lcd->fillCircle(cx + 11, cy, 1, GOLD);
    } else {
      lcd->fillCircle(cx, cy, 8, rgb565(240, 228, 150));
      lcd->fillCircle(cx + 4, cy - 3, 7, bgCol);
    }
  } else if (code <= 2) {
    if (isDay) lcd->fillCircle(cx + 6, cy - 6, 6, GOLD);
    lcd->fillCircle(cx - 6, cy + 3, 5, rgb565(225, 234, 246));
    lcd->fillCircle(cx + 1, cy - 1, 7, rgb565(235, 242, 252));
    lcd->fillCircle(cx + 7, cy + 3, 5, rgb565(225, 234, 246));
    lcd->fillRect(cx - 6, cy + 2, 14, 6, rgb565(225, 234, 246));
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    lcd->fillCircle(cx - 5, cy - 1, 5, rgb565(190, 204, 222));
    lcd->fillCircle(cx + 1, cy - 4, 6, rgb565(205, 218, 234));
    lcd->fillCircle(cx + 6, cy - 1, 5, rgb565(190, 204, 222));
    lcd->fillRect(cx - 5, cy - 1, 12, 5, rgb565(190, 204, 222));
    lcd->fillRect(cx - 5, cy + 6, 2, 5, ACCENT);
    lcd->fillRect(cx, cy + 7, 2, 5, ACCENT);
    lcd->fillRect(cx + 5, cy + 6, 2, 5, ACCENT);
  } else {
    lcd->fillCircle(cx - 5, cy + 2, 5, rgb565(195, 208, 225));
    lcd->fillCircle(cx + 1, cy - 2, 7, rgb565(215, 225, 240));
    lcd->fillCircle(cx + 7, cy + 2, 5, rgb565(195, 208, 225));
    lcd->fillRect(cx - 5, cy + 1, 13, 6, rgb565(195, 208, 225));
  }
}

void drawDroplet(int16_t cx, int16_t cy, int16_t scale) {
  const uint16_t outer = rgb565(35, 175, 245);
  const uint16_t body = ACCENT;
  const uint16_t hi = rgb565(215, 248, 255);
  if (scale <= 1) {
    lcd->fillCircle(cx, cy + 3, 5, outer);
    lcd->fillCircle(cx, cy - 1, 3, body);
    lcd->fillRect(cx - 1, cy - 6, 2, 4, body);
    lcd->fillCircle(cx - 2, cy + 2, 1, hi);
    return;
  }
  lcd->fillCircle(cx, cy + 6, 10, outer);
  lcd->fillCircle(cx, cy + 5, 8, body);
  lcd->fillCircle(cx, cy - 1, 6, body);
  lcd->fillCircle(cx, cy - 6, 4, body);
  lcd->fillCircle(cx, cy - 10, 2, body);
  lcd->fillRect(cx - 1, cy - 13, 2, 3, body);
  // Crisp glass highlight
  lcd->fillCircle(cx - 3, cy + 5, 2, hi);
  lcd->fillCircle(cx - 2, cy + 1, 1, hi);
}

// Glass thermometer with vivid red liquid inside, specular bulb shine, and tick marks.
void drawRedThermometer(int16_t cx, int16_t cy, float tempC, uint16_t cavityBg, bool mini = false) {
  const uint16_t glass = rgb565(205, 218, 236);
  const uint16_t tickCol = rgb565(115, 132, 158);
  const uint16_t red = rgb565(238, 42, 54);
  const uint16_t redDark = rgb565(175, 24, 34);
  const float norm = constrain((tempC + 10.0f) / 45.0f, 0.18f, 0.96f);

  if (mini) {
    lcd->fillCircle(cx, cy - 7, 3, glass);
    lcd->fillRect(cx - 3, cy - 7, 6, 13, glass);
    lcd->fillCircle(cx, cy + 7, 5, glass);
    lcd->fillRect(cx - 1, cy - 6, 2, 11, cavityBg);
    const int16_t fillH = static_cast<int16_t>(norm * 10.0f + 0.5f);
    lcd->fillRect(cx - 1, cy + 4 - fillH, 2, fillH + 2, red);
    lcd->fillCircle(cx, cy + 7, 3, red);
    lcd->fillCircle(cx - 1, cy + 6, 1, CORAL_HI);
    return;
  }

  // Outer silver-white glass body
  lcd->fillCircle(cx, cy - 22, 6, glass);
  lcd->fillRect(cx - 6, cy - 22, 12, 33, glass);
  lcd->fillCircle(cx, cy + 15, 11, glass);

  // Inner dark glass channel
  lcd->fillCircle(cx, cy - 21, 3, cavityBg);
  lcd->fillRect(cx - 3, cy - 21, 6, 30, cavityBg);

  // Subtle graduation tick marks on right edge
  lcd->fillRect(cx + 7, cy - 16, 4, 2, tickCol);
  lcd->fillRect(cx + 7, cy - 8, 3, 2, tickCol);
  lcd->fillRect(cx + 7, cy, 4, 2, tickCol);

  // Vivid red liquid column + shaded glossy red bulb
  const int16_t fillH = static_cast<int16_t>(norm * 28.0f + 0.5f);
  lcd->fillRect(cx - 2, cy + 9 - fillH, 4, fillH + 4, red);
  lcd->fillCircle(cx, cy + 9 - fillH, 2, red);
  lcd->fillCircle(cx, cy + 15, 8, redDark);
  lcd->fillCircle(cx - 1, cy + 14, 7, red);
  // Bright glossy reflection on the red bulb
  lcd->fillCircle(cx - 3, cy + 12, 2, CORAL_HI);
}

void drawArrow(int16_t cx, int16_t cy, bool up, uint16_t color) {
  lcd->fillRect(cx - 1, cy - 5, 3, 10, color);
  if (up) {
    lcd->fillRect(cx - 2, cy - 4, 5, 2, color);
    lcd->fillRect(cx - 4, cy - 2, 9, 2, color);
  } else {
    lcd->fillRect(cx - 4, cy + 1, 9, 2, color);
    lcd->fillRect(cx - 2, cy + 3, 5, 2, color);
  }
}

void drawTempRangeCard(int16_t x, int16_t y, int16_t w, int16_t h, const WeatherData &wx, bool fahrenheit) {
  drawCard(x, y, w, h, 12);
  if (wx.hourlyCount == 0) return;

  float tMin = wx.hourlyTempC[0], tMax = wx.hourlyTempC[0];
  for (uint8_t i = 1; i < wx.hourlyCount; i++) {
    if (wx.hourlyTempC[i] < tMin) tMin = wx.hourlyTempC[i];
    if (wx.hourlyTempC[i] > tMax) tMax = wx.hourlyTempC[i];
  }
  const float lo = fahrenheit ? (tMin * 1.8f + 32.0f) : tMin;
  const float hi = fahrenheit ? (tMax * 1.8f + 32.0f) : tMax;
  char loBuf[10], hiBuf[10];
  snprintf(loBuf, sizeof(loBuf), "%d°", static_cast<int>(lo + (lo >= 0 ? 0.5f : -0.5f)));
  snprintf(hiBuf, sizeof(hiBuf), "%d°", static_cast<int>(hi + (hi >= 0 ? 0.5f : -0.5f)));

  // Top row: high (coral up-arrow)
  drawArrow(x + 20, y + 17, true, CORAL);
  lcd->drawText(FONT_S, x + 32, y + 8, w - 38, ALIGN_LEFT, hiBuf, FG, CARD_BG);
  // Bottom row: low (cyan down-arrow)
  drawArrow(x + 20, y + 40, false, ACCENT);
  lcd->drawText(FONT_S, x + 32, y + 31, w - 38, ALIGN_LEFT, loBuf, DIM, CARD_BG);
}

void drawPageDots(Frame current, const Settings &cfg, bool timeValid, const WeatherData &wx) {
  uint8_t activeIds[4];
  uint8_t count = 0;
  for (uint8_t i = 0; i < static_cast<uint8_t>(Frame::Count); i++) {
    if (frameDurationMs(static_cast<Frame>(i), cfg, timeValid, wx) > 0) activeIds[count++] = i;
  }
  if (count <= 1) return;

  // Modern iOS-style pill indicator for active page + muted dots for others
  const int16_t activeW = 16;
  const int16_t dotW = 5;
  const int16_t gap = 7;
  const int16_t totalW = activeW + (count - 1) * dotW + (count - 1) * gap;
  int16_t x = (Lcd::W - totalW) / 2;
  for (uint8_t i = 0; i < count; i++) {
    const bool isCur = (activeIds[i] == static_cast<uint8_t>(current));
    if (isCur) {
      fillRoundRect(x, 228, activeW, 5, 2, ACCENT);
      x += activeW + gap;
    } else {
      fillRoundRect(x, 228, dotW, 5, 2, CARD_BORDER);
      x += dotW + gap;
    }
  }
}

void drawThickLine(float x0, float y0, float x1, float y1, int16_t r, uint16_t color) {
  const float dx = x1 - x0;
  const float dy = y1 - y0;
  const float len = sqrtf(dx * dx + dy * dy);
  const int steps = static_cast<int>(len) + 1;
  for (int i = 0; i <= steps; i++) {
    const float t = steps ? static_cast<float>(i) / steps : 0.0f;
    const int16_t px = static_cast<int16_t>(x0 + dx * t + 0.5f);
    const int16_t py = static_cast<int16_t>(y0 + dy * t + 0.5f);
    if (r <= 0) lcd->fillRect(px, py, 1, 1, color);
    else lcd->fillCircle(px, py, r, color);
  }
}

void drawClockHand(int16_t cx, int16_t cy, float angleDeg, float len, float tail, int16_t r, uint16_t color) {
  const float rad = angleDeg * 0.0174532925f;
  const float sx = sinf(rad);
  const float cyDir = -cosf(rad);
  drawThickLine(cx - sx * tail, cy - cyDir * tail, cx + sx * len, cy + cyDir * len, r, color);
}

void drawAnalogClockFrame(bool timeValid, bool wifiUp) {
  constexpr int16_t CX = 120;
  constexpr int16_t CY = 112;
  constexpr int16_t R = 98;
  constexpr uint16_t DIAL_BG = rgb565(12, 16, 24);
  constexpr uint16_t BEZEL = rgb565(72, 88, 118);

  int hour = 10, min = 10, sec = 0, mday = 0;
  if (timeValid) {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    hour = t.tm_hour % 12;
    min = t.tm_min;
    sec = t.tm_sec;
    mday = t.tm_mday;
  }

  if (dirty) {
    lcd->fillCircle(CX, CY, R, DIAL_BG);
    const ArcSpan bezelSpan = {0.0f, 360.0f, BEZEL};
    lcd->drawRing(static_cast<float>(CX), static_cast<float>(CY), static_cast<float>(R), 2.5f, &bezelSpan, 1, BG);
    // 12 hour markers
    for (int i = 0; i < 12; i++) {
      const float rad = (i * 30.0f) * 0.0174532925f;
      const float sx = sinf(rad);
      const float cyDir = -cosf(rad);
      const bool major = (i % 3) == 0;
      const float rOuter = R - 7.0f;
      const float rInner = major ? (R - 19.0f) : (R - 13.0f);
      drawThickLine(CX + sx * rInner, CY + cyDir * rInner, CX + sx * rOuter, CY + cyDir * rOuter, major ? 2 : 1,
                    major ? GOLD : DIM);
    }
  }

  if (dirty || sec != lastAnalogSec || min != lastAnalogMin || hour != lastAnalogHour || timeValid != lastTimeValid) {
    // Erase previous hands cleanly
    if (!dirty && lastAnalogSec >= 0) {
      const float oldH = (lastAnalogHour + lastAnalogMin / 60.0f) * 30.0f;
      const float oldM = (lastAnalogMin + lastAnalogSec / 60.0f) * 6.0f;
      const float oldS = lastAnalogSec * 6.0f;
      drawClockHand(CX, CY, oldH, 48.0f, 8.0f, 3, DIAL_BG);
      drawClockHand(CX, CY, oldM, 70.0f, 10.0f, 2, DIAL_BG);
      drawClockHand(CX, CY, oldS, 76.0f, 16.0f, 1, DIAL_BG);
    }

    lastTimeValid = timeValid;
    lastAnalogHour = hour;
    lastAnalogMin = min;
    lastAnalogSec = sec;

    // Classic date window at 6 o'clock inside the dial
    if (timeValid) {
      drawCard(CX - 18, CY + 34, 36, 22, 6, CARD_BG, CARD_BORDER);
      char dBuf[6];
      snprintf(dBuf, sizeof(dBuf), "%d", mday);
      lcd->drawText(FONT_XS, CX - 15, CY + 37, 30, ALIGN_CENTER, dBuf, FG, CARD_BG);
    }

    // Draw new hands: hour (gold), minute (white), second (coral red)
    const float hDeg = (hour + min / 60.0f) * 30.0f;
    const float mDeg = (min + sec / 60.0f) * 6.0f;
    const float sDeg = sec * 6.0f;
    drawClockHand(CX, CY, hDeg, 48.0f, 8.0f, 3, timeValid ? GOLD : DIM);
    drawClockHand(CX, CY, mDeg, 70.0f, 10.0f, 2, timeValid ? FG : DIM);
    if (timeValid) drawClockHand(CX, CY, sDeg, 76.0f, 16.0f, 1, CORAL);

    // Layered center hub
    lcd->fillCircle(CX, CY, 6, FG);
    lcd->fillCircle(CX, CY, 3, CORAL);
  }

  if (dirty || wifiUp != lastWifiUp) {
    lastWifiUp = wifiUp;
    lcd->fillCircle(226, 14, 5, wifiUp ? BG : WARN);
  }
}

void drawTimeFrame(bool timeValid, bool wifiUp, const WeatherData &wx, const Settings &cfg) {
  if (cfg.analogClock != lastAnalogClock) {
    lastAnalogClock = cfg.analogClock;
    dirty = true;
    resetCache();
    lcd->fillScreen(BG);
  }
  if (cfg.analogClock) {
    drawAnalogClockFrame(timeValid, wifiUp);
    return;
  }

  char hh[4], mm[4], dateHdr[48];
  int sec = 0;
  if (timeValid) {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(hh, sizeof(hh), "%02d", t.tm_hour);
    snprintf(mm, sizeof(mm), "%02d", t.tm_min);
    sec = t.tm_sec;

    char weekday[20], month[20];
    const uint8_t wday = t.tm_wday % 7;
    const uint8_t mon = t.tm_mon % 12;
    if (lang == Lang::En) {
      memcpy_P(weekday, WEEKDAYS_EN + 3 * wday, 3);
      weekday[3] = '\0';
      memcpy_P(month, MONTHS_EN + 3 * mon, 3);
      month[3] = '\0';
    } else if (lang == Lang::Sv) {
      strcpy_P(weekday, reinterpret_cast<PGM_P>(pgm_read_ptr(&WEEKDAYS_SV[wday])));
      memcpy_P(month, MONTHS_SV + 3 * mon, 3);
      month[3] = '\0';
    } else {
      strcpy_P(weekday, reinterpret_cast<PGM_P>(pgm_read_ptr(&WEEKDAYS_AR[wday])));
      strcpy_P(month, reinterpret_cast<PGM_P>(pgm_read_ptr(&MONTHS_AR[mon])));
    }
    snprintf(dateHdr, sizeof(dateHdr), "%s · %d %s", weekday, t.tm_mday, month);
  } else {
    strlcpy(hh, "--", sizeof(hh));
    strlcpy(mm, "--", sizeof(mm));
    dateHdr[0] = '\0';
  }

  char hm[8];
  snprintf(hm, sizeof(hm), "%s:%s", hh, mm);

  const int16_t wH = lcd->textWidth(FONT_L, hh);
  const int16_t wM = lcd->textWidth(FONT_L, mm);
  const int16_t colonGap = 18;
  const int16_t startX = (Lcd::W - (wH + colonGap + wM)) / 2;
  const int16_t colonX = startX + wH + colonGap / 2;

  if (dirty || strcmp(hm, lastHm) || timeValid != lastTimeValid) {
    strlcpy(lastHm, hm, sizeof(lastHm));
    lastTimeValid = timeValid;

    // Top rounded date pill
    drawCard(26, 16, Lcd::W - 52, 34, 17, CARD_BG, CARD_BORDER);
    if (timeValid) {
      lcd->fillCircle(42, 33, 3, CORAL);
      lcd->fillCircle(Lcd::W - 43, 33, 3, ACCENT);
      lcd->drawText(FONT_S, 48, 23, Lcd::W - 96, ALIGN_CENTER, dateHdr, FG, CARD_BG);
    } else {
      char status[32];
      i18n::copy(lang, wifiUp ? Msg::SyncingTime : Msg::ConnectingWifi, status, sizeof(status));
      lcd->drawText(FONT_S, 32, 23, Lcd::W - 64, ALIGN_CENTER, status, WARN, CARD_BG);
    }

    // Two-tone Hero Clock centered cleanly between date pill and weather pill
    lcd->fillRect(0, 68, Lcd::W, 76, BG);
    lcd->drawText(FONT_L, startX, 74, wH + 2, ALIGN_LEFT, hh, timeValid ? GOLD : DIM, BG);
    lcd->drawText(FONT_L, startX + wH + colonGap, 74, wM + 2, ALIGN_LEFT, mm, timeValid ? ACCENT : DIM, BG);
  }

  // Smooth pulsing circular colon (aligned with digit mid-height)
  if (dirty || sec != lastMinute) {
    lastMinute = sec;
    const uint16_t dotCol = !timeValid ? DIM : ((sec & 1) ? FG : rgb565(48, 66, 95));
    lcd->fillCircle(colonX, 86, 4, dotCol);
    lcd->fillCircle(colonX, 106, 4, dotCol);
  }

  // Bottom quick-glance weather card (makes the clock lively & informative)
  const bool showMiniWx = cfg.weatherEnabled && wx.valid;
  if (dirty || showMiniWx != lastWxValid || wx.code != lastWxCode || wx.humidity != lastWxHum) {
    lastWxValid = showMiniWx;
    lastWxCode = wx.code;
    lastWxHum = wx.humidity;
    if (showMiniWx) {
      drawCard(14, 162, Lcd::W - 28, 52, 14);
      drawMiniWeatherIcon(38, 188, wx.code, wx.isDay, CARD_BG);

      // Mini red thermometer + temp
      const float tVal = cfg.weatherFahrenheit ? (wx.tempC * 1.8f + 32.0f) : wx.tempC;
      char tBuf[10];
      snprintf(tBuf, sizeof(tBuf), "%d°", static_cast<int>(tVal + (tVal >= 0 ? 0.5f : -0.5f)));
      drawRedThermometer(70, 188, wx.tempC, CARD_BG, true);
      lcd->drawText(FONT_M, 80, 174, 52, ALIGN_LEFT, tBuf, FG, CARD_BG);

      // Subtle vertical divider
      lcd->fillRect(136, 172, 1, 32, CARD_BORDER);

      // Mini cyan droplet + humidity
      if (wx.humidity >= 0) {
        drawDroplet(153, 188, 1);
        char hBuf[8];
        snprintf(hBuf, sizeof(hBuf), "%d%%", constrain(wx.humidity, 0, 100));
        lcd->drawText(FONT_P, 164, 179, 54, ALIGN_LEFT, hBuf, ACCENT, CARD_BG);
      }
    } else {
      lcd->fillRect(14, 162, Lcd::W - 28, 52, BG);
    }
  }

  if (dirty || wifiUp != lastWifiUp) {
    lastWifiUp = wifiUp;
    lcd->fillCircle(226, 14, 5, wifiUp ? BG : WARN);
  }
}

void drawWeatherFrame(const WeatherData &wx, bool fahrenheit, const char *city) {
  char wxTemp[16];
  const float tVal = fahrenheit ? (wx.tempC * 1.8f + 32.0f) : wx.tempC;
  const int tInt = static_cast<int>(tVal >= 0 ? tVal + 0.5f : tVal - 0.5f);
  snprintf(wxTemp, sizeof(wxTemp), "%d°%c", tInt, fahrenheit ? 'F' : 'C');

  if (dirty || wx.code != lastWxCode || wx.isDay != lastWxDay) {
    lastWxCode = wx.code;
    lastWxDay = wx.isDay;
    drawBigWeatherIcon(Lcd::W / 2, 34, wx.code, wx.isDay);
  }
  char cond[48], desc[80];
  i18n::copy(lang, weather::conditionMsg(wx.code), cond, sizeof(cond));
  if (city && city[0]) snprintf(desc, sizeof(desc), "%s · %s", city, cond);
  else strlcpy(desc, cond, sizeof(desc));
  if (dirty || strcmp(desc, lastWxDesc)) {
    strlcpy(lastWxDesc, desc, sizeof(lastWxDesc));
    lcd->drawText(FONT_S, MARGIN, 68, INNER_W, ALIGN_CENTER, desc, DIM, BG);
  }
  if (dirty || strcmp(wxTemp, lastWxTemp)) {
    strlcpy(lastWxTemp, wxTemp, sizeof(lastWxTemp));
    lcd->fillRect(0, 90, Lcd::W, 66, BG);
    const int16_t tw = lcd->textWidth(FONT_L, wxTemp);
    const int16_t thermW = 32;
    const int16_t startX = (Lcd::W - (thermW + tw)) / 2;
    drawRedThermometer(startX + 12, 124, wx.tempC, BG, false);
    lcd->drawText(FONT_L, startX + thermW, 94, tw + 2, ALIGN_LEFT, wxTemp, FG, BG);
  }
  if (dirty || wx.humidity != lastWxHum) {
    lastWxHum = wx.humidity;
    drawCard(12, 162, 104, 56, 12);
    if (wx.humidity >= 0) {
      drawDroplet(36, 190, 2);
      char humBuf[8];
      snprintf(humBuf, sizeof(humBuf), "%d%%", constrain(wx.humidity, 0, 100));
      lcd->drawText(FONT_P, 50, 180, 58, ALIGN_CENTER, humBuf, ACCENT, CARD_BG);
    }
  }
  if (dirty || wx.hourlyCount != lastHourlyCount) {
    lastHourlyCount = wx.hourlyCount;
    drawTempRangeCard(124, 162, 104, 56, wx, fahrenheit);
  }
}

void drawCalendarFrame() {
  const time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  const int minOfDay = t.tm_hour * 60 + t.tm_min;
  if (!dirty && t.tm_mday == lastDay && minOfDay == lastMinute) return;
  lastDay = t.tm_mday;
  lastMinute = minOfDay;

  char weekday[20], month[20], header[48], dayStr[8];
  const uint8_t wday = t.tm_wday % 7;
  const uint8_t mon = t.tm_mon % 12;
  if (lang == Lang::En) {
    memcpy_P(weekday, WEEKDAYS_EN + 3 * wday, 3);
    weekday[3] = '\0';
    memcpy_P(month, MONTHS_EN + 3 * mon, 3);
    month[3] = '\0';
  } else if (lang == Lang::Sv) {
    strcpy_P(weekday, reinterpret_cast<PGM_P>(pgm_read_ptr(&WEEKDAYS_SV[wday])));
    memcpy_P(month, MONTHS_SV + 3 * mon, 3);
    month[3] = '\0';
  } else {
    strcpy_P(weekday, reinterpret_cast<PGM_P>(pgm_read_ptr(&WEEKDAYS_AR[wday])));
    strcpy_P(month, reinterpret_cast<PGM_P>(pgm_read_ptr(&MONTHS_AR[mon])));
  }
  snprintf(header, sizeof(header), "%s · %s", weekday, month);
  snprintf(dayStr, sizeof(dayStr), "%d", t.tm_mday);

  // Modern rounded calendar card with subtle border + top binder rings
  drawCard(22, 16, 196, 176, 16, CARD_BG, CARD_BORDER);
  fillRoundRectTop(23, 17, 194, 44, 15, CORAL);
  // Subtle binder eyelets
  lcd->fillCircle(36, 25, 3, rgb565(135, 25, 35));
  lcd->fillCircle(36, 25, 1, FG);
  lcd->fillCircle(204, 25, 3, rgb565(135, 25, 35));
  lcd->fillCircle(204, 25, 1, FG);

  lcd->drawText(FONT_M, 28, 27, 184, ALIGN_CENTER, header, FG, CORAL);
  lcd->drawText(FONT_L, 26, 98, 188, ALIGN_CENTER, dayStr, FG, CARD_BG);

  // Day progress pill with sun/moon indicators
  lcd->fillCircle(26, 208, 4, GOLD);
  const int16_t fillW = static_cast<int16_t>(static_cast<long>(minOfDay) * 164 / 1440);
  lcd->drawBar(38, 204, 164, 8, fillW, ACCENT, TRACK_BG, BG);
  lcd->fillCircle(214, 208, 4, INDIGO);
}

void drawMessageFrame(const Settings &cfg) {
  const char *title = hasLiveMessage() ? liveTitle : cfg.msgTitle.c_str();
  const char *body = hasLiveMessage() ? liveBody : cfg.msgBody.c_str();
  if (!dirty && strcmp(title, lastMsgTitle) == 0 && strcmp(body, lastMsgBody) == 0) return;
  strlcpy(lastMsgTitle, title, sizeof(lastMsgTitle));
  strlcpy(lastMsgBody, body, sizeof(lastMsgBody));

  drawCard(14, 14, Lcd::W - 28, 202, 16, CARD_BG, INDIGO);
  fillRoundRectTop(15, 15, Lcd::W - 30, 42, 15, INDIGO);

  // Crisp notification bell symbol
  lcd->fillCircle(35, 34, 7, FG);
  lcd->fillRect(28, 35, 15, 5, FG);
  lcd->fillRect(26, 40, 19, 2, FG);
  lcd->fillCircle(35, 43, 2, GOLD);

  lcd->drawText(FONT_M, 50, 23, Lcd::W - 72, ALIGN_LEFT, title[0] ? title : "SmartClock", FG, INDIGO);

  // Word-wrap into up to 4 lines of FONT_M, then vertically center in the card body
  const int16_t boxW = Lcd::W - 48;
  char lines[4][128];
  int lineCount = 0;
  const char *p = body;
  for (; lineCount < 4 && *p; lineCount++) {
    char row[128];
    size_t bestLen = 0;
    size_t curLen = 0;
    for (size_t i = 0; p[i] && i + 1 < sizeof(row); i++) {
      row[i] = p[i];
      row[i + 1] = '\0';
      if ((static_cast<uint8_t>(p[i + 1]) & 0xC0) == 0x80) continue;
      if (lcd->textWidth(FONT_M, row) > boxW) break;
      curLen = i + 1;
      if (p[i] == ' ' || p[i + 1] == '\0') bestLen = curLen;
    }
    size_t take = bestLen ? bestLen : curLen;
    if (!take) break;
    memcpy(lines[lineCount], p, take);
    lines[lineCount][take] = '\0';
    while (take > 0 && lines[lineCount][take - 1] == ' ') lines[lineCount][--take] = '\0';
    p += bestLen ? bestLen : curLen;
    while (*p == ' ') p++;
  }
  const int16_t lineStep = 32;
  const int16_t blockH = lineCount > 0 ? (lineCount - 1) * lineStep + Lcd::lineHeight(FONT_M) : 0;
  int16_t y = 57 + (158 - blockH) / 2;
  for (int i = 0; i < lineCount; i++) {
    lcd->drawText(FONT_M, 24, y, boxW, ALIGN_CENTER, lines[i], FG, CARD_BG);
    y += lineStep;
  }
}

void advanceFrame(const Settings &cfg, bool timeValid, const WeatherData &wx) {
  const uint32_t now = millis();
  const uint32_t dur = frameDurationMs(activeFrame, cfg, timeValid, wx);
  if (dur > 0 && now - frameStartMs < dur) return;

  for (uint8_t step = 1; step <= static_cast<uint8_t>(Frame::Count); step++) {
    Frame cand = static_cast<Frame>((static_cast<uint8_t>(activeFrame) + step) % static_cast<uint8_t>(Frame::Count));
    if (frameDurationMs(cand, cfg, timeValid, wx) > 0) {
      if (cand != activeFrame) {
        activeFrame = cand;
        dirty = true;
        resetCache();
        lcd->fillScreen(BG);
      }
      frameStartMs = now;
      return;
    }
  }
}

}  // namespace

void begin(Lcd &display) {
  lcd = &display;
  frameStartMs = millis();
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

void setLiveMessage(const char *title, const char *body, uint32_t ttlSec) {
  strlcpy(liveTitle, title ? title : "", sizeof(liveTitle));
  strlcpy(liveBody, body ? body : "", sizeof(liveBody));
  liveSetMs = millis();
  liveTtlMs = ttlSec ? ttlSec * 1000UL : 0;
  if (liveBody[0]) {
    activeFrame = Frame::Message;
    frameStartMs = liveSetMs;
  } else {
    activeFrame = Frame::Time;
    frameStartMs = liveSetMs;
  }
  dirty = true;
  resetCache();
  if (lcd) lcd->fillScreen(BG);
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

void draw(bool timeValid, bool wifiUp, const WeatherData &wx, const Settings &cfg) {
  if (messageActive) return;
  advanceFrame(cfg, timeValid, wx);

  switch (activeFrame) {
    case Frame::Time: drawTimeFrame(timeValid, wifiUp, wx, cfg); break;
    case Frame::Weather: drawWeatherFrame(wx, cfg.weatherFahrenheit, cfg.weatherCity.c_str()); break;
    case Frame::Calendar: drawCalendarFrame(); break;
    case Frame::Message: drawMessageFrame(cfg); break;
    default: break;
  }
  if (dirty) {
    drawPageDots(activeFrame, cfg, timeValid, wx);
    dirty = false;
  }
}

}  // namespace ui
