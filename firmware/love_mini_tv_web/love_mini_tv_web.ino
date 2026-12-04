#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <FS.h>
#include <FFat.h>
#include <LittleFS.h>
#include <Update.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <math.h>
#include <vector>

#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"
#include "ota_config.h"
#include "tv_display.h"
#include "web_ui.h"

// ============================================================================
// 复古迷你彩色小电视 v1.2.0
//   - 樱花玻璃拟态 PC + 移动端独立适配控制台 (web_ui.h)
//   - 2.4 寸 ST7789 彩屏：OSD 自动隐藏 / CRT 换台雪花 / 实时天气 / 音乐律动条
//   - EC11 大旋钮：切台 + 按住拧调音量 + 双击切模式；K0 单击/双击切歌/长按息屏
//   - PWM 无级背光 + 夜间护眼 + 歌单自动连播 + 中文歌名映射 + 云端 OTA
// 硬件：YD-ESP32-23 (ESP32-S3-N16R8, 16MB Flash + 8MB OPI PSRAM)
// ============================================================================

const int SPK_LRCLK = 15;
const int SPK_BCLK  = 16;
const int SPK_DIN   = 17;
const char* FW_VER  = "v1.6.3";

String pendingCloudOtaUrl = "";
String cachedMusicJson    = "[]";
String cachedPhotosJson   = "[]";
size_t cachedUsedBytes    = 0;
size_t cachedTotalBytes   = 0;
std::vector<String> musicFiles;

WebServer server(80);
Preferences prefs;
I2SClass i2s;
fs::FS* storage = nullptr;
bool usingFFat = false;

// -------------------- 播放状态与静态解码缓冲 --------------------
volatile bool isPlaying  = false;
volatile bool isPaused   = false;
volatile bool stopReq    = false;
volatile bool beepReq    = false;
volatile int  volPercent = 45;
volatile int  audioLevel = 0;   // 实时真实音频能量 (0..100，驱动真·节拍频谱)
int slideSec             = 10;  // 相册轮播间隔秒数 (0=定格锁定当前照片)
int currentSampleRate    = 0;
String playMode          = "seq"; // seq | rand | one

String currentTrack = "";
String playReqTrack = "";
String playReqUrl   = "";
String playReqTitle = "";
String currentRadioTitle = "";
// 浏览器代拉极速播放：整首云端 MP3 直推 8MB PSRAM，0 闪存损耗、0 卡顿！
uint8_t* memPlayBuf     = nullptr;
size_t   memPlayLen     = 0;
String   memPlayTitle   = "";
bool     memPlayReady   = false;
uint8_t* memUploadBuf   = nullptr;
size_t   memUploadCap   = 0;
size_t   memUploadLen   = 0;
String   memUploadTitle = "";
SemaphoreHandle_t audioMutex = nullptr;

static mp3dec_t mp3d;
static uint8_t  mp3InBuf[16384];
static int16_t  pcmBuf[MINIMP3_MAX_SAMPLES_PER_FRAME];
static int16_t  monoOut[MINIMP3_MAX_SAMPLES_PER_FRAME];

File uploadFile;
String uploadMusicTitle = "";
String uploadMusicFile  = "";

// 延迟保存音量/亮度/旋钮模式 (连续拧或按时不频繁写 Flash)
static bool     volSavePending  = false;
static uint32_t volLastAdjMs    = 0;
static bool     briSavePending  = false;
static uint32_t briLastAdjMs    = 0;
static bool     knobSavePending = false;
static uint32_t knobLastAdjMs   = 0;
static uint32_t lastWeatherMs  = 0;
static bool     weatherFetchReq = false;

// -------------------- 工具函数 --------------------
String jsonEsc(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\') out += "\\\\";
    else if (c == '"') out += "\\\"";
    else if (c == '\n' || c == '\r' || c == '\t') out += ' ';
    else out += c;
  }
  return out;
}

// 中文歌名映射 (/music_titles.txt: 每行 "filename\ttitle")
String lookupSongTitle(const String& fname) {
  if (!storage || !storage->exists("/music_titles.txt")) return fname;
  File f = storage->open("/music_titles.txt", "r");
  if (!f) return fname;
  String res = fname;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    int tab = line.indexOf('\t');
    if (tab > 0 && line.substring(0, tab) == fname) {
      res = line.substring(tab + 1);
      break;
    }
  }
  f.close();
  return res;
}

void saveSongTitle(const String& fname, const String& title) {
  if (!storage || fname.length() == 0) return;
  String cleanTitle = title;
  cleanTitle.replace("\t", " ");
  cleanTitle.replace("\r", "");
  cleanTitle.replace("\n", "");
  // 重写映射表，支持修改已有歌曲的中文显示名
  String all = "";
  bool replaced = false;
  if (storage->exists("/music_titles.txt")) {
    File r = storage->open("/music_titles.txt", "r");
    if (r) {
      while (r.available()) {
        String line = r.readStringUntil('\n');
        line.trim();
        if (line.length() == 0) continue;
        int tab = line.indexOf('\t');
        if (tab > 0 && line.substring(0, tab) == fname) {
          if (cleanTitle.length() > 0) all += fname + "\t" + cleanTitle + "\n";
          replaced = true;
        } else {
          all += line + "\n";
        }
      }
      r.close();
    }
  }
  if (!replaced && cleanTitle.length() > 0) all += fname + "\t" + cleanTitle + "\n";
  File w = storage->open("/music_titles.txt", "w");
  if (w) { w.print(all); w.close(); }
}

void setI2SRate(int rate) {
  if (rate <= 0) rate = 44100;
  if (currentSampleRate == rate) return;
  if (currentSampleRate != 0) i2s.end();
  i2s.setPins(SPK_BCLK, SPK_LRCLK, SPK_DIN);
  i2s.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  currentSampleRate = rate;
}

bool hasNewPlayReq() {
  if (!audioMutex) return false;
  xSemaphoreTake(audioMutex, portMAX_DELAY);
  bool r = (playReqTrack.length() > 0 || playReqUrl.length() > 0 || memPlayReady);
  xSemaphoreGive(audioMutex);
  return r;
}

void queueTrack(const String& fname) {
  if (fname.length() == 0 || !audioMutex) return;
  xSemaphoreTake(audioMutex, portMAX_DELAY);
  playReqTrack = fname;
  playReqUrl   = "";
  stopReq = false;
  isPaused = false;
  xSemaphoreGive(audioMutex);
}

void queueRadio(const String& url, const String& title) {
  if (url.length() < 8 || !audioMutex) return;
  xSemaphoreTake(audioMutex, portMAX_DELAY);
  playReqUrl   = url;
  playReqTitle = title.length() ? title : "网络电台";
  playReqTrack = "";
  stopReq = false;
  isPaused = false;
  xSemaphoreGive(audioMutex);
}

