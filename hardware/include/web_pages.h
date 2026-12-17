#pragma once
#include <Arduino.h>
#include <time.h>

#include "i18n.h"
#include "settings.h"

#define WEB_TEXT(X)                                                                                                  \
  X(Back, "Back", "Tillbaka")                                                                                        \
  X(Firmware, "Firmware", "Firmware")                                                                                \
  X(Time, "Time", "Tid")                                                                                             \
  X(FreeHeap, "Free heap", "Ledigt minne (heap)")                                                                    \
  X(NotSynced, "not synced", "ej synkroniserad")                                                                     \
  X(LangHelp, "Language of this page and the clock screen.", "Språk för denna sida och klockskärmen.")               \
  X(DisplayLegend, "Clock", "Klocka")                                                                                \
  X(TzLabel, "POSIX time zone", "POSIX-tidszon")                                                                     \
  X(TzHelp, "POSIX time zone, e.g. KST-9, UTC0, or EST5EDT,M3.2.0,M11.1.0.", "POSIX-tidszon, t.ex. CET-1CEST,M3.5.0,M10.5.0/3, UTC0 eller KST-9.") \
  X(BrightLabel, "Brightness (0-100)", "Ljusstyrka (0-100)")                                                         \
  X(BrightHelp, "Backlight level in percent. 0 turns the backlight off.", "Bakgrundsbelysning i procent. 0 stänger av belysningen.") \
  X(AdminLegend, "Admin password (also OTA password)", "Adminlösenord (även OTA-lösenord)")                          \
  X(NewPassLabel, "New password (8+ chars, empty = keep)", "Nytt lösenord (minst 8 tecken, tomt = behåll)")          \
  X(NewPassHelp, "Password for this page (user name admin) and for network firmware updates.", "Lösenord för denna sida (användarnamn admin) och nätverksuppdateringar.") \
  X(RepeatLabel, "Repeat", "Upprepa")                                                                                \
  X(Save, "Save", "Spara")                                                                                           \
  X(Maintenance, "Maintenance", "Underhåll")                                                                         \
  X(FirmwareUpdate, "Firmware update", "Firmware-uppdatering")                                                       \
  X(Reboot, "Reboot", "Starta om")                                                                                   \
  X(WifiReset, "Forget Wi-Fi and open setup portal", "Glöm Wi-Fi och öppna inställningsportalen")                    \
  X(FactoryReset, "Factory reset (Wi-Fi + all settings)", "Fabriksåterställning (Wi-Fi + alla inställningar)")       \
  X(ErrTz, "Invalid time zone. ", "Ogiltig tidszon. ")                                                               \
  X(ErrBrightness, "Brightness must be 0-100. ", "Ljusstyrka måste vara 0-100. ")                                    \
  X(ErrLang, "Unknown language. ", "Okänt språk. ")                                                                  \
  X(ErrPassMismatch, "Passwords do not match. ", "Lösenorden stämmer inte överens. ")                                \
  X(ErrPassShort, "Password too short. ", "Lösenordet är för kort. ")                                                \
  X(ErrFlash, "Saving to flash failed.", "Kunde inte spara till flash.")                                             \
  X(SavedRestart, "Saved. Restarting to apply the new password.", "Sparat. Startar om för att tillämpa det nya lösenordet.") \
  X(BadToken, "Invalid form token. Reload the page.", "Ogiltig formulärtoken. Ladda om sidan.")                       \
  X(BadUploadToken, "Invalid form token. Reload the update page.", "Ogiltig formulärtoken. Ladda om uppdateringssidan.") \
  X(Restarting, "Restarting.", "Startar om.")                                                                        \
  X(WifiForgotten, "Wi-Fi forgotten. The setup portal opens after restart; its details are shown on the clock.", "Wi-Fi glömt. Inställningsportalen öppnas efter omstart; uppgifterna visas på klockan.") \
  X(FactoryResetDone, "Factory reset. New passwords are shown on the clock after restart.", "Fabriksåterställd. Nya lösenord visas på klockan efter omstart.") \
  X(Current, "Current: ", "Nuvarande: ")                                                                             \
  X(UpdateHelp, "Choose a firmware .bin built for this clock. Settings are kept.", "Välj en firmware .bin byggd för denna klocka. Inställningar behålls.") \
  X(UploadFlash, "Upload and flash", "Ladda upp och flasha")                                                         \
  X(UpdateFailed, "Update failed: ", "Uppdatering misslyckades: ")                                                   \
  X(UpdateDone, "Update complete. Restarting.", "Uppdatering klar. Startar om.")                                     \
  X(PortalTitle, "SmartClock setup", "SmartClock-inställning")                                                       \
  X(Network, "Network", "Nätverk")                                                                                   \
  X(NetworkHelp, "The 2.4 GHz Wi-Fi network the clock joins. Type the name below if it is hidden.", "Det 2,4 GHz Wi-Fi-nätverk klockan ansluter till. Skriv namnet nedan om det är dolt.") \
  X(TypeBelow, "(type below)", "(skriv nedan)")                                                                      \
  X(OrSsid, "or SSID", "eller SSID")                                                                                 \
  X(OrSsidHelp, "A typed name wins over the list.", "Ett skrivet namn gäller före listan.")                           \
  X(WifiPass, "Wi-Fi password", "Wi-Fi-lösenord")                                                                    \
  X(WifiPassHelp, "8-63 characters. Leave empty for an open network.", "8-63 tecken. Lämna tomt för öppet nätverk.") \
  X(PortalAdmin, "New admin password (8+ chars, empty = keep the one shown on the clock)", "Nytt adminlösenord (minst 8 tecken, tomt = behåll det som visas på klockan)") \
  X(PortalAdminHelp, "Password for the settings page (user name admin) and for network firmware updates.", "Lösenord för inställningssidan (användarnamn admin) och nätverksuppdateringar.") \
  X(SaveConnect, "Save and connect", "Spara och anslut")                                                             \
  X(Rescan, "Rescan networks", "Sök nätverk igen")                                                                   \
  X(ErrSsid, "SSID is required (max 32 chars).", "SSID krävs (max 32 tecken).")                                      \
  X(ErrWifiPass, "Wi-Fi password must be 8-63 chars or empty.", "Wi-Fi-lösenord måste vara 8-63 tecken eller tomt.")  \
  X(ErrAdminShort, "Admin password must be 8+ chars.", "Adminlösenord måste vara minst 8 tecken.")                   \
  X(ErrSaveSettings, "Saving settings failed.", "Kunde inte spara inställningar.")                                   \
  X(PortalSaved, "Saved. The clock restarts and joins the network.", "Sparat. Klockan startar om och ansluter till nätverket.") \
  X(WeatherLegend, "Weather (Open-Meteo)", "Väder (Open-Meteo)")                                                     \
  X(WeatherEnableLabel, "Show weather on clock", "Visa väder på klockan")                                            \
  X(WeatherOn, "Enabled", "Aktiverad")                                                                               \
  X(WeatherOff, "Disabled", "Inaktiverad")                                                                           \
  X(WeatherCityLabel, "City label (optional)", "Stadsnamn (valfritt)")                                               \
  X(WeatherCityHelp, "Shown next to the weather condition.", "Visas bredvid väderförhållandet.")                     \
  X(WeatherLatLabel, "Latitude", "Latitud")                                                                          \
  X(WeatherLonLabel, "Longitude", "Longitud")                                                                        \
  X(WeatherUnitLabel, "Temperature unit", "Temperaturenhet")                                                         \
  X(ErrCoords, "Invalid latitude/longitude. ", "Ogiltig latitud/longitud. ")                                         \
  X(ClockSecLabel, "Clock duration (seconds)", "Klocktid (sekunder)")                                                \
  X(SlideSecLabel, "Slide duration (seconds, 0 = off)", "Bildtid (sekunder, 0 = av)")                                \
  X(MediaLegend, "Slideshow (.simg)", "Bildspel (.simg)")                                                            \
  X(MediaUploadHelp, "Upload .simg files converted with tools/convert_media.py.", "Ladda upp .simg-filer konverterade med tools/convert_media.py.") \
  X(MediaUploadBtn, "Upload slide", "Ladda upp bild")                                                                \
  X(MediaDeleteBtn, "Delete", "Ta bort")                                                                             \
  X(MediaEmpty, "No slides uploaded yet.", "Inga bilder uppladdade ännu.")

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
