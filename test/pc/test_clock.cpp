#include <cstdio>
#include <cstring>

#include "settings.h"

namespace {

int failures = 0;

void check(bool condition, const char *name) {
  if (!condition) {
    std::printf("FAIL %s\n", name);
    failures++;
  }
}

void settingsRoundTrip() {
  JsonDocument input;
  const char *json =
      R"({"admin_pass":"admin-pass","ap_pass":"setup-pass","tz":"UTC0","brightness":42,"lang":"en","usage_url":"http://old","usage_token":"old-token"})";
  check(deserializeJson(input, json) == DeserializationError::Ok, "parse saved settings");

  Settings settings;
  settings::fromJson(input.as<JsonVariantConst>(), settings);
  check(settings.adminPass == "admin-pass", "admin password is preserved");
  check(settings.apPass == "setup-pass", "setup password is preserved");
  check(settings.tz == "UTC0", "timezone is preserved");
  check(settings.brightness == 42, "brightness is preserved");
  check(settings.lang == Lang::En, "language is preserved");

  JsonDocument output;
  settings::toJson(settings, output.to<JsonVariant>());
  char serialized[256];
  serializeJson(output, serialized, sizeof(serialized));
  check(std::strstr(serialized, "usage_url") == nullptr, "usage URL is not persisted");
  check(std::strstr(serialized, "usage_token") == nullptr, "usage token is not persisted");
  check(std::strstr(serialized, "UTC0") != nullptr, "clock settings serialize");
}

void defaultsAndLanguage() {
  JsonDocument input;
  check(deserializeJson(input, R"({"lang":"invalid"})") == DeserializationError::Ok, "parse invalid language");
  Settings settings;
  settings::fromJson(input.as<JsonVariantConst>(), settings);
  check(settings.lang == Lang::En, "invalid language uses English default");
  check(settings.tz == "CET-1CEST,M3.5.0,M10.5.0/3", "missing timezone uses default");
  check(settings.brightness == 80, "missing brightness uses default");
}

}  // namespace

int main() {
  settingsRoundTrip();
  defaultsAndLanguage();
  std::printf("%d failures\n", failures);
  return failures ? 1 : 0;
}
