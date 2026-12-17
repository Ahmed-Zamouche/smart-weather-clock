#pragma once
#include <Arduino.h>

#include "settings.h"

#define I18N_ID(id, en, sv) id,
#define I18N_STRINGS(id, en, sv) \
  const char id##_en[] PROGMEM = en; \
  const char id##_sv[] PROGMEM = sv;
#define I18N_ROW(id, en, sv) {id##_en, id##_sv},

static_assert(LANG_COUNT == 2, "every I18N list carries one column per language");

#define SCREEN_TEXT(X)                                                    \
  X(SyncingTime, "Syncing time", "Synkar tid")                            \
  X(ConnectingWifi, "Connecting Wi-Fi", "Ansluter Wi-Fi")                 \
  X(WifiLost, "Wi-Fi offline", "Wi-Fi frånkopplat")                       \
  X(SetupMode, "Setup mode", "Inställningsläge")                          \
  X(Password, "Password", "Lösenord")                                     \
  X(OpenAddress, "Open  http://192.168.4.1", "Öppna  http://192.168.4.1") \
  X(AdminLogin, "Admin  admin / %s", "Admin  admin / %s")                 \
  X(Updating, "Updating", "Uppdaterar")                                   \
  X(Done, "Done", "Klar")                                                 \
  X(Restarting, "Restarting", "Startar om")                               \
  X(Error, "Error", "Fel")                                                \
  X(WmoClear, "Clear", "Klart")                                           \
  X(WmoPartlyCloudy, "Partly cloudy", "Halvklart")                        \
  X(WmoCloudy, "Cloudy", "Molnigt")                                       \
  X(WmoFog, "Fog", "Dimma")                                               \
  X(WmoDrizzle, "Drizzle", "Duggregn")                                    \
  X(WmoRain, "Rain", "Regn")                                              \
  X(WmoSnow, "Snow", "Snö")                                               \
  X(WmoThunder, "Thunderstorm", "Åska")

enum class Msg : uint8_t { SCREEN_TEXT(I18N_ID) Count };

namespace i18n {

inline PGM_P pick(const char *const table[][LANG_COUNT], uint8_t id, Lang lang) {
  return reinterpret_cast<PGM_P>(pgm_read_ptr(&table[id][static_cast<uint8_t>(lang)]));
}

PGM_P text(Lang lang, Msg id);
void copy(Lang lang, Msg id, char *out, size_t n);

}  // namespace i18n
