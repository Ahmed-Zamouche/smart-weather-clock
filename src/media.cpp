#include "media.h"

#include <LittleFS.h>
#include <vector>

#include "ui.h"

namespace media {
namespace {

constexpr uint8_t FLAG_INDEXED = 0x01;
constexpr uint8_t FLAG_RLE = 0x02;
constexpr uint16_t DEFAULT_FRAME_MS = 100;

struct MediaEntry {
  String name;
  size_t size;
};

struct SimgHeader {
  uint16_t w;
  uint16_t h;
  uint16_t frameCount;
  uint8_t flags;
};

std::vector<MediaEntry> files;
bool inSlide = false;
size_t slideIndex = 0;
uint32_t phaseStartMs = 0;

// Active slide / animation state
File activeFile;
SimgHeader activeHdr{};
uint16_t currentFrame = 0;
uint16_t lastFrameDelayMs = DEFAULT_FRAME_MS;
uint32_t lastFrameMs = 0;

uint16_t readU16LE(const uint8_t *p) { return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8); }

bool readHeader(File &f, SimgHeader &hdr) {
  uint8_t buf[12];
  if (f.read(buf, sizeof(buf)) != sizeof(buf)) return false;
  if (memcmp(buf, "SIMG", 4) != 0) return false;
  hdr.w = readU16LE(buf + 4);
  hdr.h = readU16LE(buf + 6);
  hdr.frameCount = readU16LE(buf + 8);
  hdr.flags = buf[10];
  return hdr.w > 0 && hdr.w <= Lcd::W && hdr.h > 0 && hdr.h <= Lcd::H && hdr.frameCount >= 1;
}

bool drawNextFrame(Lcd &lcd, bool clearBg) {
  if (!activeFile) return false;
  uint8_t delayBuf[2];
  if (activeFile.read(delayBuf, 2) != 2) return false;
  lastFrameDelayMs = readU16LE(delayBuf);
  if (lastFrameDelayMs < 20) lastFrameDelayMs = DEFAULT_FRAME_MS;

  if (clearBg && (activeHdr.w < Lcd::W || activeHdr.h < Lcd::H)) {
    lcd.fillScreen(0);
  }
  const int16_t x0 = (Lcd::W - static_cast<int16_t>(activeHdr.w)) / 2;
  const int16_t y0 = (Lcd::H - static_cast<int16_t>(activeHdr.h)) / 2;
  const uint32_t totalPixels = static_cast<uint32_t>(activeHdr.w) * activeHdr.h;

  uint8_t rowBuf[Lcd::W * 2];

  if (activeHdr.flags & FLAG_INDEXED) {
    uint8_t palette[512];
    if (activeFile.read(palette, sizeof(palette)) != sizeof(palette)) return false;

    lcd.startImage(x0, y0, activeHdr.w, activeHdr.h);
    uint32_t written = 0;
    size_t rowFill = 0;

    auto flushRow = [&]() {
      if (rowFill) {
        lcd.pushPixels(rowBuf, rowFill);
        rowFill = 0;
      }
    };
    auto pushIdx = [&](uint8_t idx) {
      rowBuf[rowFill++] = palette[idx * 2];
      rowBuf[rowFill++] = palette[idx * 2 + 1];
      if (rowFill >= sizeof(rowBuf)) flushRow();
    };

    if (activeHdr.flags & FLAG_RLE) {
      while (written < totalPixels) {
        int ctrl = activeFile.read();
        if (ctrl < 0) break;
        if (ctrl < 128) {
          uint16_t litCount = static_cast<uint16_t>(ctrl + 1);
          uint8_t tmp[128];
          if (activeFile.read(tmp, litCount) != litCount) break;
          for (uint16_t i = 0; i < litCount && written < totalPixels; i++) {
            pushIdx(tmp[i]);
            written++;
          }
        } else {
          uint16_t runCount = static_cast<uint16_t>(257 - ctrl);
          int val = activeFile.read();
          if (val < 0) break;
          uint8_t idx = static_cast<uint8_t>(val);
          for (uint16_t i = 0; i < runCount && written < totalPixels; i++) {
            pushIdx(idx);
            written++;
          }
        }
        if ((written & 0xFFF) == 0) yield();
      }
    } else {
      uint8_t idxBuf[Lcd::W];
      while (written < totalPixels) {
        uint32_t rem = totalPixels - written;
        size_t chunk = rem > sizeof(idxBuf) ? sizeof(idxBuf) : static_cast<size_t>(rem);
        size_t got = activeFile.read(idxBuf, chunk);
        if (!got) break;
        for (size_t i = 0; i < got; i++) pushIdx(idxBuf[i]);
        written += got;
        yield();
      }
    }
    flushRow();
    lcd.endImage();
  } else {
    lcd.startImage(x0, y0, activeHdr.w, activeHdr.h);
    uint32_t remBytes = totalPixels * 2;
    while (remBytes) {
      size_t chunk = remBytes > sizeof(rowBuf) ? sizeof(rowBuf) : static_cast<size_t>(remBytes);
      size_t got = activeFile.read(rowBuf, chunk);
      if (!got) break;
      lcd.pushPixels(rowBuf, got);
      remBytes -= got;
      yield();
    }
    lcd.endImage();
  }

  currentFrame++;
  lastFrameMs = millis();
  return true;
}

void closeSlide() {
  if (activeFile) activeFile.close();
  currentFrame = 0;
}

bool openSlide(Lcd &lcd, size_t idx) {
  closeSlide();
  if (idx >= files.size()) return false;
  String path = String(DIR_PATH) + "/" + files[idx].name;
  activeFile = LittleFS.open(path, "r");
  if (!activeFile) return false;
  if (!readHeader(activeFile, activeHdr)) {
    closeSlide();
    return false;
  }
  return drawNextFrame(lcd, true);
}

void exitSlide() {
  closeSlide();
  if (inSlide) {
    inSlide = false;
    phaseStartMs = millis();
    ui::invalidate();
  }
}

}  // namespace

