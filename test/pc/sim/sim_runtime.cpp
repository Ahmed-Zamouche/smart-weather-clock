#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fcntl.h>
#include <io.h>
#pragma comment(lib, "ws2_32.lib")
using SocketHandle = SOCKET;
constexpr SocketHandle INVALID_SOCK = INVALID_SOCKET;
inline void closeSocket(SocketHandle s) {
  if (s != INVALID_SOCKET) closesocket(s);
}
inline void setNonBlocking(SocketHandle s, bool nb) {
  u_long mode = nb ? 1 : 0;
  ioctlsocket(s, FIONBIO, &mode);
}
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
constexpr SocketHandle INVALID_SOCK = -1;
inline void closeSocket(SocketHandle s) {
  if (s >= 0) close(s);
}
inline void setNonBlocking(SocketHandle s, bool nb) {
  int flags = fcntl(s, F_GETFL, 0);
  if (flags >= 0) fcntl(s, F_SETFL, nb ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK));
}
#endif

#include "sim_runtime.h"
#include "shims/ESP8266WebServer.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace sim {
namespace {

Config gCfg;
bool gRestart = false;

// --- Timing ---
const auto gStartTime = std::chrono::steady_clock::now();

// --- Socket init ---
void ensureSockets() {
#if defined(_WIN32)
  static bool initialized = false;
  if (!initialized) {
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    initialized = true;
  }
#endif
}

bool sendAll(SocketHandle s, const void *data, size_t len) {
  const char *p = static_cast<const char *>(data);
  while (len > 0) {
    int n = send(s, p, static_cast<int>(len), 0);
    if (n <= 0) return false;
    p += n;
    len -= static_cast<size_t>(n);
  }
  return true;
}

// --- Virtual ST7789 state ---
uint8_t gFb[LCD_W * LCD_H * 2]{};
int8_t gDcPin = 0;
bool gDcHigh = true;
uint8_t gCmd = 0;
uint8_t gParam[4]{};
uint8_t gParamIdx = 0;
uint16_t gWinX0 = 0, gWinX1 = LCD_W - 1;
uint16_t gWinY0 = 0, gWinY1 = LCD_H - 1;
uint16_t gCurX = 0, gCurY = 0;
uint8_t gPixHi = 0;
bool gHaveHi = false;
uint8_t gBrightness = 100;

inline void writePixelBE(uint8_t hi, uint8_t lo) {
  if (gCurX < LCD_W && gCurY < LCD_H) {
    const size_t off = (static_cast<size_t>(gCurY) * LCD_W + gCurX) * 2;
    gFb[off] = hi;
    gFb[off + 1] = lo;
  }
  if (gCurX < gWinX1) {
    gCurX++;
  } else {
    gCurX = gWinX0;
    if (gCurY < gWinY1) gCurY++;
    else gCurY = gWinY0;
  }
}

// --- Video streamer ---
SocketHandle gVideoListen = INVALID_SOCK;
std::vector<SocketHandle> gVideoClients;
uint8_t gFrameBuf[LCD_W * LCD_H * 2]{};

}  // namespace

Config &config() { return gCfg; }

void lcdSetDcPin(int8_t pin) { gDcPin = pin; }

void lcdDigitalWrite(int8_t pin, int val) {
  if (pin == gDcPin) gDcHigh = (val != 0);
}

void lcdSetBrightness(uint8_t percent) { gBrightness = percent > 100 ? 100 : percent; }

void lcdSpiWriteByte(uint8_t b) {
  if (!gDcHigh) {
    gCmd = b;
    gParamIdx = 0;
    if (gCmd == 0x2C) {
      gCurX = gWinX0;
      gCurY = gWinY0;
      gHaveHi = false;
    }
    return;
  }
  if (gCmd == 0x2A || gCmd == 0x2B) {
    if (gParamIdx < 4) gParam[gParamIdx++] = b;
    if (gParamIdx == 4) {
      uint16_t v0 = (static_cast<uint16_t>(gParam[0]) << 8) | gParam[1];
      uint16_t v1 = (static_cast<uint16_t>(gParam[2]) << 8) | gParam[3];
      if (gCmd == 0x2A) {
        gWinX0 = v0;
        gWinX1 = v1;
      } else {
        gWinY0 = v0;
        gWinY1 = v1;
      }
    }
  } else if (gCmd == 0x2C) {
    if (!gHaveHi) {
      gPixHi = b;
      gHaveHi = true;
    } else {
      writePixelBE(gPixHi, b);
      gHaveHi = false;
    }
  }
}