void playNextTrack(int dir) {
  if (musicFiles.empty()) return;
  int n = (int)musicFiles.size();
  int idx = -1;
  for (int i = 0; i < n; i++) {
    if (musicFiles[i] == currentTrack) { idx = i; break; }
  }
  int nextIdx = 0;
  if (playMode == "rand" && n > 1) {
    do { nextIdx = esp_random() % n; } while (nextIdx == idx);
  } else if (playMode == "one" && idx >= 0 && dir == 0) {
    nextIdx = idx;
  } else {
    int step = (dir == 0) ? 1 : dir;
    nextIdx = (idx < 0) ? 0 : (idx + step + n) % n;
  }
  queueTrack(musicFiles[nextIdx]);
}

// -------------------- 播放 MP3 (8MB OPI PSRAM 整首预加载) --------------------
void playMP3File(File& f) {
  mp3dec_init(&mp3d);
  size_t fileSize = f.size();
  size_t skip = 0;

  uint8_t hdr[10];
  if (f.read(hdr, 10) == 10 && hdr[0] == 'I' && hdr[1] == 'D' && hdr[2] == '3') {
    uint32_t tagSize = ((hdr[6] & 0x7F) << 21) | ((hdr[7] & 0x7F) << 14) |
                       ((hdr[8] & 0x7F) << 7)  |  (hdr[9] & 0x7F);
    skip = 10 + tagSize;
  }
  f.seek(skip);
  size_t dataLen = (fileSize > skip) ? (fileSize - skip) : 0;
  if (dataLen == 0) return;

  uint8_t* psBuf = nullptr;
  if (psramFound() && dataLen <= 6 * 1024 * 1024) {
    psBuf = (uint8_t*)ps_malloc(dataLen);
  }
  if (psBuf != nullptr) {
    size_t got = 0;
    while (got < dataLen && !stopReq && !hasNewPlayReq()) {
      size_t r = f.read(psBuf + got, min((size_t)16384, dataLen - got));
      if (r == 0) break;
      got += r;
      vTaskDelay(1);
    }
    f.close();

    size_t pos = 0;
    while (pos < got && !stopReq && !hasNewPlayReq()) {
      if (isPaused) {
        memset(monoOut, 0, 512 * sizeof(int16_t));
        i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
        vTaskDelay(pdMS_TO_TICKS(30));
        continue;
      }
      mp3dec_frame_info_t info;
      int avail = (int)min((size_t)8192, got - pos);
      int samples = mp3dec_decode_frame(&mp3d, psBuf + pos, avail, pcmBuf, &info);
      if (info.frame_bytes > 0) pos += info.frame_bytes;
      else break;

      if (samples > 0) {
        setI2SRate(info.hz);
        float gain = (volPercent / 100.0f) * 0.72f;
        int32_t peak = 0;
        if (info.channels == 2) {
          for (int i = 0; i < samples; i++) {
            int32_t m = ((int32_t)pcmBuf[i * 2] + (int32_t)pcmBuf[i * 2 + 1]) >> 1;
            int32_t a = abs(m); if (a > peak) peak = a;
            monoOut[i] = (int16_t)(m * gain);
          }
        } else {
          for (int i = 0; i < samples; i++) {
            int32_t a = abs((int32_t)pcmBuf[i]); if (a > peak) peak = a;
            monoOut[i] = (int16_t)(pcmBuf[i] * gain);
          }
        }
        int lvl = constrain((int)(peak * 115 / 32767), 0, 100);
        audioLevel = (audioLevel * 2 + lvl * 3) / 5;
        i2s.write((uint8_t*)monoOut, samples * sizeof(int16_t));
      }
    }
    free(psBuf);
    return;
  }

  size_t bufFill = 0;
  while (!stopReq && !hasNewPlayReq()) {
    if (isPaused) {
      memset(monoOut, 0, 512 * sizeof(int16_t));
      i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      vTaskDelay(pdMS_TO_TICKS(30));
      continue;
    }
    if (bufFill < 2048 && f.available()) {
      bufFill += f.read(mp3InBuf + bufFill, sizeof(mp3InBuf) - bufFill);
    }
    if (bufFill == 0) break;
    mp3dec_frame_info_t info;
    int samples = mp3dec_decode_frame(&mp3d, mp3InBuf, bufFill, pcmBuf, &info);
    if (info.frame_bytes > 0) {
      bufFill -= info.frame_bytes;
      if (bufFill > 0) memmove(mp3InBuf, mp3InBuf + info.frame_bytes, bufFill);
    } else {
      if (!f.available()) break;
      bufFill = 0; continue;
    }
    if (samples > 0) {
      setI2SRate(info.hz);
      float gain = (volPercent / 100.0f) * 0.72f;
      if (info.channels == 2) {
        for (int i = 0; i < samples; i++) {
          int32_t m = ((int32_t)pcmBuf[i * 2] + (int32_t)pcmBuf[i * 2 + 1]) >> 1;
          monoOut[i] = (int16_t)(m * gain);
        }
      } else {
        for (int i = 0; i < samples; i++) monoOut[i] = (int16_t)(pcmBuf[i] * gain);
      }
      i2s.write((uint8_t*)monoOut, samples * sizeof(int16_t));
    }
  }
}

void playWAVFile(File& f) {
  uint8_t hdr[44];
  int sr = 16000;
  if (f.read(hdr, 44) == 44) {
    uint32_t rate = hdr[24] | (hdr[25] << 8) | (hdr[26] << 16) | (hdr[27] << 24);
    if (rate >= 8000 && rate <= 48000) sr = rate;
  }
  setI2SRate(sr);
  while (f.available() && !stopReq && !hasNewPlayReq()) {
    if (isPaused) {
      memset(monoOut, 0, 512 * sizeof(int16_t));
      i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      vTaskDelay(pdMS_TO_TICKS(30));
      continue;
    }
    size_t n = f.read((uint8_t*)monoOut, 512 * sizeof(int16_t));
    if (n == 0) break;
    float gain = (volPercent / 100.0f) * 0.72f;
    for (size_t i = 0; i < n / 2; i++) monoOut[i] = (int16_t)(monoOut[i] * gain);
    i2s.write((uint8_t*)monoOut, n);
  }
}

void playTestBeep() {
  setI2SRate(44100);
  const int sr = 44100, total = sr / 4;
  int16_t b[256];
  int done = 0;
  float gain = (volPercent / 100.0f) * 8000.0f;
  while (done < total) {
    int n = min(256, total - done);
    for (int i = 0; i < n; i++) {
      int idx = done + i;
      float env = (idx < 400) ? (idx / 400.0f) : ((idx > total - 800) ? max(0.0f, (total - idx) / 800.0f) : 1.0f);
      b[i] = (int16_t)(sinf(2.0f * PI * 880.0f * idx / sr) * env * gain);
    }
    i2s.write((uint8_t*)b, n * sizeof(int16_t));
    done += n;
  }
  memset(b, 0, sizeof(b));
  i2s.write((uint8_t*)b, sizeof(b));
}