void begin() {
  LittleFS.mkdir(DIR_PATH);
  rescan();
  phaseStartMs = millis();
}

void rescan() {
  files.clear();
  Dir dir = LittleFS.openDir(DIR_PATH);
  while (dir.next()) {
    if (dir.isDirectory()) continue;
    String name = dir.fileName();
    int slash = name.lastIndexOf('/');
    if (slash >= 0) name = name.substring(slash + 1);
    if (name.endsWith(".simg") || name.endsWith(".SIMG")) {
      files.push_back(MediaEntry{name, dir.fileSize()});
    }
  }
  if (slideIndex >= files.size()) slideIndex = 0;
}

size_t count() { return files.size(); }

String nameAt(size_t i) { return i < files.size() ? files[i].name : String(); }

size_t sizeAt(size_t i) { return i < files.size() ? files[i].size : 0; }

String sanitizeName(const String &raw) {
  String out;
  int slash = raw.lastIndexOf('/');
  int bslash = raw.lastIndexOf('\\');
  int start = (slash > bslash ? slash : bslash) + 1;
  for (int i = start; i < static_cast<int>(raw.length()) && out.length() < 23; i++) {
    char c = raw[i];
    if (isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-') out += c;
    else if (c == ' ') out += '_';
  }
  if (!out.length()) out = "image";
  if (!out.endsWith(".simg")) {
    int dot = out.lastIndexOf('.');
    if (dot > 0) out = out.substring(0, dot);
    out += ".simg";
  }
  return out;
}

bool remove(const String &name) {
  if (!name.length() || name.indexOf('/') >= 0 || name.indexOf("..") >= 0) return false;
  if (inSlide) exitSlide();
  bool ok = LittleFS.remove(String(DIR_PATH) + "/" + name);
  rescan();
  return ok;
}

void fsInfo(size_t &usedBytes, size_t &totalBytes) {
  FSInfo info;
  if (LittleFS.info(info)) {
    usedBytes = info.usedBytes;
    totalBytes = info.totalBytes;
  } else {
    usedBytes = totalBytes = 0;
  }
}

void reset() {
  exitSlide();
  rescan();
}

bool tick(Lcd &lcd, const Settings &s, bool blocked) {
  if (blocked || s.slideSec == 0 || files.empty()) {
    if (inSlide) exitSlide();
    return false;
  }

  const uint32_t now = millis();
  if (!inSlide) {
    if (now - phaseStartMs >= static_cast<uint32_t>(s.clockSec) * 1000UL) {
      if (openSlide(lcd, slideIndex)) {
        inSlide = true;
        phaseStartMs = now;
      } else {
        slideIndex = (slideIndex + 1) % files.size();
        phaseStartMs = now;
      }
    }
    return inSlide;
  }

  // Currently showing a slide: check if slide duration elapsed
  if (now - phaseStartMs >= static_cast<uint32_t>(s.slideSec) * 1000UL) {
    slideIndex = (slideIndex + 1) % files.size();
    exitSlide();
    return false;
  }

  // Animated GIF: advance to next frame when delay expires
  if (activeHdr.frameCount > 1 && (now - lastFrameMs >= lastFrameDelayMs)) {
    if (currentFrame >= activeHdr.frameCount) {
      activeFile.seek(12, SeekSet);
      currentFrame = 0;
    }
    drawNextFrame(lcd, false);
  }
  return true;
}

}  // namespace media
