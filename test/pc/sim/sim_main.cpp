// Host simulator entry point for SmartClock (LCD RGB565BE stream + live localhost web UI).
#include <Arduino.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "board.h"
#include "media.h"
#include "settings.h"
#include "sim_runtime.h"
#include "ui.h"
#include "weather.h"
#include "web.h"

namespace {

volatile sig_atomic_t gRunning = 1;

void onSignal(int) { gRunning = 0; }

Lcd lcd;
Settings cfg;
AppHooks hooks;

void applyTz(const String &tz) {
#if defined(_WIN32)
  _putenv_s("TZ", tz.c_str());
  _tzset();
#else
  setenv("TZ", tz.c_str(), 1);
  tzset();
#endif
}

void applySettings() {
  lcd.setBrightness(cfg.brightness);
  ui::setLang(cfg.lang);
  applyTz(cfg.tz);
  weather::invalidate();
  ui::invalidate();
}

void printUsage(const char *prog) {
  std::fprintf(stderr,
               "Usage: %s [options]\n"
               "  --stdout             Write raw 240x240 rgb565be frames to stdout (for piping to ffplay)\n"
               "  --video-port <port>  TCP port for raw rgb565be video stream (default: 9000)\n"
               "  --http-port <port>   Localhost HTTP port for web UI (default: 8080)\n"
               "  --fps <n>            Output frame rate (default: 10)\n"
               "  --data-dir <dir>     Local directory backing LittleFS (default: .sim-fs)\n"
               "  --no-auth            Disable HTTP Basic authentication on localhost\n"
               "  --mock-weather       Use built-in mock weather instead of fetching Open-Meteo\n"
               "  --help               Show this help\n",
               prog);
}

}  // namespace

int main(int argc, char **argv) {
  auto &sc = sim::config();
  for (int i = 1; i < argc; i++) {
    if (std::strcmp(argv[i], "--stdout") == 0) {
      sc.videoStdout = true;
    } else if (std::strcmp(argv[i], "--video-port") == 0 && i + 1 < argc) {
      sc.videoPort = static_cast<uint16_t>(std::atoi(argv[++i]));
    } else if (std::strcmp(argv[i], "--http-port") == 0 && i + 1 < argc) {
      sc.httpPort = static_cast<uint16_t>(std::atoi(argv[++i]));
    } else if (std::strcmp(argv[i], "--fps") == 0 && i + 1 < argc) {
      sc.fps = std::max(1, std::atoi(argv[++i]));
    } else if (std::strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
      sc.dataDir = argv[++i];
    } else if (std::strcmp(argv[i], "--no-auth") == 0) {
      sc.noAuth = true;
    } else if (std::strcmp(argv[i], "--mock-weather") == 0) {
      sc.mockWeather = true;
    } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
      printUsage(argv[0]);
      return 0;
    } else {
      std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
      printUsage(argv[0]);
      return 2;
    }
  }

  std::signal(SIGINT, onSignal);
  std::signal(SIGTERM, onSignal);

  const LcdPins pins = boardLcdPins();
  sim::lcdSetDcPin(pins.dc);

  if (!sim::videoStart()) {
    std::fprintf(stderr, "[sim] Failed to initialize video output\n");
    return 1;
  }

  std::fprintf(stderr, "=== SmartClock Host Simulator (%s) ===\n", FW_VERSION);
  lcd.begin(pins);
  settings::begin(cfg);
  media::begin();
  applySettings();
  ui::begin(lcd);

  hooks = AppHooks{&cfg, applySettings};
  web::beginAdmin(hooks);

  std::fprintf(stderr, "[sim] Admin login: admin / %s%s\n", cfg.adminPass.c_str(),
               sc.noAuth ? " (auth bypassed via --no-auth)" : "");
  if (sc.videoStdout) {
    std::fprintf(stderr, "[sim] Streaming raw rgb565be 240x240 @ %d fps to stdout\n", sc.fps);
  } else {
    std::fprintf(stderr,
                 "[sim] Video TCP stream on 127.0.0.1:%u -> run:\n"
                 "      ffplay -f rawvideo -pixel_format rgb565be -video_size 240x240 -framerate %d "
                 "-vf scale=480:480:flags=neighbor tcp://127.0.0.1:%u\n",
                 sc.videoPort, sc.fps, sc.videoPort);
  }

  const uint32_t frameIntervalMs = static_cast<uint32_t>(1000 / sc.fps);
  uint32_t lastUiMs = 0;
  uint32_t lastFrameMs = 0;

  while (gRunning) {
    web::handle();
    if (sim::restartRequested()) {
      sim::clearRestart();
      std::fprintf(stderr, "[sim] Reloading settings after simulated restart\n");
      settings::begin(cfg);
      media::rescan();
      applySettings();
    }

    weather::tick(cfg, true);
    const bool showingSlide = media::tick(lcd, cfg, false);

    const uint32_t now = millis();
    if (!showingSlide && (lastUiMs == 0 || now - lastUiMs >= 250)) {
      lastUiMs = now;
      ui::draw(true, true, weather::data(), cfg);
    }

    if (lastFrameMs == 0 || now - lastFrameMs >= frameIntervalMs) {
      lastFrameMs = now;
      sim::videoPushFrame();
    }

    delay(10);
  }

  sim::videoStop();
  return 0;
}