// -------------------- 播放 Wi-Fi 网络电台 (128KB PSRAM 抗抖动大缓冲 + 静音防抽风) --------------------
void playRadioStream(const String& url) {
  if (WiFi.status() != WL_CONNECTED) return;
  mp3dec_init(&mp3d);

  HTTPClient http;
  WiFiClient plainClient;
  WiFiClientSecure secClient;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);

  bool ok = false;
  if (url.startsWith("https://")) {
    secClient.setInsecure();
    ok = http.begin(secClient, url);
  } else {
    ok = http.begin(plainClient, url);
  }
  if (!ok) return;

  http.addHeader("User-Agent", "ESP32-LoveTV/1.4");
  int code = http.GET();
  if (code != 200) {
    http.end();
    return;
  }

  // 优先使用 128KB PSRAM 环形大缓冲 (可抗 8 秒跨境网络抖动!)
  const size_t RING_CAP = psramFound() ? (128 * 1024) : 16384;
  uint8_t* ring = psramFound() ? (uint8_t*)ps_malloc(RING_CAP) : nullptr;
  bool ownRing = (ring != nullptr);
  if (!ring) ring = mp3InBuf;

  WiFiClient* stream = http.getStreamPtr();
  size_t rHead = 0, rTail = 0, rCount = 0;
  uint32_t lastDataMs = millis();
  bool buffering = true;
  const size_t PREBUF_BYTES = ownRing ? 24576 : 6144; // 先攒满 24KB 再开声，丝滑不抽风

  auto pushFromNet = [&]() {
    int avail = stream->available();
    while (avail > 0 && rCount < RING_CAP - 512) {
      size_t spaceEnd = RING_CAP - rHead;
      size_t toRead = min((size_t)avail, min(spaceEnd, RING_CAP - rCount));
      toRead = min(toRead, (size_t)4096);
      size_t r = stream->readBytes(ring + rHead, toRead);
      if (r == 0) break;
      rHead = (rHead + r) % RING_CAP;
      rCount += r;
      avail -= r;
      lastDataMs = millis();
    }
  };

  auto peekLinear = [&](uint8_t* dst, size_t n) {
    size_t p1 = min(n, RING_CAP - rTail);
    memcpy(dst, ring + rTail, p1);
    if (n > p1) memcpy(dst + p1, ring, n - p1);
  };

  auto consumeRing = [&](size_t n) {
    n = min(n, rCount);
    rTail = (rTail + n) % RING_CAP;
    rCount -= n;
  };

  uint8_t frameWin[4096];
  while (!stopReq && !hasNewPlayReq()) {
    pushFromNet();

    if (isPaused) {
      memset(monoOut, 0, 512 * sizeof(int16_t));
      i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      vTaskDelay(pdMS_TO_TICKS(30));
      lastDataMs = millis();
      continue;
    }

    if (buffering) {
      // 缓冲期间输出静音，彻底消除喇叭“抽风”杂音！
      memset(monoOut, 0, 256 * sizeof(int16_t));
      if (currentSampleRate != 0) i2s.write((uint8_t*)monoOut, 256 * sizeof(int16_t));
      audioLevel = 0;
      if (rCount >= PREBUF_BYTES) { buffering = false; continue; }
      if (!http.connected() && rCount < 2048) break;
      if (millis() - lastDataMs > 12000) break;
      vTaskDelay(pdMS_TO_TICKS(15));
      continue;
    }

    if (rCount < 2048) {
      if (!http.connected()) break;
      buffering = true;
      continue;
    }

    size_t winLen = min((size_t)sizeof(frameWin), rCount);
    peekLinear(frameWin, winLen);

    mp3dec_frame_info_t info;
    int samples = mp3dec_decode_frame(&mp3d, frameWin, (int)winLen, pcmBuf, &info);
    if (info.frame_bytes > 0) {
      consumeRing(info.frame_bytes);
    } else {
      // 精准查找下一个 MP3 帧同步头 0xFF 0xE0
      size_t skip = 1;
      while (skip + 1 < winLen && !(frameWin[skip] == 0xFF && (frameWin[skip + 1] & 0xE0) == 0xE0)) skip++;
      consumeRing(skip);
      continue;
    }

    if (samples > 0) {
      setI2SRate(info.hz);
      float gain = (volPercent / 100.0f) * 0.72f;
      int32_t peak = 0;
      if (info.channels == 2) {
        for (int i = 0; i < samples; i++) {
          int32_t m = ((int32_t)pcmBuf[i * 2] + (int32_t)pcmBuf[i * 2 + 1]) >> 1;
          int32_t a = abs(m); if (a > peak) peak = a;
          monoOut[i] = (int16_t)(m * gain);
        }
      } else {
        for (int i = 0; i < samples; i++) {
          int32_t a = abs((int32_t)pcmBuf[i]); if (a > peak) peak = a;
          monoOut[i] = (int16_t)(pcmBuf[i] * gain);
        }
      }
      int lvl = constrain((int)(peak * 115 / 32767), 0, 100);
      audioLevel = (audioLevel * 2 + lvl * 3) / 5;
      i2s.write((uint8_t*)monoOut, samples * sizeof(int16_t));
    }
  }

  if (ownRing) free(ring);
  http.end();
}

// -------------------- 直接从 PSRAM 内存块零卡顿解码播放整首 MP3 --------------------
void playMP3Buffer(const uint8_t* buf, size_t len) {
  if (!buf || len < 128) return;
  mp3dec_init(&mp3d);
  size_t pos = 0;
  if (len >= 10 && buf[0] == 'I' && buf[1] == 'D' && buf[2] == '3') {
    uint32_t tagSize = ((buf[6] & 0x7F) << 21) | ((buf[7] & 0x7F) << 14) |
                       ((buf[8] & 0x7F) << 7)  |  (buf[9] & 0x7F);
    pos = min(len, (size_t)(10 + tagSize));
  }
  while (pos < len && !stopReq && !hasNewPlayReq()) {
    if (isPaused) {
      memset(monoOut, 0, 512 * sizeof(int16_t));
      i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      vTaskDelay(pdMS_TO_TICKS(30));
      continue;
    }
    mp3dec_frame_info_t info;
    int avail = (int)min((size_t)8192, len - pos);
    int samples = mp3dec_decode_frame(&mp3d, buf + pos, avail, pcmBuf, &info);
    if (info.frame_bytes > 0) pos += info.frame_bytes;
    else break;
    if (samples > 0) {
      setI2SRate(info.hz);
      float gain = (volPercent / 100.0f) * 0.72f;
      int32_t peak = 0;
      if (info.channels == 2) {
        for (int i = 0; i < samples; i++) {
          int32_t m = ((int32_t)pcmBuf[i * 2] + (int32_t)pcmBuf[i * 2 + 1]) >> 1;
          int32_t a = abs(m); if (a > peak) peak = a;
          monoOut[i] = (int16_t)(m * gain);
        }
      } else {
        for (int i = 0; i < samples; i++) {
          int32_t a = abs((int32_t)pcmBuf[i]); if (a > peak) peak = a;
          monoOut[i] = (int16_t)(pcmBuf[i] * gain);
        }
      }
      int lvl = constrain((int)(peak * 115 / 32767), 0, 100);
      audioLevel = (audioLevel * 2 + lvl * 3) / 5;
      i2s.write((uint8_t*)monoOut, samples * sizeof(int16_t));
    }
  }
}

