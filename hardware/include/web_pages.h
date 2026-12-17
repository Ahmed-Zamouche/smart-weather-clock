#pragma once
#include <Arduino.h>
#include <time.h>

#include "i18n.h"
#include "settings.h"

#define WEB_TEXT(X)                                                                                                  \
  X(Back, "Back", "돌아가기")                                                                                         \
  X(Firmware, "Firmware", "펌웨어")                                                                                   \
  X(Time, "Time", "시각")                                                                                             \
  X(FreeHeap, "Free heap", "남은 메모리 (heap)")                                                                       \
  X(NotSynced, "not synced", "동기화 안 됨")                                                                          \
  X(LangHelp, "Language of this page and the clock screen.", "이 설정 페이지와 시계 화면에 쓰는 언어입니다.")            \
  X(DisplayLegend, "Clock", "시계")                                                                                   \
  X(TzLabel, "POSIX time zone", "POSIX 시간대")                                                                       \
  X(TzHelp, "POSIX time zone, e.g. KST-9, UTC0, or EST5EDT,M3.2.0,M11.1.0.", "POSIX 시간대 예: KST-9, UTC0, EST5EDT,M3.2.0,M11.1.0.") \
  X(BrightLabel, "Brightness (0-100)", "밝기 (0~100)")                                                                \
  X(BrightHelp, "Backlight level in percent. 0 turns the backlight off.", "백라이트 밝기(%)입니다. 0이면 백라이트가 꺼집니다.") \
  X(AdminLegend, "Admin password (also OTA password)", "관리자 비밀번호 (OTA 비밀번호 겸용)")                            \
  X(NewPassLabel, "New password (8+ chars, empty = keep)", "새 비밀번호 (8자 이상, 비우면 유지)")                        \
  X(NewPassHelp, "Password for this page (user name admin) and for network firmware updates.", "이 페이지(사용자 이름 admin)와 네트워크 펌웨어 업데이트에 쓰는 비밀번호입니다.") \
  X(RepeatLabel, "Repeat", "다시 입력")                                                                               \
  X(Save, "Save", "저장")                                                                                             \
  X(Maintenance, "Maintenance", "유지 관리")                                                                          \
  X(FirmwareUpdate, "Firmware update", "펌웨어 업데이트")                                                             \
  X(Reboot, "Reboot", "재시작")                                                                                       \
  X(WifiReset, "Forget Wi-Fi and open setup portal", "Wi-Fi 정보 지우고 설정 포털 열기")                                \
  X(FactoryReset, "Factory reset (Wi-Fi + all settings)", "공장 초기화 (Wi-Fi + 모든 설정)")                            \
  X(ErrTz, "Invalid time zone. ", "시간대 형식이 올바르지 않습니다. ")                                                  \
  X(ErrBrightness, "Brightness must be 0-100. ", "밝기는 0~100이어야 합니다. ")                                         \
  X(ErrLang, "Unknown language. ", "알 수 없는 언어입니다. ")                                                           \
  X(ErrPassMismatch, "Passwords do not match. ", "비밀번호가 서로 다릅니다. ")                                          \
  X(ErrPassShort, "Password too short. ", "비밀번호가 너무 짧습니다. ")                                                 \
  X(ErrFlash, "Saving to flash failed.", "플래시에 저장하지 못했습니다.")                                               \
  X(SavedRestart, "Saved. Restarting to apply the new password.", "저장했습니다. 새 비밀번호를 적용하려고 재시작합니다.") \
  X(BadToken, "Invalid form token. Reload the page.", "폼 토큰이 올바르지 않습니다. 페이지를 새로 고치세요.")            \
  X(BadUploadToken, "Invalid form token. Reload the update page.", "폼 토큰이 올바르지 않습니다. 업데이트 페이지를 새로 고치세요.") \
  X(Restarting, "Restarting.", "재시작합니다.")                                                                       \
  X(WifiForgotten, "Wi-Fi forgotten. The setup portal opens after restart; its details are shown on the clock.", "Wi-Fi 정보를 지웠습니다. 재시작하면 설정 포털이 열리고 접속 정보는 시계 화면에 나옵니다.") \
  X(FactoryResetDone, "Factory reset. New passwords are shown on the clock after restart.", "공장 초기화합니다. 재시작하면 새 비밀번호가 시계 화면에 나옵니다.") \
  X(Current, "Current: ", "현재 버전: ")                                                                              \
  X(UpdateHelp, "Choose a firmware .bin built for this clock. Settings are kept.", "이 시계용으로 빌드한 펌웨어 .bin 파일을 고르세요. 설정은 유지됩니다.") \
  X(UploadFlash, "Upload and flash", "올려서 설치")                                                                   \
  X(UpdateFailed, "Update failed: ", "업데이트 실패: ")                                                               \
  X(UpdateDone, "Update complete. Restarting.", "업데이트를 마쳤습니다. 재시작합니다.")                                \
  X(PortalTitle, "SmartClock setup", "SmartClock 설정")                                                               \
  X(Network, "Network", "네트워크")                                                                                   \
  X(NetworkHelp, "The 2.4 GHz Wi-Fi network the clock joins. Type the name below if it is hidden.", "시계가 연결할 2.4 GHz Wi-Fi 네트워크입니다. 숨긴 네트워크면 아래에 이름을 직접 입력하세요.") \
  X(TypeBelow, "(type below)", "(아래에 직접 입력)")                                                                  \
  X(OrSsid, "or SSID", "또는 SSID 직접 입력")                                                                         \
  X(OrSsidHelp, "A typed name wins over the list.", "직접 입력한 이름이 위 목록보다 우선합니다.")                      \
  X(WifiPass, "Wi-Fi password", "Wi-Fi 비밀번호")                                                                     \
  X(WifiPassHelp, "8-63 characters. Leave empty for an open network.", "8~63자입니다. 비밀번호 없는 네트워크면 비워 두세요.") \
  X(PortalAdmin, "New admin password (8+ chars, empty = keep the one shown on the clock)", "새 관리자 비밀번호 (8자 이상, 비우면 시계 화면에 표시된 비밀번호 유지)") \
  X(PortalAdminHelp, "Password for the settings page (user name admin) and for network firmware updates.", "설정 페이지(사용자 이름 admin)와 네트워크 펌웨어 업데이트에 쓰는 비밀번호입니다.") \
  X(SaveConnect, "Save and connect", "저장하고 연결")                                                                 \
  X(Rescan, "Rescan networks", "네트워크 다시 찾기")                                                                  \
  X(ErrSsid, "SSID is required (max 32 chars).", "SSID를 입력하세요 (최대 32자).")                                     \
  X(ErrWifiPass, "Wi-Fi password must be 8-63 chars or empty.", "Wi-Fi 비밀번호는 8~63자이거나 비어 있어야 합니다.")     \
  X(ErrAdminShort, "Admin password must be 8+ chars.", "관리자 비밀번호는 8자 이상이어야 합니다.")                       \
  X(ErrSaveSettings, "Saving settings failed.", "설정을 저장하지 못했습니다.")                                           \
  X(PortalSaved, "Saved. The clock restarts and joins the network.", "저장했습니다. 시계가 재시작한 뒤 네트워크에 연결합니다.")

