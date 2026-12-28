#pragma once
#include <Arduino.h>
#include <time.h>

#include "i18n.h"
#include "settings.h"

#define WEB_TEXT(X)                                                                                                  \
  X(Back, "Back", "Tillbaka", "رجوع")                                                                                \
  X(Firmware, "Firmware", "Firmware", "البرنامج الثابت")                                                             \
  X(Time, "Time", "Tid", "الوقت")                                                                                    \
  X(FreeHeap, "Free heap", "Ledigt minne (heap)", "الذاكرة الحرة")                                                   \
  X(NotSynced, "not synced", "ej synkroniserad", "غير متزامن")                                                       \
  X(LangHelp, "Language of this page and the clock screen.", "Språk för denna sida och klockskärmen.", "لغة هذه الصفحة وشاشة الساعة.") \
  X(DisplayLegend, "Clock", "Klocka", "الساعة")                                                                      \
  X(TzLabel, "POSIX time zone", "POSIX-tidszon", "المنطقة الزمنية (POSIX)")                                          \
  X(TzHelp, "POSIX time zone, e.g. CET-1CEST,M3.5.0,M10.5.0/3, UTC0, or EST5EDT,M3.2.0,M11.1.0.", "POSIX-tidszon, t.ex. CET-1CEST,M3.5.0,M10.5.0/3, UTC0 eller KST-9.", "المنطقة الزمنية بصيغة POSIX مثل CET-1CEST,M3.5.0,M10.5.0/3 أو UTC0.") \
  X(BrightLabel, "Brightness (0-100)", "Ljusstyrka (0-100)", "السطوع (0-100)")                                       \
  X(BrightHelp, "Backlight level in percent. 0 turns the backlight off.", "Bakgrundsbelysning i procent. 0 stänger av belysningen.", "مستوى الإضاءة الخلفية بالنسبة المئوية. 0 يطفئ الشاشة.") \
  X(AdminLegend, "Admin password (also OTA password)", "Adminlösenord (även OTA-lösenord)", "كلمة مرور المسؤول (والتحديث الهوائي)") \
  X(NewPassLabel, "New password (8+ chars, empty = keep)", "Nytt lösenord (minst 8 tecken, tomt = behåll)", "كلمة مرور جديدة (8+ أحرف، فارغ = الإبقاء)") \
  X(NewPassHelp, "Password for this page (user name admin) and for network firmware updates.", "Lösenord för denna sida (användarnamn admin) och nätverksuppdateringar.", "كلمة المرور لهذه الصفحة (المستخدم admin) والتحديثات عبر الشبكة.") \
  X(RepeatLabel, "Repeat", "Upprepa", "تأكيد كلمة المرور")                                                           \
  X(Save, "Save", "Spara", "حفظ")                                                                                    \
  X(Maintenance, "Maintenance", "Underhåll", "الصيانة")                                                              \
  X(FirmwareUpdate, "Firmware update", "Firmware-uppdatering", "تحديث البرنامج الثابت")                              \
  X(Reboot, "Reboot", "Starta om", "إعادة التشغيل")                                                                  \
  X(WifiReset, "Forget Wi-Fi and open setup portal", "Glöm Wi-Fi och öppna inställningsportalen", "نسيان Wi-Fi وفتح بوابة الإعداد") \
  X(FactoryReset, "Factory reset (Wi-Fi + all settings)", "Fabriksåterställning (Wi-Fi + alla inställningar)", "إعادة ضبط المصنع (Wi-Fi + جميع الإعدادات)") \
  X(ErrTz, "Invalid time zone. ", "Ogiltig tidszon. ", "منطقة زمنية غير صالحة. ")                                    \
  X(ErrBrightness, "Brightness must be 0-100. ", "Ljusstyrka måste vara 0-100. ", "يجب أن يكون السطوع بين 0 و 100. ") \
  X(ErrLang, "Unknown language. ", "Okänt språk. ", "لغة غير معروفة. ")                                              \
  X(ErrPassMismatch, "Passwords do not match. ", "Lösenorden stämmer inte överens. ", "كلمتا المرور غير متطابقتين. ") \
  X(ErrPassShort, "Password too short. ", "Lösenordet är för kort. ", "كلمة المرور قصيرة جدا. ")                     \
  X(ErrFlash, "Saving to flash failed.", "Kunde inte spara till flash.", "فشل الحفظ في الذاكرة.")                    \
  X(SavedRestart, "Saved. Restarting to apply the new password.", "Sparat. Startar om för att tillämpa det nya lösenordet.", "تم الحفظ. جاري إعادة التشغيل لتطبيق كلمة المرور الجديدة.") \
  X(BadToken, "Invalid form token. Reload the page.", "Ogiltig formulärtoken. Ladda om sidan.", "رمز النموذج غير صالح. أعد تحميل الصفحة.") \
  X(BadUploadToken, "Invalid form token. Reload the update page.", "Ogiltig formulärtoken. Ladda om uppdateringssidan.", "رمز النموذج غير صالح. أعد تحميل صفحة التحديث.") \
  X(Restarting, "Restarting.", "Startar om.", "جاري إعادة التشغيل.")                                                 \
  X(WifiForgotten, "Wi-Fi forgotten. The setup portal opens after restart; its details are shown on the clock.", "Wi-Fi glömt. Inställningsportalen öppnas efter omstart; uppgifterna visas på klockan.", "تم نسيان Wi-Fi. ستفتح بوابة الإعداد بعد إعادة التشغيل.") \
  X(FactoryResetDone, "Factory reset. New passwords are shown on the clock after restart.", "Fabriksåterställd. Nya lösenord visas på klockan efter omstart.", "تمت إعادة ضبط المصنع. ستظهر كلمات المرور الجديدة على الساعة.") \
  X(Current, "Current: ", "Nuvarande: ", "الحالي: ")                                                                 \
  X(UpdateHelp, "Choose a firmware .bin built for this clock. Settings are kept.", "Välj en firmware .bin byggd för denna klocka. Inställningar behålls.", "اختر ملف firmware .bin المخصص لهذه الساعة. سيتم الاحتفاظ بالإعدادات.") \
  X(UploadFlash, "Upload and flash", "Ladda upp och flasha", "رفع وتثبيت")                                           \
  X(UpdateFailed, "Update failed: ", "Uppdatering misslyckades: ", "فشل التحديث: ")                                  \
  X(UpdateDone, "Update complete. Restarting.", "Uppdatering klar. Startar om.", "اكتمل التحديث. جاري إعادة التشغيل.") \
  X(PortalTitle, "SmartClock setup", "SmartClock-inställning", "إعداد SmartClock")                                   \
  X(Network, "Network", "Nätverk", "الشبكة")                                                                         \
  X(NetworkHelp, "The 2.4 GHz Wi-Fi network the clock joins. Type the name below if it is hidden.", "Det 2,4 GHz Wi-Fi-nätverk klockan ansluter till. Skriv namnet nedan om det är dolt.", "شبكة Wi-Fi بتردد 2.4 جيجاهرتز. اكتب الاسم أدناه إذا كانت مخفية.") \
  X(TypeBelow, "(type below)", "(skriv nedan)", "(اكتب أدناه)")                                                      \
  X(OrSsid, "or SSID", "eller SSID", "أو اسم الشبكة (SSID)")                                                         \
  X(OrSsidHelp, "A typed name wins over the list.", "Ett skrivet namn gäller före listan.", "الاسم المكتوب له الأولوية على القائمة.") \
  X(WifiPass, "Wi-Fi password", "Wi-Fi-lösenord", "كلمة مرور Wi-Fi")                                                 \
  X(WifiPassHelp, "8-63 characters. Leave empty for an open network.", "8-63 tecken. Lämna tomt för öppet nätverk.", "8-63 حرفا. اتركه فارغا للشبكة المفتوحة.") \
  X(PortalAdmin, "New admin password (8+ chars, empty = keep the one shown on the clock)", "Nytt adminlösenord (minst 8 tecken, tomt = behåll det som visas på klockan)", "كلمة مرور المسؤول الجديدة (8+ أحرف، فارغ = الإبقاء)") \
  X(PortalAdminHelp, "Password for the settings page (user name admin) and for network firmware updates.", "Lösenord för inställningssidan (användarnamn admin) och nätverksuppdateringar.", "كلمة المرور لصفحة الإعدادات (admin) والتحديثات عبر الشبكة.") \
  X(SaveConnect, "Save and connect", "Spara och anslut", "حفظ واتصال")                                               \
  X(Rescan, "Rescan networks", "Sök nätverk igen", "إعادة البحث عن الشبكات")                                         \
  X(ErrSsid, "SSID is required (max 32 chars).", "SSID krävs (max 32 tecken).", "اسم الشبكة مطلوب (32 حرفا كحد أقصى).") \
  X(ErrWifiPass, "Wi-Fi password must be 8-63 chars or empty.", "Wi-Fi-lösenord måste vara 8-63 tecken eller tomt.", "كلمة مرور Wi-Fi يجب أن تكون 8-63 حرفا أو فارغة.") \
  X(ErrAdminShort, "Admin password must be 8+ chars.", "Adminlösenord måste vara minst 8 tecken.", "كلمة مرور المسؤول يجب أن تكون 8 أحرف على الأقل.") \
  X(ErrSaveSettings, "Saving settings failed.", "Kunde inte spara inställningar.", "فشل حفظ الإعدادات.")             \
  X(PortalSaved, "Saved. The clock restarts and joins the network.", "Sparat. Klockan startar om och ansluter till nätverket.", "تم الحفظ. ستعيد الساعة التشغيل وتتصل بالشبكة.") \
  X(WeatherLegend, "Weather (Open-Meteo)", "Väder (Open-Meteo)", "الطقس (Open-Meteo)")                               \
  X(WeatherEnableLabel, "Show weather on clock", "Visa väder på klockan", "إظهار الطقس على الساعة")                  \
  X(WeatherOn, "Enabled", "Aktiverad", "مفعل")                                                                       \
  X(WeatherOff, "Disabled", "Inaktiverad", "معطل")                                                                   \
  X(WeatherCityLabel, "City label (optional)", "Stadsnamn (valfritt)", "اسم المدينة (اختياري)")                      \
  X(WeatherCityHelp, "Shown next to the weather condition.", "Visas bredvid väderförhållandet.", "يظهر مع حالة الطقس.") \
  X(WeatherCoordsLabel, "Coordinates (lat, lon)", "Koordinater (lat, lon)", "الإحداثيات (خط العرض، خط الطول)")      \
  X(WeatherCoordsHelp, "Paste from Google Maps, e.g. 59.3293, 18.0686", "Klistra in från Google Maps, t.ex. 59.3293, 18.0686", "الصق من خرائط Google مثل 59.3293, 18.0686") \
  X(WeatherUnitLabel, "Temperature unit", "Temperaturenhet", "وحدة الحرارة")                                         \
  X(ErrCoords, "Invalid latitude/longitude. ", "Ogiltig latitud/longitud. ", "إحداثيات غير صالحة. ")                 \
  X(ClockStyleLabel, "Clock style", "Klockstil", "نمط الساعة")                                                       \
  X(ClockDigital, "Digital", "Digital", "رقمي")                                                                      \
  X(ClockAnalog, "Analog", "Analog", "عقارب (كلاسيكي)")                                                              \
  X(ClockSecLabel, "Clock duration (seconds)", "Klocktid (sekunder)", "مدة عرض الساعة (بالثواني)")                   \
  X(WeatherSecLabel, "Weather frame (seconds, 0 = off)", "Vädervy (sekunder, 0 = av)", "مدة عرض الطقس (0 = إيقاف)")  \
  X(CalSecLabel, "Calendar frame (seconds, 0 = off)", "Kalendervy (sekunder, 0 = av)", "مدة عرض التقويم (0 = إيقاف)") \
  X(MsgSecLabel, "Message frame (seconds, 0 = off)", "Meddelandevy (sekunder, 0 = av)", "مدة عرض الرسالة (0 = إيقاف)") \
  X(MsgLegend, "Message / Home Assistant (/api/message)", "Meddelande / Home Assistant (/api/message)", "الرسالة / Home Assistant (/api/message)") \
  X(MsgTitleLabel, "Message title (optional)", "Meddelanderubrik (valfri)", "عنوان الرسالة (اختياري)")               \
  X(MsgBodyLabel, "Message text (empty = hidden)", "Meddelandetext (tom = dold)", "نص الرسالة (فارغ = مخفي)")        \
  X(SlideSecLabel, "Slide duration (seconds, 0 = off)", "Bildtid (sekunder, 0 = av)", "مدة عرض الصور (0 = إيقاف)")   \
  X(MediaLegend, "Slideshow (.simg)", "Bildspel (.simg)", "عرض الصور (.simg)")                                       \
  X(MediaUploadHelp, "Upload .simg files converted with tools/convert_media.py.", "Ladda upp .simg-filer konverterade med tools/convert_media.py.", "ارفع ملفات .simg المحولة باستخدام tools/convert_media.py.") \
  X(MediaUploadBtn, "Upload slide", "Ladda upp bild", "رفع صورة")                                                    \
  X(MediaDeleteBtn, "Delete", "Ta bort", "حذف")                                                                      \
  X(MediaEmpty, "No slides uploaded yet.", "Inga bilder uppladdade ännu.", "لا توجد صور مرفوعة بعد.")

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