// -------------------- Core 1 独立音频任务 (支持自动连播 + PSRAM云端直推 + 电台) --------------------
void audioTask(void* param) {
  for (;;) {
    if (beepReq) {
      beepReq = false;
      playTestBeep();
    }

    String target = "";
    String rUrl   = "";
    String rTitle = "";
    uint8_t* mBuf = nullptr;
    size_t   mLen = 0;
    String   mTitle = "";
    xSemaphoreTake(audioMutex, portMAX_DELAY);
    if (memPlayReady && memPlayBuf != nullptr) {
      mBuf = memPlayBuf; mLen = memPlayLen; mTitle = memPlayTitle;
      memPlayBuf = nullptr; memPlayLen = 0; memPlayReady = false;
      stopReq = false; isPaused = false;
    } else if (playReqUrl.length() > 0) {
      rUrl = playReqUrl; rTitle = playReqTitle;
      playReqUrl = ""; playReqTitle = "";
      stopReq = false; isPaused = false;
    } else if (playReqTrack.length() > 0) {
      target = playReqTrack;
      playReqTrack = "";
      stopReq = false; isPaused = false;
    }
    xSemaphoreGive(audioMutex);

    if (mBuf != nullptr) {
      currentTrack = "RADIO";
      currentRadioTitle = mTitle;
      isPlaying = true;
      playMP3Buffer(mBuf, mLen);
      free(mBuf);
      memset(monoOut, 0, 512 * sizeof(int16_t));
      if (currentSampleRate != 0) i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      isPlaying = false; isPaused = false; audioLevel = 0;
      if (stopReq) { currentTrack = ""; currentRadioTitle = ""; }
      continue;
    }

    if (rUrl.length() > 0) {
      currentTrack = "RADIO";
      currentRadioTitle = rTitle;
      isPlaying = true;
      playRadioStream(rUrl);
      memset(monoOut, 0, 512 * sizeof(int16_t));
      if (currentSampleRate != 0) i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
      isPlaying = false; isPaused = false; audioLevel = 0;
      if (stopReq) { currentTrack = ""; currentRadioTitle = ""; }
      continue;
    }

    if (target.length() == 0) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }

    String fullPath = "/music/" + target;
    File f = storage->open(fullPath, "r");
    if (!f) continue;

    currentTrack = target;
    currentRadioTitle = "";
    isPlaying = true;

    String lower = target;
    lower.toLowerCase();
    if (lower.endsWith(".mp3")) playMP3File(f);
    else                        playWAVFile(f);

    f.close();
    memset(monoOut, 0, 512 * sizeof(int16_t));
    if (currentSampleRate != 0) i2s.write((uint8_t*)monoOut, 512 * sizeof(int16_t));
    isPlaying = false;
    isPaused = false;
    audioLevel = 0;

    bool naturalEnd = (!stopReq && !hasNewPlayReq());
    if (stopReq) currentTrack = "";
    else if (naturalEnd && playMode != "once" && !musicFiles.empty()) {
      playNextTrack(0);
    } else if (naturalEnd && playMode == "once") {
      currentTrack = "";
    }
  }
}

// -------------------- 免费实时天气同步 (Open-Meteo，免 API Key) --------------------
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  String lat = prefs.getString("wLat", "31.23");
  String lon = prefs.getString("wLon", "121.47");
  weatherCity = prefs.getString("wCity", "Shanghai");

  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + lat +
               "&longitude=" + lon + "&current=temperature_2m,weather_code";
  HTTPClient http;
  http.setTimeout(5000);
  if (http.begin(url)) {
    if (http.GET() == 200) {
      String body = http.getString();
      int ci = body.indexOf("\"current\"");
      if (ci > 0) {
        int ti = body.indexOf("\"temperature_2m\":", ci);
        int wi = body.indexOf("\"weather_code\":", ci);
        if (ti > 0) weatherTemp = body.substring(ti + 17).toFloat();
        if (wi > 0) weatherCode = body.substring(wi + 15).toInt();
        tvDirty = true;
      }
    }
    http.end();
  }
  lastWeatherMs = millis();
}

// -------------------- 存储与目录缓存 --------------------
void initStorage() {
  if (FFat.begin(true)) {
    storage = &FFat; usingFFat = true;
  } else if (LittleFS.begin(true)) {
    storage = &LittleFS; usingFFat = false;
  } else return;
  if (!storage->exists("/music"))  storage->mkdir("/music");
  if (!storage->exists("/photos")) storage->mkdir("/photos");
}

String listDirJson(const char* path, bool isMusic) {
  if (isMusic) musicFiles.clear();
  String out = "[";
  File dir = storage->open(path);
  if (dir && dir.isDirectory()) {
    File f = dir.openNextFile();
    bool first = true;
    while (f) {
      if (!f.isDirectory()) {
        String name = String(f.name());
        int slash = name.lastIndexOf('/');
        if (slash >= 0) name = name.substring(slash + 1);
        if (isMusic) musicFiles.push_back(name);
        if (!first) out += ",";
        first = false;
        out += "{\"name\":\"" + jsonEsc(name) + "\",\"kb\":" + String((f.size() + 1023) / 1024);
        if (isMusic) out += ",\"title\":\"" + jsonEsc(lookupSongTitle(name)) + "\"";
        out += "}";
      }
      f = dir.openNextFile();
    }
  }
  out += "]";
  return out;
}

void refreshDirCache() {
  if (!storage) return;
  cachedTotalBytes = usingFFat ? FFat.totalBytes() : LittleFS.totalBytes();
  cachedUsedBytes  = usingFFat ? FFat.usedBytes()  : LittleFS.usedBytes();
  cachedMusicJson  = listDirJson("/music", true);
  cachedPhotosJson = listDirJson("/photos", false);
}