void lcdSpiWriteBytes(const uint8_t *data, size_t n) {
  if (!gDcHigh || gCmd != 0x2C) {
    for (size_t i = 0; i < n; i++) lcdSpiWriteByte(data[i]);
    return;
  }
  size_t i = 0;
  if (gHaveHi && n > 0) {
    writePixelBE(gPixHi, data[0]);
    gHaveHi = false;
    i = 1;
  }
  while (i + 1 < n) {
    writePixelBE(data[i], data[i + 1]);
    i += 2;
  }
  if (i < n) {
    gPixHi = data[i];
    gHaveHi = true;
  }
}

void lcdSpiWritePattern(const uint8_t *pattern, uint8_t size, uint32_t repeat) {
  if (gDcHigh && gCmd == 0x2C && size == 2 && !gHaveHi) {
    const uint8_t hi = pattern[0];
    const uint8_t lo = pattern[1];
    for (uint32_t i = 0; i < repeat; i++) writePixelBE(hi, lo);
    return;
  }
  for (uint32_t i = 0; i < repeat; i++) lcdSpiWriteBytes(pattern, size);
}

const uint8_t *lcdFramebuffer() { return gFb; }
uint8_t lcdBrightness() { return gBrightness; }

void lcdCopyScaledFrame(uint8_t *outBuf) {
  if (gBrightness >= 100) {
    std::memcpy(outBuf, gFb, sizeof(gFb));
    return;
  }
  const uint32_t scale = gBrightness;
  for (size_t i = 0; i < sizeof(gFb); i += 2) {
    uint16_t px = (static_cast<uint16_t>(gFb[i]) << 8) | gFb[i + 1];
    uint32_t r = ((px >> 11) & 0x1F) * scale / 100;
    uint32_t g = ((px >> 5) & 0x3F) * scale / 100;
    uint32_t b = (px & 0x1F) * scale / 100;
    uint16_t out = static_cast<uint16_t>((r << 11) | (g << 5) | b);
    outBuf[i] = static_cast<uint8_t>(out >> 8);
    outBuf[i + 1] = static_cast<uint8_t>(out & 0xFF);
  }
}

bool restartRequested() { return gRestart; }
void requestRestart() { gRestart = true; }
void clearRestart() { gRestart = false; }

bool videoStart() {
  if (gCfg.videoStdout) {
#if defined(_WIN32)
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    return true;
  }
  ensureSockets();
  gVideoListen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (gVideoListen == INVALID_SOCK) return false;
  int opt = 1;
  setsockopt(gVideoListen, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&opt), sizeof(opt));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(gCfg.videoPort);
  if (bind(gVideoListen, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 || listen(gVideoListen, 4) != 0) {
    closeSocket(gVideoListen);
    gVideoListen = INVALID_SOCK;
    return false;
  }
  setNonBlocking(gVideoListen, true);
  return true;
}

void videoPushFrame() {
  lcdCopyScaledFrame(gFrameBuf);
  if (gCfg.videoStdout) {
    std::fwrite(gFrameBuf, 1, sizeof(gFrameBuf), stdout);
    std::fflush(stdout);
    return;
  }
  if (gVideoListen != INVALID_SOCK) {
    for (;;) {
      SocketHandle c = accept(gVideoListen, nullptr, nullptr);
      if (c == INVALID_SOCK) break;
      setNonBlocking(c, false);
      gVideoClients.push_back(c);
      std::fprintf(stderr, "[sim] Video client connected (%zu active)\n", gVideoClients.size());
    }
  }
  for (size_t i = 0; i < gVideoClients.size();) {
    if (!sendAll(gVideoClients[i], gFrameBuf, sizeof(gFrameBuf))) {
      closeSocket(gVideoClients[i]);
      gVideoClients.erase(gVideoClients.begin() + static_cast<ptrdiff_t>(i));
      std::fprintf(stderr, "[sim] Video client disconnected (%zu active)\n", gVideoClients.size());
    } else {
      i++;
    }
  }
}

