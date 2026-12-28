#pragma once
#include <Arduino.h>

#include "settings.h"

#define I18N_ID(id, en, sv, ar) id,
#define I18N_STRINGS(id, en, sv, ar) \
  const char id##_en[] PROGMEM = en; \
  const char id##_sv[] PROGMEM = sv; \
  const char id##_ar[] PROGMEM = ar;
#define I18N_ROW(id, en, sv, ar) {id##_en, id##_sv, id##_ar},

static_assert(LANG_COUNT == 3, "every I18N list carries one column per language");

#define SCREEN_TEXT(X)                                                                           \
  X(SyncingTime, "Syncing time", "Synkar tid", "مزامنة الوقت")                                  \
  X(ConnectingWifi, "Connecting Wi-Fi", "Ansluter Wi-Fi", "جاري الاتصال")                        \
  X(WifiLost, "Wi-Fi offline", "Wi-Fi frånkopplat", "لا يوجد اتصال")                             \
  X(SetupMode, "Setup mode", "Inställningsläge", "وضع الإعداد")                                  \
  X(Password, "Password", "Lösenord", "كلمة المرور")                                             \
  X(OpenAddress, "Open  http://192.168.4.1", "Öppna  http://192.168.4.1", "افتح 192.168.4.1")    \
  X(AdminLogin, "Admin  admin / %s", "Admin  admin / %s", "المسؤول admin / %s")                  \
  X(Updating, "Updating", "Uppdaterar", "جاري التحديث")                                          \
  X(Done, "Done", "Klar", "تم")                                                                  \
  X(Restarting, "Restarting", "Startar om", "إعادة التشغيل")                                     \
  X(Error, "Error", "Fel", "خطأ")                                                                \
  X(WmoClear, "Clear", "Klart", "صحو")                                                           \
  X(WmoPartlyCloudy, "Partly cloudy", "Halvklart", "غائم جزئيا")                                 \
  X(WmoCloudy, "Cloudy", "Molnigt", "غائم")                                                      \
  X(WmoFog, "Fog", "Dimma", "ضباب")                                                              \
  X(WmoDrizzle, "Drizzle", "Duggregn", "رذاذ")                                                   \
  X(WmoRain, "Rain", "Regn", "ممطر")                                                             \
  X(WmoSnow, "Snow", "Snö", "ثلوج")                                                              \
  X(WmoThunder, "Thunderstorm", "Åska", "عاصفة رعدية")

enum class Msg : uint8_t { SCREEN_TEXT(I18N_ID) Count };

namespace i18n {

inline PGM_P pick(const char *const table[][LANG_COUNT], uint8_t id, Lang lang) {
  return reinterpret_cast<PGM_P>(pgm_read_ptr(&table[id][static_cast<uint8_t>(lang)]));
}

PGM_P text(Lang lang, Msg id);
void copy(Lang lang, Msg id, char *out, size_t n);

}  // namespace i18n
