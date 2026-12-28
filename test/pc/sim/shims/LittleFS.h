// Host LittleFS shim backed by a real local directory (sim::config().dataDir).
#pragma once

#include <Arduino.h>

#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };

struct FSInfo {
  size_t totalBytes = 1024 * 1024;
  size_t usedBytes = 0;
  size_t blockSize = 4096;
  size_t pageSize = 256;
  size_t maxOpenFiles = 8;
  size_t maxPathLength = 64;
};

class File {
 public:
  File() = default;
  explicit File(FILE *fp) : fp_(fp, &closeFile) {}

  explicit operator bool() const { return fp_ != nullptr; }

  void close() { fp_.reset(); }

  int read() {
    if (!fp_) return -1;
    return std::fgetc(fp_.get());
  }

  size_t read(uint8_t *buf, size_t len) {
    if (!fp_ || !buf) return 0;
    return std::fread(buf, 1, len, fp_.get());
  }

  size_t readBytes(char *buf, size_t len) {
    if (!fp_ || !buf) return 0;
    return std::fread(buf, 1, len, fp_.get());
  }

  size_t write(uint8_t b) {
    if (!fp_) return 0;
    return std::fwrite(&b, 1, 1, fp_.get());
  }

  size_t write(const uint8_t *buf, size_t len) {
    if (!fp_ || !buf) return 0;
    return std::fwrite(buf, 1, len, fp_.get());
  }

  bool seek(uint32_t pos, SeekMode mode = SeekSet) {
    if (!fp_) return false;
    int origin = mode == SeekCur ? SEEK_CUR : (mode == SeekEnd ? SEEK_END : SEEK_SET);
    return std::fseek(fp_.get(), static_cast<long>(pos), origin) == 0;
  }

 private:
  static void closeFile(FILE *f) {
    if (f) std::fclose(f);
  }
  std::shared_ptr<FILE> fp_;
};

class Dir {
 public:
  struct Entry {
    std::string name;
    size_t size = 0;
    bool isDir = false;
  };

  Dir() = default;
  explicit Dir(std::vector<Entry> entries) : entries_(std::move(entries)) {}

  bool next() {
    if (idx_ >= entries_.size()) return false;
    cur_ = idx_++;
    return true;
  }

  bool isDirectory() const { return cur_ < entries_.size() ? entries_[cur_].isDir : false; }
  String fileName() const { return cur_ < entries_.size() ? String(entries_[cur_].name) : String(); }
  size_t fileSize() const { return cur_ < entries_.size() ? entries_[cur_].size : 0; }

 private:
  std::vector<Entry> entries_;
  size_t idx_ = 0;
  size_t cur_ = static_cast<size_t>(-1);
};

class HostLittleFS {
 public:
  bool begin() {
    std::error_code ec;
    std::filesystem::create_directories(rootPath(), ec);
    return !ec;
  }

  void end() {}

  bool format() {
    std::error_code ec;
    std::filesystem::remove_all(rootPath(), ec);
    std::filesystem::create_directories(rootPath(), ec);
    return !ec;
  }

  bool exists(const String &path) const {
    std::error_code ec;
    return std::filesystem::exists(resolve(path), ec);
  }

  bool mkdir(const String &path) {
    std::error_code ec;
    std::filesystem::create_directories(resolve(path), ec);
    return !ec;
  }

  File open(const String &path, const char *mode) {
    std::filesystem::path full = resolve(path);
    std::error_code ec;
    if (mode && (mode[0] == 'w' || mode[0] == 'a')) {
      std::filesystem::create_directories(full.parent_path(), ec);
    }
    std::string m = mode ? mode : "r";
    if (m.find('b') == std::string::npos) m += 'b';
    FILE *f = std::fopen(full.string().c_str(), m.c_str());
    return File(f);
  }

  bool remove(const String &path) {
    std::error_code ec;
    return std::filesystem::remove(resolve(path), ec);
  }

  bool rename(const String &from, const String &to) {
    std::error_code ec;
    std::filesystem::rename(resolve(from), resolve(to), ec);
    return !ec;
  }

  Dir openDir(const String &path) const {
    std::vector<Dir::Entry> out;
    std::error_code ec;
    std::filesystem::path dir = resolve(path);
    if (std::filesystem::exists(dir, ec) && std::filesystem::is_directory(dir, ec)) {
      for (const auto &it : std::filesystem::directory_iterator(dir, ec)) {
        Dir::Entry e;
        e.name = it.path().filename().string();
        e.isDir = it.is_directory(ec);
        e.size = e.isDir ? 0 : static_cast<size_t>(it.file_size(ec));
        out.push_back(std::move(e));
      }
    }
    return Dir(std::move(out));
  }

  bool info(FSInfo &out) const {
    out = FSInfo{};
    std::error_code ec;
    if (std::filesystem::exists(rootPath(), ec)) {
      for (const auto &it : std::filesystem::recursive_directory_iterator(rootPath(), ec)) {
        if (it.is_regular_file(ec)) out.usedBytes += static_cast<size_t>(it.file_size(ec));
      }
    }
    return true;
  }

 private:
  static std::filesystem::path rootPath() { return std::filesystem::path(sim::config().dataDir); }

  static std::filesystem::path resolve(const String &p) {
    std::string rel = p;
    while (!rel.empty() && (rel[0] == '/' || rel[0] == '\\')) rel.erase(0, 1);
    return rootPath() / rel;
  }
};

inline HostLittleFS LittleFS;