void videoStop() {
  for (SocketHandle c : gVideoClients) closeSocket(c);
  gVideoClients.clear();
  closeSocket(gVideoListen);
  gVideoListen = INVALID_SOCK;
}

uint32_t hostMillis() {
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - gStartTime);
  return static_cast<uint32_t>(elapsed.count());
}

void hostDelay(uint32_t ms) {
  if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// --- Plain HTTP GET for src/weather.cpp ---
int httpGetPlain(const std::string &url, uint16_t timeoutMs, std::string &outBody) {
  ensureSockets();
  outBody.clear();
  std::string rest = url;
  if (rest.rfind("http://", 0) == 0) rest = rest.substr(7);
  else return -1;

  size_t slash = rest.find('/');
  std::string hostPort = slash == std::string::npos ? rest : rest.substr(0, slash);
  std::string path = slash == std::string::npos ? "/" : rest.substr(slash);

  std::string host = hostPort;
  std::string port = "80";
  size_t colon = hostPort.find(':');
  if (colon != std::string::npos) {
    host = hostPort.substr(0, colon);
    port = hostPort.substr(colon + 1);
  }

  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo *res = nullptr;
  if (getaddrinfo(host.c_str(), port.c_str(), &hints, &res) != 0 || !res) return -1;

  SocketHandle s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
  if (s == INVALID_SOCK) {
    freeaddrinfo(res);
    return -1;
  }

#if defined(_WIN32)
  DWORD tv = timeoutMs;
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&tv), sizeof(tv));
  setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char *>(&tv), sizeof(tv));
#else
  timeval tv{};
  tv.tv_sec = timeoutMs / 1000;
  tv.tv_usec = (timeoutMs % 1000) * 1000;
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif

  if (connect(s, res->ai_addr, static_cast<int>(res->ai_addrlen)) != 0) {
    closeSocket(s);
    freeaddrinfo(res);
    return -1;
  }
  freeaddrinfo(res);

  std::string req = "GET " + path + " HTTP/1.0\r\nHost: " + host + "\r\nUser-Agent: SmartClockSim\r\nConnection: close\r\n\r\n";
  if (!sendAll(s, req.data(), req.size())) {
    closeSocket(s);
    return -1;
  }

  std::string resp;
  char buf[2048];
  for (;;) {
    int n = recv(s, buf, sizeof(buf), 0);
    if (n <= 0) break;
    resp.append(buf, static_cast<size_t>(n));
  }
  closeSocket(s);

  size_t sep = resp.find("\r\n\r\n");
  if (sep == std::string::npos) return -1;
  int code = 0;
  std::sscanf(resp.c_str(), "HTTP/%*d.%*d %d", &code);
  outBody = resp.substr(sep + 4);
  return code;
}

}  // namespace sim