// -------------------- HTTP API 路由 --------------------
void setupWebRoutes() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });

  server.on("/api/status", HTTP_GET, []() {
    String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    int flashPct = (cachedTotalBytes > 0) ? (int)((cachedUsedBytes * 100ULL) / cachedTotalBytes) : 0;
    uint32_t heapTot = ESP.getHeapSize(), heapFree = ESP.getFreeHeap();
    int heapPct = (heapTot > 0) ? (int)(((heapTot - heapFree) * 100ULL) / heapTot) : 0;
    String tTitle = (currentTrack == "RADIO") ? currentRadioTitle : (currentTrack.length() ? lookupSongTitle(currentTrack) : "");

    String json = "{";
    json += "\"ver\":\"" + String(FW_VER) + "\",";
    json += "\"fsType\":\"" + String(usingFFat ? "FFat" : "LittleFS") + "\",";
    json += "\"totalMB\":\"" + String(cachedTotalBytes / 1048576.0f, 2) + "\",";
    json += "\"usedMB\":\"" + String(cachedUsedBytes / 1048576.0f, 2) + "\",";
    json += "\"flashPct\":" + String(flashPct) + ",";
    json += "\"heapPct\":" + String(heapPct) + ",";
    json += "\"uptimeSec\":" + String(millis() / 1000) + ",";
    json += "\"rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + ",";
    json += "\"ip\":\"" + ip + "\",";
    json += "\"playing\":" + String(isPlaying ? "true" : "false") + ",";
    json += "\"paused\":" + String(isPaused ? "true" : "false") + ",";
    json += "\"track\":\"" + jsonEsc(currentTrack) + "\",";
    json += "\"trackTitle\":\"" + jsonEsc(tTitle) + "\",";
    json += "\"vol\":" + String(volPercent) + ",";
    json += "\"playMode\":\"" + playMode + "\",";
    json += "\"channel\":" + String(tvChannel) + ",";
    json += "\"knobMode\":" + String(knobMode) + ",";
    json += "\"brightness\":" + String(tvBrightness) + ",";
    json += "\"nightMode\":" + String(tvNightMode ? "true" : "false") + ",";
    json += "\"screenOff\":" + String(tvScreenOff ? "true" : "false") + ",";
    json += "\"slideSec\":" + String(slideSec) + ",";
    json += "\"trans\":" + String(tvTransStyle) + ",";
    json += "\"weatherTemp\":" + String(weatherTemp, 1) + ",";
    json += "\"weatherCode\":" + String(weatherCode) + ",";
    json += "\"weatherCity\":\"" + jsonEsc(weatherCity) + "\",";
    json += "\"loveDate\":\"" + jsonEsc(prefs.getString("loveDate", "2024-05-20")) + "\",";
    json += "\"loveNote\":\"" + jsonEsc(prefs.getString("loveNote", "你是我最特别的人")) + "\",";
    json += "\"otaUrl\":\"" + jsonEsc(prefs.getString("otaUrl", DEFAULT_OTA_URL)) + "\",";
    json += "\"musicApi\":\"" + jsonEsc(prefs.getString("musicApi", DEFAULT_MUSIC_API)) + "\",";
    json += "\"music\":" + cachedMusicJson + ",";
    json += "\"photos\":" + cachedPhotosJson;
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/api/play", HTTP_GET, []() {
    queueTrack(server.arg("f"));
    if (tvChannel != 2) tvDirty = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/radio", HTTP_GET, []() {
    String u = server.arg("url"), n = server.arg("name");
    if (u.length() < 8) { server.send(400, "text/plain", "BAD_URL"); return; }
    prefs.putString("lastRadio", u);
    queueRadio(u, n);
    if (tvChannel != 2) tvDirty = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/musicapi", HTTP_GET, []() {
    prefs.putString("musicApi", server.arg("url"));
    server.send(200, "text/plain", "OK");
  });

  // 浏览器代拉云端 MP3 直推 8MB PSRAM 零卡顿播放 (不写 Flash!)
  server.on("/api/playmem", HTTP_POST,
    []() { server.send(200, "text/plain", "OK"); },
    []() {
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        stopReq = true;
        if (memUploadBuf) { free(memUploadBuf); memUploadBuf = nullptr; }
        size_t want = (size_t)server.arg("size").toInt();
        memUploadCap = constrain(want > 0 ? want + 4096 : (size_t)(512 * 1024), (size_t)(64 * 1024), (size_t)(6 * 1024 * 1024));
        memUploadBuf = psramFound() ? (uint8_t*)ps_malloc(memUploadCap) : nullptr;
        memUploadLen = 0;
        memUploadTitle = server.arg("title");
        if (memUploadTitle.length() == 0) memUploadTitle = "云端歌曲";
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (memUploadBuf) {
          if (memUploadLen + up.currentSize > memUploadCap && memUploadCap < 6 * 1024 * 1024) {
            size_t newCap = min((size_t)(6 * 1024 * 1024), max(memUploadCap + 512 * 1024, memUploadLen + up.currentSize));
            uint8_t* nb = (uint8_t*)ps_realloc(memUploadBuf, newCap);
            if (nb) { memUploadBuf = nb; memUploadCap = newCap; }
          }
          if (memUploadLen + up.currentSize <= memUploadCap) {
            memcpy(memUploadBuf + memUploadLen, up.buf, up.currentSize);
            memUploadLen += up.currentSize;
          }
        }
      } else if (up.status == UPLOAD_FILE_END) {
        if (memUploadBuf && memUploadLen > 1024) {
          xSemaphoreTake(audioMutex, portMAX_DELAY);
          if (memPlayBuf) free(memPlayBuf);
          memPlayBuf   = memUploadBuf;
          memPlayLen   = memUploadLen;
          memPlayTitle = memUploadTitle;
          memPlayReady = true;
          playReqTrack = "";
          playReqUrl   = "";
          stopReq      = false;
          isPaused     = false;
          xSemaphoreGive(audioMutex);
          memUploadBuf = nullptr;
          memUploadLen = 0;
        } else if (memUploadBuf) {
          free(memUploadBuf); memUploadBuf = nullptr; memUploadLen = 0;
        }
      }
    }
  );

  server.on("/api/ctrl", HTTP_GET, []() {
    String a = server.arg("a");
    if (a == "toggle") {
      if (isPlaying) isPaused = !isPaused;
      else if (!musicFiles.empty()) queueTrack(musicFiles[0]);
    } else if (a == "stop") stopReq = true;
    else if (a == "next") playNextTrack(1);
    else if (a == "prev") playNextTrack(-1);
    else if (a == "beep") { stopReq = true; beepReq = true; }
    if (tvChannel != 2) tvDirty = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/vol", HTTP_GET, []() {
    volPercent = constrain(server.arg("v").toInt(), 0, 100);
    prefs.putInt("vol", volPercent);
    showOSD("VOL " + String(volPercent) + "%", volPercent);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/mode", HTTP_GET, []() {
    String m = server.arg("m");
    if (m == "seq" || m == "rand" || m == "one" || m == "once") {
      playMode = m;
      prefs.putString("playMode", playMode);
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/tv", HTTP_GET, []() {
    if (server.hasArg("ch")) {
      tvChannel = constrain(server.arg("ch").toInt(), 0, 3);
      tvStaticReq = true;
      tvDirty = true;
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/display", HTTP_GET, []() {
    if (server.hasArg("bri")) {
      tvBrightness = constrain(server.arg("bri").toInt(), 10, 100);
      nightOverride = true;
      prefs.putInt("bri", tvBrightness);
      showOSD("BRI " + String(tvBrightness) + "%", tvBrightness);
    }
    if (server.hasArg("night")) {
      tvNightMode = (server.arg("night").toInt() != 0);
      nightOverride = false;
      prefs.putBool("night", tvNightMode);
    }
    if (server.hasArg("off")) {
      tvScreenOff = (server.arg("off").toInt() != 0);
    }
    if (server.hasArg("knob")) {
      knobMode = constrain(server.arg("knob").toInt(), 0, 4);
      prefs.putInt("knobMode", knobMode);
      static const char* MTXT[5] = {"MODE: CH", "MODE: PIC", "MODE: VOL", "MODE: BRI", "MODE: SONG"};
      if (tvChannel == 2 && !tvScreenOff) drawClockTopRightStatus();
      if (!tvScreenOff) showOSD(MTXT[knobMode], -1, 1800);
    }
    if (server.hasArg("slide")) {
      slideSec = constrain(server.arg("slide").toInt(), 0, 300);
      prefs.putInt("slideSec", slideSec);
    }
    if (server.hasArg("trans")) {
      tvTransStyle = constrain(server.arg("trans").toInt(), 0, 6);
      prefs.putInt("trans", tvTransStyle);
    }
    if (server.hasArg("reinit")) {
      tftInit();
      tvDirty = true;
    }
    applyBacklight();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/weather", HTTP_GET, []() {
    if (server.hasArg("city")) prefs.putString("wCity", server.arg("city"));
    if (server.hasArg("lat"))  prefs.putString("wLat",  server.arg("lat"));
    if (server.hasArg("lon"))  prefs.putString("wLon",  server.arg("lon"));
    weatherFetchReq = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/rename", HTTP_GET, []() {
    String f = server.arg("f"), t = server.arg("t");
    if (f.length() > 0 && t.length() > 0) {
      saveSongTitle(f, t);
      refreshDirCache();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/del", HTTP_GET, []() {
    String p = server.arg("p");
    if (p.startsWith("/music/") || p.startsWith("/photos/")) {
      if (isPlaying && p == "/music/" + currentTrack) { stopReq = true; delay(80); }
      storage->remove(p);
      refreshDirCache();
      tvDirty = true;
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/file", HTTP_GET, []() {
    String p = server.arg("p");
    if (!storage->exists(p)) { server.send(404, "text/plain", "Not Found"); return; }
    File f = storage->open(p, "r");
    server.streamFile(f, p.endsWith(".jpg") ? "image/jpeg" : "application/octet-stream");
    f.close();
  });

  server.on("/api/upload", HTTP_POST,
    []() { server.send(200, "text/plain", "OK"); },
    []() {
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        String dir = server.arg("dir");
        if (dir != "/music" && dir != "/photos") dir = "/music";
        uploadMusicFile  = (dir == "/music") ? up.filename : "";
        uploadMusicTitle = server.arg("title");
        uploadFile = storage->open(dir + "/" + up.filename, "w");
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (uploadFile) uploadFile.write(up.buf, up.currentSize);
      } else if (up.status == UPLOAD_FILE_END) {
        if (uploadFile) uploadFile.close();
        if (uploadMusicFile.length() > 0 && uploadMusicTitle.length() > 0) {
          saveSongTitle(uploadMusicFile, uploadMusicTitle);
        }
        refreshDirCache();
        tvDirty = true;
      }
    }
  );

  server.on("/api/love", HTTP_GET, []() {
    prefs.putString("loveDate", server.arg("d"));
    prefs.putString("loveNote", server.arg("n"));
    tvDirty = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/wifi/scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks(false, false);
    String out = "[", seen = "|";
    bool first = true;
    for (int i = 0; i < n; i++) {
      String s = WiFi.SSID(i);
      if (s.length() == 0 || seen.indexOf("|" + s + "|") >= 0) continue;
      seen += s + "|";
      if (!first) out += ",";
      first = false;
      out += "{\"ssid\":\"" + jsonEsc(s) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
             ",\"lock\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true") + "}";
    }
    WiFi.scanDelete();
    out += "]";
    server.send(200, "application/json", out);
  });

  server.on("/api/wifi", HTTP_GET, []() {
    prefs.putString("ssid", server.arg("s"));
    prefs.putString("pass", server.arg("p"));
    server.send(200, "text/plain", "OK");
    delay(400);
    ESP.restart();
  });

  server.on("/api/ota/check", HTTP_GET, []() {
    String url = server.arg("url");
    if (url.length() > 0) prefs.putString("otaUrl", url);
    else url = prefs.getString("otaUrl", DEFAULT_OTA_URL);
    if (WiFi.status() != WL_CONNECTED) {
      server.send(200, "application/json", "{\"ok\":false,\"err\":\"请先连接家里 Wi-Fi\"}");
      return;
    }
    WiFiClientSecure client; client.setInsecure();
    HTTPClient http; http.setTimeout(8000);
    if (!http.begin(client, url)) { server.send(200, "application/json", "{\"ok\":false,\"err\":\"地址无效\"}"); return; }
    int code = http.GET();
    if (code != 200) { http.end(); server.send(200, "application/json", "{\"ok\":false,\"err\":\"HTTP " + String(code) + "\"}"); return; }
    String body = http.getString(); http.end();

    auto pick = [&](const char* key) -> String {
      String pat = String("\"") + key + "\"";
      int k = body.indexOf(pat); if (k < 0) return "";
      int c = body.indexOf(':', k + pat.length());
      int q1 = body.indexOf('"', c + 1), q2 = body.indexOf('"', q1 + 1);
      return (q1 > 0 && q2 > q1) ? body.substring(q1 + 1, q2) : "";
    };
    String rVer = pick("version"), bUrl = pick("url"), notes = pick("notes");
    bool hasUpd = (rVer.length() > 0 && rVer != String(FW_VER) && bUrl.length() > 8);
    server.send(200, "application/json",
      "{\"ok\":true,\"current\":\"" + String(FW_VER) + "\",\"remote\":\"" + rVer +
      "\",\"hasUpdate\":" + String(hasUpd ? "true" : "false") +
      ",\"binUrl\":\"" + bUrl + "\",\"notes\":\"" + jsonEsc(notes) + "\"}");
  });

  server.on("/api/ota/cloud", HTTP_POST, []() {
    String binUrl = server.arg("url");
    if (binUrl.length() < 8) { server.send(400, "text/plain", "NO_URL"); return; }
    pendingCloudOtaUrl = binUrl;
    stopReq = true;
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "STARTING");
  });

  server.on("/api/ota", HTTP_POST,
    []() {
      bool ok = !Update.hasError();
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", ok ? "OK" : "FAIL");
      delay(800);
      if (ok) ESP.restart();
    },
    []() {
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) { stopReq = true; Update.begin(UPDATE_SIZE_UNKNOWN); }
      else if (up.status == UPLOAD_FILE_WRITE) Update.write(up.buf, up.currentSize);
      else if (up.status == UPLOAD_FILE_END) Update.end(true);
    }
  );
}

