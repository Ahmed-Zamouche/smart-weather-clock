// Usage: render_pages <out-dir>; writes every web page in both languages as HTML, non-zero on failure.
#include <cstdlib>
#include <string>

#include "web_pages.h"

using web::Html;
using web::Txt;

namespace {

int failures = 0;
std::string page;
size_t chunks = 0;
size_t largestChunk = 0;

void check(bool ok, const std::string &what) {
  if (!ok) {
    failures++;
    std::printf("  FAIL %s\n", what.c_str());
  }
}

void collect(const String &chunk) {
  check(!chunk.empty(), "an empty chunk would end the chunked response early");
  page += chunk;
  chunks++;
  if (chunk.size() > largestChunk) largestChunk = chunk.size();
}

template <typename Build>
void render(const std::string &dir, const char *name, Lang lang, Build build) {
  page.clear();
  chunks = largestChunk = 0;
  Html out(lang, collect);
  build(out);
  out.flush();
  const std::string file = std::string(name) + "-" + settings::langName(lang) + ".html";
  std::printf("  %-22s %6zu bytes in %2zu chunks, largest %4zu\n", file.c_str(), page.size(), chunks, largestChunk);
  check(page.rfind(std::string("<!doctype html><html lang=") + settings::langName(lang) + ">", 0) == 0,
        file + " html lang");
  check(page.size() >= 14 && page.compare(page.size() - 14, 14, "</body></html>") == 0, file + " ends the page");
  check(largestChunk <= Html::CHUNK + 700, file + " chunk size bound");
  FILE *f = std::fopen((dir + "/" + file).c_str(), "wb");
  check(f != nullptr, "open " + file);
  if (!f) return;
  std::fwrite(page.data(), 1, page.size(), f);
  std::fclose(f);
}

const char *const SSIDS[] = {"home-2.4G", "cafe <guest>", "o'brien"};
String ssidAt(int i) { return SSIDS[i]; }
int32_t rssiAt(int i) { return -48 - 9 * i; }

void textTable() {
  for (uint8_t i = 0; i < static_cast<uint8_t>(Txt::Count); i++) {
    check(std::strlen(web::text(Lang::En, static_cast<Txt>(i))) > 0, "English entry " + std::to_string(i));
    check(std::strlen(web::text(Lang::Sv, static_cast<Txt>(i))) > 0, "Swedish entry " + std::to_string(i));
  }
}

void pages(const std::string &dir) {
  Settings s;
  s.tz = "UTC0";
  const web::DeviceStatus dev{"home-2.4G", -52, "192.168.0.31", 1794720420, 31544};
  const web::NetworkList nets{3, ssidAt, rssiAt};
  for (Lang lang : {Lang::En, Lang::Sv}) {
    s.lang = lang;
    render(dir, "admin", lang, [&](Html &out) { web::adminPage(out, s, dev, "CSRFTOKEN"); });
    check(page.find("name=tz") != std::string::npos, "timezone setting is present");
    check(page.find("name=brightness") != std::string::npos, "brightness setting is present");
    check(page.find("/update") != std::string::npos, "firmware update remains available");
    check(page.find("Claude") == std::string::npos && page.find("usage") == std::string::npos,
          "admin page contains no usage monitor");
    render(dir, "portal", lang, [&](Html &out) { web::portalPage(out, nets, nullptr); });
    check(page.find("cafe &lt;guest&gt;") != std::string::npos, "network names are HTML-escaped");
    render(dir, "update", lang, [&](Html &out) { web::updatePage(out, "CSRFTOKEN"); });
    check(page.find("type=file") != std::string::npos, "firmware upload form exists");
    render(dir, "message", lang, [&](Html &out) { web::messagePage(out, Txt::WifiForgotten, false, false); });
  }
}

void escaping(const std::string &dir) {
  Settings s;
  s.tz = "UTC0'><script>";
  const web::DeviceStatus dev{"a<b", -60, "10.0.0.2", 0, 30000};
  render(dir, "escape", Lang::En, [&](Html &out) { web::adminPage(out, s, dev, "T"); });
  check(page.find("<script>") == std::string::npos, "timezone value is escaped");
  check(page.find("UTC0&#39;&gt;&lt;script&gt;") != std::string::npos, "escaped timezone value is present");
  check(page.find("a&lt;b") != std::string::npos, "SSID is escaped");
  check(page.find(web::text(Lang::En, Txt::NotSynced)) != std::string::npos, "unsynced clock is shown");
}

}  // namespace

int main(int argc, char **argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: %s <out-dir>\n", argv[0]);
    return 2;
  }
  setenv("TZ", "KST-9", 1);
  tzset();
  textTable();
  pages(argv[1]);
  escaping(argv[1]);
  std::printf("%d failures\n", failures);
  return failures ? 1 : 0;
}