// --- ESP8266WebServer host implementation ---
namespace {

std::string toLower(std::string s) {
  for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

std::string trimStr(const std::string &s) {
  size_t a = 0;
  while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) a++;
  size_t b = s.size();
  while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
  return s.substr(a, b - a);
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  return -1;
}

std::string urlDecode(const std::string &in) {
  std::string out;
  out.reserve(in.size());
  for (size_t i = 0; i < in.size(); i++) {
    if (in[i] == '+') {
      out.push_back(' ');
    } else if (in[i] == '%' && i + 2 < in.size()) {
      int h1 = hexVal(in[i + 1]);
      int h2 = hexVal(in[i + 2]);
      if (h1 >= 0 && h2 >= 0) {
        out.push_back(static_cast<char>((h1 << 4) | h2));
        i += 2;
      } else {
        out.push_back(in[i]);
      }
    } else {
      out.push_back(in[i]);
    }
  }
  return out;
}

void parseQuery(const std::string &q, std::map<std::string, std::string> &args) {
  size_t pos = 0;
  while (pos < q.size()) {
    size_t amp = q.find('&', pos);
    if (amp == std::string::npos) amp = q.size();
    std::string pair = q.substr(pos, amp - pos);
    size_t eq = pair.find('=');
    if (eq == std::string::npos) {
      if (!pair.empty()) args[urlDecode(pair)] = "";
    } else {
      args[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
    }
    pos = amp + 1;
  }
}

std::string base64Encode(const std::string &in) {
  static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  int val = 0, valb = -6;
  for (unsigned char c : in) {
    val = (val << 8) + c;
    valb += 8;
    while (valb >= 0) {
      out.push_back(tbl[(val >> valb) & 0x3F]);
      valb -= 6;
    }
  }
  if (valb > -6) out.push_back(tbl[((val << 8) >> (valb + 8)) & 0x3F]);
  while (out.size() % 4) out.push_back('=');
  return out;
}

const char *reasonPhrase(int code) {
  switch (code) {
    case 200: return "OK";
    case 303: return "See Other";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 429: return "Too Many Requests";
    case 500: return "Internal Server Error";
    default: return "OK";
  }
}

bool sendAllSock(SocketHandle s, const void *data, size_t len) {
  const char *p = static_cast<const char *>(data);
  while (len > 0) {
    int n = send(s, p, static_cast<int>(len), 0);
    if (n <= 0) return false;
    p += n;
    len -= static_cast<size_t>(n);
  }
  return true;
}

}  // namespace

ESP8266WebServer::ESP8266WebServer(uint16_t port) : configuredPort_(port) {}

ESP8266WebServer::~ESP8266WebServer() {
  if (listenSock_ != static_cast<uintptr_t>(-1)) {
    closeSocket(static_cast<SocketHandle>(listenSock_));
    listenSock_ = static_cast<uintptr_t>(-1);
  }
}

void ESP8266WebServer::on(const String &uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn) {
  routes_.push_back(Route{uri, method, std::move(fn), std::move(ufn)});
}

void ESP8266WebServer::onNotFound(THandlerFunction fn) { notFound_ = std::move(fn); }

void ESP8266WebServer::begin() {
  sim::ensureSockets();
  if (listenSock_ != static_cast<uintptr_t>(-1)) return;
  const uint16_t port = sim::config().httpPort ? sim::config().httpPort : configuredPort_;
  SocketHandle s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (s == INVALID_SOCK) return;
  int opt = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&opt), sizeof(opt));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(port);
  if (bind(s, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 || listen(s, 8) != 0) {
    std::fprintf(stderr, "[sim] Failed to bind HTTP server on 127.0.0.1:%u\n", port);
    closeSocket(s);
    return;
  }
  setNonBlocking(s, true);
  listenSock_ = static_cast<uintptr_t>(s);
  std::fprintf(stderr, "[sim] Web UI listening on http://127.0.0.1:%u/\n", port);
}

void ESP8266WebServer::handleClient() {
  if (listenSock_ == static_cast<uintptr_t>(-1)) return;
  SocketHandle ls = static_cast<SocketHandle>(listenSock_);
  for (int i = 0; i < 4; i++) {
    SocketHandle client = accept(ls, nullptr, nullptr);
    if (client == INVALID_SOCK) break;
    setNonBlocking(client, false);
#if defined(_WIN32)
    DWORD tv = 2000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&tv), sizeof(tv));
#else
    timeval tv{2, 0};
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
    dispatchRequest(static_cast<uintptr_t>(client));
    closeSocket(client);
  }
}