// -------------------- 旋钮 / K0 三合一 / OSD 自动隐藏 / 渲染循环 --------------------
void tvLoopTick() {
  static int encAcc = 0;
  static bool encHeldUsedForVol = false;
  static bool lastEncBtn = HIGH;
  static uint32_t encLastClickMs = 0;
  static bool encWaitSecond = false;

  static bool lastK0 = HIGH;
  static uint32_t k0DownMs = 0;
  static bool k0LongFired = false;
  static uint32_t k0LastClickMs = 0;
  static bool k0WaitSecond = false;

  static uint32_t lastBlkChkMs = 0;
  static uint32_t lastVisMs    = 0;
  static uint32_t lastChSwMs   = 0;
  static uint32_t lastOsdDrawMs = 0;
  static bool     osdPendingBar = false;
  static int      osdPendingKind = 0; // 1=VOL, 2=BRI

  uint32_t now = millis();

  // 1) 定期应用 PWM 背光与夜间模式
  if (now - lastBlkChkMs > 5000) {
    lastBlkChkMs = now;
    applyBacklight();
  }

  // 2) EC11 大旋钮旋转：0=切台 / 1=翻相册 / 2=音量 / 3=亮度 / 4=切歌(左右拧上下首)
  bool encDown = (digitalRead(ENC_PUSH) == LOW);
  portENTER_CRITICAL(&encMux); int d = encDelta; encDelta = 0; portEXIT_CRITICAL(&encMux);
  if (d != 0) {
    encAcc += d;
    bool isDiscrete = (!encDown && (knobMode == 0 || knobMode == 1 || knobMode == 4));
    int thresh = isDiscrete ? 4 : 2;
    int steps = 0;
    while (encAcc >= thresh)  { encAcc -= thresh; steps++; }
    while (encAcc <= -thresh) { encAcc += thresh; steps--; }
    if (steps != 0) {
      if (tvScreenOff) { tvScreenOff = false; applyBacklight(); }
      if (encDown || knobMode == 2) {
        if (encDown) encHeldUsedForVol = true;
        volPercent = constrain(volPercent + steps * 4, 0, 100);
        volSavePending = true;
        volLastAdjMs = now;
        osdPendingBar = true;
        osdPendingKind = 1;
      } else if (knobMode == 3) {
        tvBrightness = constrain(tvBrightness + steps * 5, 10, 100);
        nightOverride = true;
        applyBacklight();
        briSavePending = true;
        briLastAdjMs = now;
        osdPendingBar = true;
        osdPendingKind = 2;
      } else if (knobMode == 4) {
        // 切歌模式：右拧下一首，左拧上一首，450ms 防连跳
        encAcc = 0;
        if (now - lastChSwMs > 450) {
          lastChSwMs = now;
          playNextTrack(steps > 0 ? 1 : -1);
          showOSD(steps > 0 ? "NEXT SONG" : "PREV SONG", -1, 1800);
        }
      } else if (knobMode == 1) {
        encAcc = 0;
        if (now - lastChSwMs > 320) {
          lastChSwMs = now;
          photoIdx += (steps > 0 ? 1 : -1);
          tvChannel = 0;
          tvDirty = true;
          lastSlideMs = now;
        }
      } else {
        encAcc = 0;
        if (now - lastChSwMs > 450) {
          lastChSwMs = now;
          tvChannel = (tvChannel + (steps > 0 ? 1 : 3)) % 4;
          tvStaticReq = true;
          tvDirty = true;
        }
      }
    }
  }

  // 节流刷新 OSD 进度条 (最高 ~16fps，狂拧旋钮时音量瞬时变化且彻底不堵 SPI)
  if (osdPendingBar && now - lastOsdDrawMs >= 60) {
    osdPendingBar = false;
    lastOsdDrawMs = now;
    if (osdPendingKind == 1) {
      char vb[12]; snprintf(vb, sizeof(vb), "VOL %3d%%", volPercent);
      showOSD(vb, volPercent);
    } else if (osdPendingKind == 2) {
      char bb[12]; snprintf(bb, sizeof(bb), "BRI %3d%%", tvBrightness);
      showOSD(bb, tvBrightness);
    }
  }

  if (volSavePending && now - volLastAdjMs > 900) {
    volSavePending = false;
    prefs.putInt("vol", volPercent);
  }
  if (briSavePending && now - briLastAdjMs > 900) {
    briSavePending = false;
    prefs.putInt("bri", tvBrightness);
  }
  if (knobSavePending && now - knobLastAdjMs > 1200) {
    knobSavePending = false;
    prefs.putInt("knobMode", knobMode);
  }

  // 3) EC11 短按：顺次切换 5 大模式 (加 35ms 硬件消抖，杜绝按键弹跳吞事件)
  static uint32_t encEdgeMs = 0;
  if (lastEncBtn == HIGH && encDown && now - encEdgeMs > 35) {
    encEdgeMs = now;
    encHeldUsedForVol = false;
    lastEncBtn = LOW;
  } else if (lastEncBtn == LOW && !encDown && now - encEdgeMs > 35) {
    encEdgeMs = now;
    lastEncBtn = HIGH;
    if (!encHeldUsedForVol) {
      if (tvScreenOff) {
        tvScreenOff = false; applyBacklight();
      } else if (encWaitSecond && now - encLastClickMs < 320) {
        encWaitSecond = false;
        if (knobMode == 4) {
          // 切歌模式下双击旋钮：一键切换循环模式 (列表循环 -> 单曲循环 -> 随机 -> 单次)
          if      (playMode == "seq")  { playMode = "one";  showOSD("LOOP: ONE",  -1, 1800); }
          else if (playMode == "one")  { playMode = "rand"; showOSD("LOOP: RAND", -1, 1800); }
          else if (playMode == "rand") { playMode = "once"; showOSD("LOOP: ONCE", -1, 1800); }
          else                         { playMode = "seq";  showOSD("LOOP: SEQ",  -1, 1800); }
          prefs.putString("playMode", playMode);
        } else {
          if (tvChannel == 0) { photoIdx++; tvDirty = true; lastSlideMs = now; }
        }
      } else {
        encWaitSecond = true;
        encLastClickMs = now;
      }
    }
  }

  if (encWaitSecond && now - encLastClickMs >= 320) {
    encWaitSecond = false;
    osdPendingBar = false;
    encAcc = 0;
    knobMode = (knobMode + 1) % 5;
    knobSavePending = true;
    knobLastAdjMs = now;
    static const char* MTXT[5] = {"MODE: CH", "MODE: PIC", "MODE: VOL", "MODE: BRI", "MODE: SONG"};
    if (tvChannel == 2 && !tvScreenOff) drawClockTopRightStatus();
    showOSD(MTXT[knobMode], -1, 1800);
  }

  // 4) K0 黑键三合一：单击=播放/暂停，双击=下一首，长按>=900ms=息屏/亮屏
  bool k0Down = (digitalRead(BTN_K0) == LOW);
  if (lastK0 == HIGH && k0Down) {
    k0DownMs = now; k0LongFired = false;
  } else if (k0Down && !k0LongFired && now - k0DownMs >= 900) {
    k0LongFired = true;
    k0WaitSecond = false;
    tvScreenOff = !tvScreenOff;
    applyBacklight();
    if (!tvScreenOff) showOSD("WAKE UP", -1, 1600);
  } else if (lastK0 == LOW && !k0Down && !k0LongFired) {
    if (tvScreenOff) {
      tvScreenOff = false; applyBacklight();
    } else if (k0WaitSecond && now - k0LastClickMs < 380) {
      k0WaitSecond = false;
      playNextTrack(1);
      showOSD("NEXT SONG", -1, 2000);
    } else {
      k0WaitSecond = true;
      k0LastClickMs = now;
    }
  }
  lastK0 = k0Down ? LOW : HIGH;

  if (k0WaitSecond && now - k0LastClickMs >= 380) {
    k0WaitSecond = false;
    if (isPlaying) {
      isPaused = !isPaused;
      showOSD(isPaused ? "PAUSED" : "PLAYING", -1, 1800);
    } else if (!musicFiles.empty()) {
      queueTrack(musicFiles[0]);
      showOSD("PLAYING", -1, 1800);
    }
  }

  // 5) OSD 自动隐藏：时钟页仅局部修复底部音响底座，彻底消除残影与黑闪！
  if (osdActive && now > osdUntilMs) {
    osdActive = false;
    osdBarPct = -1;
    if (tvChannel == 2 && !tvScreenOff) {
      String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
      renderClockChannel(false, ip, isPlaying && !isPaused, volPercent, audioLevel, true);
    } else {
      tvDirty = true;
    }
  }

  // 6) 屏幕渲染与动画刷新
  if (tvScreenOff) return;
  String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  bool playingNow = (isPlaying && !isPaused);

  if (tvDirty) {
    tvDirty = false;
    bool showChBadge = tvStaticReq;
    if (tvStaticReq) {
      tvStaticReq = false;
      tftDrawStaticTransition();
    }
    if      (tvChannel == 0) { renderPhotoChannel(storage); lastSlideMs = now; }
    else if (tvChannel == 1) { renderLoveDaysChannel(prefs.getString("loveDate", "2024-05-20"), ip); }
    else if (tvChannel == 2) { renderClockChannel(true, ip, playingNow, volPercent, audioLevel); lastClockMs = now; }
    else if (tvChannel == 3) { renderFireworkFrame(true); lastAnimMs = now; }

    if (showChBadge) {
      char b[10]; snprintf(b, sizeof(b), "CH 0%d", tvChannel + 1);
      showOSD(b, -1, 2600);
    }
  } else {
    if (tvChannel == 0 && !osdActive && slideSec > 0 && now - lastSlideMs > (uint32_t)slideSec * 1000UL) {
      photoIdx++;
      renderPhotoChannel(storage);
      lastSlideMs = now;
    } else if (tvChannel == 2) {
      bool bottomBarBlocking = osdActive;
      if (now - lastClockMs > 1000) {
        renderClockChannel(false, ip, playingNow, volPercent, audioLevel);
        lastClockMs = now;
      } else if (playingNow && !bottomBarBlocking && now - lastVisMs > 85) {
        drawAudioVisualizer(true, audioLevel);
        lastVisMs = now;
      }
    } else if (tvChannel == 3 && !osdActive && now - lastAnimMs > 140) {
      renderFireworkFrame(false);
      lastAnimMs = now;
    }
  }
}

