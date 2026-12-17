#pragma once
#include <Arduino.h>

#include "settings.h"

#define I18N_ID(id, en, ko) id,
#define I18N_STRINGS(id, en, ko) \
  const char id##_en[] PROGMEM = en; \
  const char id##_ko[] PROGMEM = ko;
#define I18N_ROW(id, en, ko) {id##_en, id##_ko},

static_assert(LANG_COUNT == 2, "every I18N list carries one column per language");

#define SCREEN_TEXT(X)                                                    \
  X(SyncingTime, "Syncing time", "시간 동기화 중")                         \
  X(ConnectingWifi, "Connecting Wi-Fi", "Wi-Fi 연결 중")                   \
  X(WifiLost, "Wi-Fi offline", "Wi-Fi 연결 끊김")                          \
  X(SetupMode, "Setup mode", "설정 모드")                                 \
  X(Password, "Password", "비밀번호")                                     \
  X(OpenAddress, "Open  http://192.168.4.1", "접속 주소  http://192.168.4.1") \
  X(AdminLogin, "Admin  admin / %s", "관리자  admin / %s")                \
  X(Updating, "Updating", "업데이트 중")                                  \
  X(Done, "Done", "완료")                                                 \
  X(Restarting, "Restarting", "재시작")                                   \
  X(Error, "Error", "오류")

enum class Msg : uint8_t { SCREEN_TEXT(I18N_ID) Count };

namespace i18n {

inline PGM_P pick(const char *const table[][LANG_COUNT], uint8_t id, Lang lang) {
  return reinterpret_cast<PGM_P>(pgm_read_ptr(&table[id][static_cast<uint8_t>(lang)]));
}

PGM_P text(Lang lang, Msg id);
void copy(Lang lang, Msg id, char *out, size_t n);

}  // namespace i18n