void ESP8266WebServer::dispatchRequest(uintptr_t clientSock) {
  SocketHandle s = static_cast<SocketHandle>(clientSock);
  std::string raw;
  char buf[4096];
  size_t headerEnd = std::string::npos;
  size_t contentLength = 0;

  while (headerEnd == std::string::npos) {
    int n = recv(s, buf, sizeof(buf), 0);
    if (n <= 0) return;
    raw.append(buf, static_cast<size_t>(n));
    headerEnd = raw.find("\r\n\r\n");
    if (raw.size() > 65536 && headerEnd == std::string::npos) return;
  }

  std::string headerBlock = raw.substr(0, headerEnd);
  std::string body = raw.substr(headerEnd + 4);

  // Parse request line
  size_t lineEnd = headerBlock.find("\r\n");
  std::string reqLine = lineEnd == std::string::npos ? headerBlock : headerBlock.substr(0, lineEnd);
  size_t sp1 = reqLine.find(' ');
  size_t sp2 = sp1 == std::string::npos ? std::string::npos : reqLine.find(' ', sp1 + 1);
  if (sp1 == std::string::npos || sp2 == std::string::npos) return;

  std::string methodStr = reqLine.substr(0, sp1);
  std::string target = reqLine.substr(sp1 + 1, sp2 - sp1 - 1);
  HTTPMethod method = methodStr == "POST" ? HTTP_POST : HTTP_GET;

  args_.clear();
  reqHeaders_.clear();
  respHeaders_.clear();
  respBody_.clear();
  respCode_ = 200;
  respContentType_ = "text/plain";
  respStarted_ = false;
  upload_ = HTTPUpload{};

  // Parse headers
  size_t pos = lineEnd == std::string::npos ? headerBlock.size() : lineEnd + 2;
  while (pos < headerBlock.size()) {
    size_t next = headerBlock.find("\r\n", pos);
    if (next == std::string::npos) next = headerBlock.size();
    std::string line = headerBlock.substr(pos, next - pos);
    size_t colon = line.find(':');
    if (colon != std::string::npos) {
      std::string k = toLower(trimStr(line.substr(0, colon)));
      std::string v = trimStr(line.substr(colon + 1));
      reqHeaders_[k] = v;
    }
    pos = next + 2;
  }

  auto clIt = reqHeaders_.find("content-length");
  if (clIt != reqHeaders_.end()) {
    contentLength = static_cast<size_t>(std::strtoull(clIt->second.c_str(), nullptr, 10));
    if (contentLength > 8 * 1024 * 1024) return;
    while (body.size() < contentLength) {
      int n = recv(s, buf, sizeof(buf), 0);
      if (n <= 0) break;
      body.append(buf, static_cast<size_t>(n));
    }
    if (body.size() > contentLength) body.resize(contentLength);
  }

  // Split path and query string
  std::string path = target;
  size_t qpos = target.find('?');
  if (qpos != std::string::npos) {
    path = target.substr(0, qpos);
    parseQuery(target.substr(qpos + 1), args_);
  }

  // Find matching route
  const Route *matched = nullptr;
  for (const auto &r : routes_) {
    if (r.uri == path && (r.method == HTTP_ANY || r.method == method)) {
      matched = &r;
      break;
    }
  }

  // Parse POST body (urlencoded or multipart/form-data)
  auto ctIt = reqHeaders_.find("content-type");
  std::string ct = ctIt != reqHeaders_.end() ? ctIt->second : "";
  std::string ctLower = toLower(ct);
  if (method == HTTP_POST && ctLower.find("application/x-www-form-urlencoded") != std::string::npos) {
    parseQuery(body, args_);
  } else if (method == HTTP_POST && ctLower.find("multipart/form-data") != std::string::npos) {
    size_t bpos = ctLower.find("boundary=");
    if (bpos != std::string::npos) {
      std::string boundary = ct.substr(bpos + 9);
      if (!boundary.empty() && boundary.front() == '"' && boundary.back() == '"') {
        boundary = boundary.substr(1, boundary.size() - 2);
      }
      std::string delim = "--" + boundary;
      size_t p = body.find(delim);
      while (p != std::string::npos) {
        p += delim.size();
        if (p + 1 < body.size() && body[p] == '-' && body[p + 1] == '-') break;
        if (p + 1 < body.size() && body[p] == '\r' && body[p + 1] == '\n') p += 2;
        size_t nextP = body.find(delim, p);
        if (nextP == std::string::npos) break;
        size_t partEnd = nextP;
        if (partEnd >= 2 && body[partEnd - 2] == '\r' && body[partEnd - 1] == '\n') partEnd -= 2;

        size_t phEnd = body.find("\r\n\r\n", p);
        if (phEnd != std::string::npos && phEnd < partEnd) {
          std::string pHeaders = body.substr(p, phEnd - p);
          std::string pData = body.substr(phEnd + 4, partEnd - (phEnd + 4));

          auto extractAttr = [&](const char *attr) -> std::string {
            std::string key = std::string(attr) + "=\"";
            size_t a = pHeaders.find(key);
            if (a == std::string::npos) return "";
            a += key.size();
            size_t b = pHeaders.find('"', a);
            return b == std::string::npos ? "" : pHeaders.substr(a, b - a);
          };

          std::string fieldName = extractAttr("name");
          std::string fileName = extractAttr("filename");
          if (!fileName.empty() && matched && matched->uploadHandler) {
            upload_.name = fieldName;
            upload_.filename = fileName;
            upload_.totalSize = pData.size();
            upload_.status = UPLOAD_FILE_START;
            upload_.currentSize = 0;
            matched->uploadHandler();

            size_t off = 0;
            while (off < pData.size()) {
              size_t chunk = std::min(sizeof(upload_.buf), pData.size() - off);
              std::memcpy(upload_.buf, pData.data() + off, chunk);
              upload_.status = UPLOAD_FILE_WRITE;
              upload_.currentSize = chunk;
              matched->uploadHandler();
              off += chunk;
            }
            upload_.status = UPLOAD_FILE_END;
            upload_.currentSize = 0;
            matched->uploadHandler();
          } else if (!fieldName.empty()) {
            args_[fieldName] = pData;
          }
        }
        p = nextP;
      }
    }
  } else if (method == HTTP_POST && !body.empty()) {
    args_["plain"] = body;
  }

  if (matched && matched->handler) {
    matched->handler();
  } else if (notFound_) {
    notFound_();
  } else {
    send(404, "text/plain", "Not found");
  }
  flushResponse(clientSock);
}