void setup() {
  Serial0.begin(115200);
  delay(350);

  prefs.begin("lovetv", false);
  volPercent   = prefs.getInt("vol", 45);
  tvBrightness = prefs.getInt("bri", 85);
  tvNightMode  = prefs.getBool("night", false);
  knobMode     = constrain(prefs.getInt("knobMode", 0), 0, 4);
  slideSec     = constrain(prefs.getInt("slideSec", 10), 0, 300);
  tvTransStyle = constrain(prefs.getInt("trans", 5), 0, 6);
  playMode     = prefs.getString("playMode", "seq");

  initStorage();
  refreshDirCache();
  setI2SRate(44100);

  tftInit();
  tvControlsInit();
  applyBacklight();
  tftDrawText(64, 108, "LOVE TV v1.6.3", C_ROSE, C_DARK, 2);

  audioMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(audioTask, "audioTask", 24576, NULL, 2, NULL, 1);

  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  bool connected = false;
  if (ssid.length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_11dBm); // 降发射功率 87% (100mW->12.5mW)，不干扰桌面 2.4G 键盘/蓝牙且穿墙依然稳
    WiFi.begin(ssid.c_str(), pass.c_str());
    for (int i = 0; i < 24 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    connected = (WiFi.status() == WL_CONNECTED);
  }

  if (connected) {
    MDNS.begin("lovetv");
    configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
    fetchWeather();
  } else {
    WiFi.mode(WIFI_AP_STA);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    WiFi.softAP("LoveTV-Setup");
  }

  setupWebRoutes();
  server.begin();
}