namespace web {

enum class Txt : uint8_t { WEB_TEXT(I18N_ID) Count };

PGM_P text(Lang lang, Txt id);

class Html {
 public:
  using Sink = void (*)(const String &chunk);
  static constexpr size_t CHUNK = 1024;

  Html(Lang lang, Sink sink);
  Lang lang() const { return lang_; }
  Html &operator+=(const __FlashStringHelper *s);
  Html &operator+=(const char *s);
  Html &operator+=(const String &s);
  Html &operator+=(char c);
  Html &operator+=(int v);
  Html &operator+=(unsigned v);
  Html &operator+=(long v);
  Html &operator+=(unsigned long v);
  Html &operator+=(Txt id);
  void escaped(const char *s);
  void escaped(const String &s) { escaped(s.c_str()); }
  void flush();

 private:
  void spill();
  Lang lang_;
  Sink sink_;
  String buf_;
};

struct DeviceStatus {
  String ssid;
  int32_t rssi;
  String ip;
  time_t now;
  uint32_t freeHeap;
};

struct NetworkList {
  int count;
  String (*ssid)(int i);
  int32_t (*rssi)(int i);
};

void adminPage(Html &out, const Settings &s, const DeviceStatus &dev, const String &csrf);
void portalPage(Html &out, const NetworkList &nets, PGM_P message);
void updatePage(Html &out, const String &csrf);
void messagePage(Html &out, Txt message, bool warn, bool back);
void errorPage(Html &out, PGM_P prefix, const String &detail);

}  // namespace web
