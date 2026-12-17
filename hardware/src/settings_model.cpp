#include "settings.h"

namespace settings {
namespace {

const char *const LANG_NAMES[] = {"en", "ko"};

template <typename E, size_t N>
bool parseName(const char *name, const char *const (&names)[N], E &out) {
  if (!name) return false;
  for (uint8_t i = 0; i < N; i++) {
    if (!strcmp(name, names[i])) {
      out = static_cast<E>(i);
      return true;
    }
  }
  return false;
}

}  // namespace

const char *langName(Lang lang) { return LANG_NAMES[static_cast<uint8_t>(lang)]; }

bool parseLang(const char *name, Lang &out) { return parseName(name, LANG_NAMES, out); }

void fromJson(JsonVariantConst doc, Settings &s) {
  s.adminPass = doc["admin_pass"] | "";
  s.apPass = doc["ap_pass"] | "";
  s.tz = doc["tz"] | "KST-9";
  s.brightness = doc["brightness"] | 80;
  if (!parseLang(doc["lang"].as<const char *>(), s.lang)) s.lang = Lang::Ko;
}

void toJson(const Settings &s, JsonVariant doc) {
  doc["admin_pass"] = s.adminPass.c_str();
  doc["ap_pass"] = s.apPass.c_str();
  doc["tz"] = s.tz.c_str();
  doc["brightness"] = s.brightness;
  doc["lang"] = langName(s.lang);
}

}  // namespace settings