void loop() {
  server.handleClient();
  tvLoopTick();

  // 每 30 分钟或手动触发时拉取实时天气
  if (weatherFetchReq || (WiFi.status() == WL_CONNECTED && millis() - lastWeatherMs > 1800000UL)) {
    weatherFetchReq = false;
    fetchWeather();
  }

  if (pendingCloudOtaUrl.length() > 0) {
    String url = pendingCloudOtaUrl;
    pendingCloudOtaUrl = "";
    delay(300);

    // 亮屏并绘制云端 OTA 实时进度页
    tvScreenOff = false;
    applyBacklight();
    tftFillScreen(C_DARK);
    tftFillRect(16, 16, 288, 208, C_CARD);
    tftFillRect(16, 16, 288, 5, C_PINK);
    tftDrawText(56, 56, "CLOUD OTA UPDATE", C_PINK, C_CARD, 2);
    tftDrawText(64, 90, "DOWNLOADING...", C_CREAM, C_CARD, 2);
    tftFillRect(40, 134, 240, 18, C_DIM);

    static int lastOtaPct = -1;
    lastOtaPct = -1;
    httpUpdate.onProgress([](int cur, int total) {
      if (total <= 0) return;
      int pct = constrain((cur * 100) / total, 0, 100);
      if (pct != lastOtaPct && (pct % 3 == 0 || pct == 100)) {
        lastOtaPct = pct;
        int w = (240 * pct) / 100;
        if (w > 0) tftFillRect(40, 134, w, 18, C_PINK);
        char b[16];
        snprintf(b, sizeof(b), "%3d%%  ", pct);
        tftDrawText(132, 166, b, C_GOLD, C_CARD, 2);
      }
    });

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(30); // 拉长单次读取超时至 30 秒，抗跨境波动
    httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    t_httpUpdate_return ret = httpUpdate.update(client, url);
    if (ret == HTTP_UPDATE_FAILED) {
      tftDrawText(60, 166, "OTA FAILED!     ", C_RED, C_CARD, 2);
      delay(2200);
      tvDirty = true;
    }
  }
  delay(2);
}