void ESP8266WebServer::flushResponse(uintptr_t clientSock) {
  if (!respStarted_) return;
  SocketHandle s = static_cast<SocketHandle>(clientSock);
  std::string out = "HTTP/1.1 " + std::to_string(respCode_) + " " + reasonPhrase(respCode_) + "\r\n";
  out += "Content-Type: " + respContentType_ + "\r\n";
  out += "Content-Length: " + std::to_string(respBody_.size()) + "\r\n";
  out += "Connection: close\r\n";
  for (const auto &h : respHeaders_) {
    out += h.first + ": " + h.second + "\r\n";
  }
  out += "\r\n";
  sendAllSock(s, out.data(), out.size());
  if (!respBody_.empty()) sendAllSock(s, respBody_.data(), respBody_.size());
}

bool ESP8266WebServer::hasArg(const String &name) const { return args_.find(name) != args_.end(); }

String ESP8266WebServer::arg(const String &name) const {
  auto it = args_.find(name);
  return it == args_.end() ? String() : String(it->second);
}

bool ESP8266WebServer::hasHeader(const String &name) const {
  return reqHeaders_.find(toLower(name)) != reqHeaders_.end();
}

bool ESP8266WebServer::authenticate(const char *username, const char *password) {
  if (sim::config().noAuth) return true;
  auto it = reqHeaders_.find("authorization");
  if (it == reqHeaders_.end()) return false;
  const std::string &auth = it->second;
  if (auth.rfind("Basic ", 0) != 0) return false;
  std::string expected = base64Encode(std::string(username ? username : "") + ":" + (password ? password : ""));
  return trimStr(auth.substr(6)) == expected;
}

void ESP8266WebServer::requestAuthentication(HTTPAuthMethod, const char *realm, const String &authFailMsg) {
  std::string r = realm ? realm : "SmartClock";
  sendHeader("WWW-Authenticate", "Basic realm=\"" + r + "\"");
  send(401, "text/plain", authFailMsg.isEmpty() ? String("Authentication required") : authFailMsg);
}

void ESP8266WebServer::sendHeader(const String &name, const String &value) {
  respHeaders_.emplace_back(name, value);
}

void ESP8266WebServer::setContentLength(size_t) {}

void ESP8266WebServer::send(int code, const String &contentType, const String &content) {
  respCode_ = code;
  respContentType_ = contentType;
  respBody_ = content;
  respStarted_ = true;
}

void ESP8266WebServer::sendContent(const String &chunk) {
  if (!chunk.empty()) respBody_.append(chunk);
}
