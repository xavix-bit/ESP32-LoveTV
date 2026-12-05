#pragma once
#ifdef ARDUINO
#include <Arduino.h>
#include <FS.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ESP_I2S.h>
#include <math.h>
#include <string>
#include <functional>

#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"

// ============================================================================
// AudioEngine (Deep Module — Candidate 3)
// FreeRTOS command queue + single PCM pipeline (downmix, gain, peak meter, I2S)
// Zero spinlock allocations; vTaskDelay(1) preload yield prevents loop starvation.
// ============================================================================

struct BiquadFilter {
  float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
  float z1 = 0.0f, z2 = 0.0f;

  void reset() { z1 = 0.0f; z2 = 0.0f; }

  void setBypass() {
    b0 = 1.0f; b1 = 0.0f; b2 = 0.0f; a1 = 0.0f; a2 = 0.0f;
    reset();
  }

  void setHighPass(float fs, float fc, float q = 0.707f) {
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0), alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha;
    b0 =  (1.0f + cs) * 0.5f / a0;
    b1 = -(1.0f + cs) / a0;
    b2 =  (1.0f + cs) * 0.5f / a0;
    a1 = (-2.0f * cs) / a0;
    a2 = (1.0f - alpha) / a0;
    reset();
  }

  void setLowPass(float fs, float fc, float q = 0.707f) {
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0), alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha;
    b0 = (1.0f - cs) * 0.5f / a0;
    b1 = (1.0f - cs) / a0;
    b2 = (1.0f - cs) * 0.5f / a0;
    a1 = (-2.0f * cs) / a0;
    a2 = (1.0f - alpha) / a0;
    reset();
  }

  void setPeaking(float fs, float fc, float q, float gainDb) {
    float A = powf(10.0f, gainDb / 40.0f);
    float w0 = 2.0f * (float)M_PI * fc / fs;
    float cs = cosf(w0), sn = sinf(w0), alpha = sn / (2.0f * q);
    float a0 = 1.0f + alpha / A;
    b0 = (1.0f + alpha * A) / a0;
    b1 = (-2.0f * cs) / a0;
    b2 = (1.0f - alpha * A) / a0;
    a1 = (-2.0f * cs) / a0;
    a2 = (1.0f - alpha / A) / a0;
    reset();
  }

  inline float process(float x) {
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

struct AudioStatus {
  bool playing = false;
  bool paused  = false;
  int  level   = 0;
  uint32_t playStartMs = 0;
  std::string track;
  std::string radioTitle;
  bool prefetchReady = false;
  bool prefetching   = false;
  std::string prefetchUrl;
  std::string prefetchTitle;
};

class AudioEngine {
public:
  static constexpr int PIN_LRCLK = 15;
  static constexpr int PIN_BCLK  = 16;
  static constexpr int PIN_DIN   = 17;

  using NextTrackFn = std::function<void(const std::string& curTrack)>;

  void begin(fs::FS* storage, int initialVol, NextTrackFn onNaturalEnd) {
    storage_ = storage;
    volPercent_ = constrain(initialVol, 0, 100);
    onNaturalEnd_ = onNaturalEnd;
    cmdMutex_      = xSemaphoreCreateMutex();
    statusMutex_   = xSemaphoreCreateMutex();
    prefetchMutex_ = xSemaphoreCreateMutex();
    setI2SRate(44100);
    xTaskCreatePinnedToCore(taskEntry, "audioEngine", 24576, this, 2, nullptr, 1);
    xTaskCreatePinnedToCore(prefetchEntry, "audioPrefetch", 12288, this, 1, nullptr, 0);
  }

  void setVolume(int pct) { volPercent_ = constrain(pct, 0, 100); }
  int  volume() const { return volPercent_; }
  void setEqMode(int mode) { eqMode_ = constrain(mode, 0, 3); eqDirty_ = true; }
  int  eqMode() const { return eqMode_; }

  void playFile(const std::string& fname) {
    if (fname.empty() || !cmdMutex_) return;
    xSemaphoreTake(cmdMutex_, portMAX_DELAY);
    reqFile_ = fname;
    reqRawPath_.clear();
    reqRawTitle_.clear();
    reqUrl_.clear();
    if (reqMemBuf_) { free(reqMemBuf_); reqMemBuf_ = nullptr; reqMemLen_ = 0; }
    reqMemReady_ = false;
    stopFlag_ = false;
    paused_ = false;
    xSemaphoreGive(cmdMutex_);
  }

  void playRawPath(const std::string& fullPath, const std::string& displayTitle) {
    if (fullPath.empty() || !cmdMutex_) return;
    xSemaphoreTake(cmdMutex_, portMAX_DELAY);
    reqRawPath_  = fullPath;
    reqRawTitle_ = displayTitle.empty() ? "云端歌曲" : displayTitle;
    reqFile_.clear();
    reqUrl_.clear();
    if (reqMemBuf_) { free(reqMemBuf_); reqMemBuf_ = nullptr; reqMemLen_ = 0; }
    reqMemReady_ = false;
    stopFlag_ = false;
    paused_ = false;
    xSemaphoreGive(cmdMutex_);
  }

  void playRadio(const std::string& url, const std::string& title) {
    if (url.size() < 8 || !cmdMutex_) return;
    xSemaphoreTake(cmdMutex_, portMAX_DELAY);
    reqUrl_ = url;
    reqRadioTitle_ = title.empty() ? "网络电台" : title;
    reqFile_.clear();
    reqRawPath_.clear();
    if (reqMemBuf_) { free(reqMemBuf_); reqMemBuf_ = nullptr; reqMemLen_ = 0; }
    reqMemReady_ = false;
    stopFlag_ = false;
    paused_ = false;
    xSemaphoreGive(cmdMutex_);
  }

  void playMemoryBuffer(uint8_t* psramBuf, size_t len, const std::string& title) {
    if (!psramBuf || len < 128 || !cmdMutex_) { if (psramBuf) free(psramBuf); return; }
    xSemaphoreTake(cmdMutex_, portMAX_DELAY);
    if (reqMemBuf_) free(reqMemBuf_);
    reqMemBuf_   = psramBuf;
    reqMemLen_   = len;
    reqMemTitle_ = title.empty() ? "云端歌曲" : title;
    reqMemReady_ = true;
    reqFile_.clear();
    reqRawPath_.clear();
    reqUrl_.clear();
    stopFlag_ = false;
    paused_ = false;
    xSemaphoreGive(cmdMutex_);
  }

  // 若后台已预缓冲该云端链接，直接 0 延迟交接 PSRAM 指针（或 Flash 缓存）；否则直连流播
  bool playCloudOrPrefetched(const std::string& url, const std::string& title) {
    if (url.size() < 8) return false;
    if (prefetchMutex_) {
      xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
      if (prefetchReady_ && prefetchReadyUrl_ == url) {
        if (prefetchBuf_ && prefetchLen_ > 128) {
          uint8_t* buf = prefetchBuf_;
          size_t len = prefetchLen_;
          prefetchBuf_ = nullptr;
          prefetchLen_ = 0;
          prefetchReady_ = false;
          prefetchReadyUrl_.clear();
          prefetchReadyTitle_.clear();
          xSemaphoreGive(prefetchMutex_);
          playMemoryBuffer(buf, len, title);
          return true;
        }
        if (prefetchInFlash_) {
          prefetchInFlash_ = false;
          prefetchReady_ = false;
          prefetchReadyUrl_.clear();
          prefetchReadyTitle_.clear();
          xSemaphoreGive(prefetchMutex_);
          playRawPath("/_next.mp3", title);
          return true;
        }
      }
      xSemaphoreGive(prefetchMutex_);
    }
    playRadio(url, title);
    return false;
  }

  void requestPrefetch(const std::string& url, const std::string& title) {
    if (url.size() < 8 || !prefetchMutex_) return;
    xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
    if ((prefetchReady_ && prefetchReadyUrl_ == url) ||
        (prefetching_ && prefetchCurUrl_ == url) ||
        (prefetchReqActive_ && prefetchReqUrl_ == url)) {
      xSemaphoreGive(prefetchMutex_);
      return;
    }
    if (prefetchBuf_) { free(prefetchBuf_); prefetchBuf_ = nullptr; prefetchLen_ = 0; }
    prefetchInFlash_ = false;
    prefetchReady_ = false;
    prefetchReadyUrl_.clear();
    prefetchReadyTitle_.clear();
    prefetchReqUrl_ = url;
    prefetchReqTitle_ = title.empty() ? "云端歌曲" : title;
    prefetchReqActive_ = true;
    prefetchCancel_ = true;
    xSemaphoreGive(prefetchMutex_);
  }

  void clearPrefetch() {
    if (!prefetchMutex_) return;
    xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
    prefetchCancel_ = true;
    prefetchReqActive_ = false;
    prefetchReqUrl_.clear();
    prefetchReqTitle_.clear();
    if (prefetchBuf_) { free(prefetchBuf_); prefetchBuf_ = nullptr; prefetchLen_ = 0; }
    prefetchInFlash_ = false;
    prefetchReady_ = false;
    prefetchReadyUrl_.clear();
    prefetchReadyTitle_.clear();
    xSemaphoreGive(prefetchMutex_);
  }

  void togglePause() {
    if (isPlaying_) paused_ = !paused_;
  }

  void stop() { stopFlag_ = true; }
  void beep() { stopFlag_ = true; beepFlag_ = true; }

  AudioStatus status() const {
    AudioStatus st;
    if (statusMutex_) {
      xSemaphoreTake(statusMutex_, portMAX_DELAY);
      st.playing     = isPlaying_;
      st.paused      = paused_;
      st.level       = audioLevel_;
      st.playStartMs = playStartMs_;
      st.track       = curTrack_;
      st.radioTitle  = curRadioTitle_;
      xSemaphoreGive(statusMutex_);
    }
    if (prefetchMutex_) {
      xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
      st.prefetchReady = prefetchReady_;
      st.prefetching   = prefetching_;
      st.prefetchUrl   = prefetchReady_ ? prefetchReadyUrl_ : prefetchCurUrl_;
      st.prefetchTitle = prefetchReady_ ? prefetchReadyTitle_ : prefetchCurTitle_;
      xSemaphoreGive(prefetchMutex_);
    }
    return st;
  }

private:
  static void taskEntry(void* arg)     { static_cast<AudioEngine*>(arg)->run(); }
  static void prefetchEntry(void* arg) { static_cast<AudioEngine*>(arg)->runPrefetch(); }

  void setStatus(bool playing, const std::string& track, const std::string& rTitle) {
    if (!statusMutex_) return;
    xSemaphoreTake(statusMutex_, portMAX_DELAY);
    if (playing && !isPlaying_) playStartMs_ = millis();
    isPlaying_ = playing;
    curTrack_ = track;
    curRadioTitle_ = rTitle;
    if (!playing) { paused_ = false; audioLevel_ = 0; playStartMs_ = 0; }
    xSemaphoreGive(statusMutex_);
  }

  bool hasPendingReq() const {
    if (!cmdMutex_) return false;
    xSemaphoreTake(cmdMutex_, portMAX_DELAY);
    bool r = (!reqFile_.empty() || !reqRawPath_.empty() || !reqUrl_.empty() || reqMemReady_);
    xSemaphoreGive(cmdMutex_);
    return r;
  }

  void setI2SRate(int rate) {
    if (rate <= 0) rate = 44100;
    if (sampleRate_ == rate) return;
    if (sampleRate_ != 0) i2s_.end();
    i2s_.setPins(PIN_BCLK, PIN_LRCLK, PIN_DIN);
    i2s_.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    sampleRate_ = rate;
  }

  void flushSilence(size_t samples = 512) {
    memset(monoOut_, 0, samples * sizeof(int16_t));
    if (sampleRate_ != 0) i2s_.write((uint8_t*)monoOut_, samples * sizeof(int16_t));
  }

  bool waitIfPaused() {
    if (!paused_) return false;
    flushSilence(512);
    audioLevel_ = 0;
    vTaskDelay(pdMS_TO_TICKS(30));
    return true;
  }

  void updateEqCoeffs(int sr) {
    int m = eqMode_;
    if (!eqDirty_ && sr == eqSampleRate_) return;
    eqDirty_ = false;
    eqSampleRate_ = sr;
    float fs = (sr >= 8000) ? (float)sr : 44100.0f;
    f1_.setBypass(); f2_.setBypass(); f3_.setBypass();
    if (m == 1) {
      // 暖音人声 (28mm 微型腔体喇叭专属调音：去 160Hz 破音低频 + 2.2kHz 人声清亮临场)
      f1_.setHighPass(fs, 160.0f, 0.72f);
      f2_.setPeaking(fs, 2200.0f, 1.0f, 4.5f);
    } else if (m == 2) {
      // 复古收音机 (温暖咖啡馆氛围：250Hz~4.5kHz 经典中频聚焦)
      f1_.setHighPass(fs, 250.0f, 0.707f);
      f2_.setPeaking(fs, 1200.0f, 0.9f, 3.5f);
      f3_.setLowPass(fs, min(4500.0f, fs * 0.42f), 0.707f);
    } else if (m == 3) {
      // 饱满低音 (心理声学 260Hz 暖低频补偿 + 3.5kHz 细节提亮，小喇叭也能听出厚度)
      f1_.setHighPass(fs, 130.0f, 0.75f);
      f2_.setPeaking(fs, 260.0f, 1.1f, 5.0f);
      f3_.setPeaking(fs, 3500.0f, 1.0f, 2.5f);
    }
  }

  // Single unified PCM pipeline: stereo->mono downmix, real-time Biquad EQ, soft limiter, peak meter, I2S write
  void writeDecodedPcm(int samples, int hz, int channels) {
    if (samples <= 0) return;
    setI2SRate(hz);
    updateEqCoeffs(hz);
    int eq = eqMode_;
    float gain = (volPercent_ / 100.0f) * 0.78f;
    int32_t peak = 0;
    for (int i = 0; i < samples; i++) {
      float m = (channels == 2)
        ? (float)(((int32_t)pcmBuf_[i * 2] + (int32_t)pcmBuf_[i * 2 + 1]) >> 1)
        : (float)pcmBuf_[i];
      if (eq > 0) {
        m = f1_.process(m);
        m = f2_.process(m);
        if (eq >= 2) m = f3_.process(m);
      }
      int32_t a = (int32_t)fabsf(m);
      if (a > peak) peak = a;
      float v = m * gain;
      // 柔和防破音限幅 (28mm 迷你喇叭大音量也不嘶哑爆音)
      if (v > 27000.0f)       v = 27000.0f + (v - 27000.0f) * 0.25f;
      else if (v < -27000.0f) v = -27000.0f + (v + 27000.0f) * 0.25f;
      if (v > 32767.0f) v = 32767.0f;
      else if (v < -32768.0f) v = -32768.0f;
      monoOut_[i] = (int16_t)v;
    }
    int lvl = constrain((int)(peak * 115 / 32767), 0, 100);
    audioLevel_ = (audioLevel_ * 2 + lvl * 3) / 5;
    i2s_.write((uint8_t*)monoOut_, samples * sizeof(int16_t));
  }

  size_t skipId3(const uint8_t* buf, size_t len) {
    if (len >= 10 && buf[0] == 'I' && buf[1] == 'D' && buf[2] == '3') {
      uint32_t tag = ((buf[6] & 0x7F) << 21) | ((buf[7] & 0x7F) << 14) |
                     ((buf[8] & 0x7F) << 7)  |  (buf[9] & 0x7F);
      return min(len, (size_t)(10 + tag));
    }
    return 0;
  }

  void playMp3FromBuffer(const uint8_t* buf, size_t len) {
    if (!buf || len < 128) return;
    mp3dec_init(&mp3d_);
    size_t pos = skipId3(buf, len);
    while (pos < len && !stopFlag_ && !hasPendingReq()) {
      if (waitIfPaused()) continue;
      mp3dec_frame_info_t info;
      int avail = (int)min((size_t)8192, len - pos);
      int samples = mp3dec_decode_frame(&mp3d_, buf + pos, avail, pcmBuf_, &info);
      if (info.frame_bytes > 0) pos += info.frame_bytes;
      else break;
      writeDecodedPcm(samples, info.hz, info.channels);
    }
  }

  void playMp3File(File& f) {
    size_t fileSize = f.size();
    uint8_t hdr[10];
    size_t skip = 0;
    if (f.read(hdr, 10) == 10) skip = skipId3(hdr, 10);
    f.seek(skip);
    size_t dataLen = (fileSize > skip) ? (fileSize - skip) : 0;
    if (dataLen == 0) return;

    uint8_t* psBuf = (psramFound() && dataLen <= 6 * 1024 * 1024) ? (uint8_t*)ps_malloc(dataLen) : nullptr;
    if (psBuf) {
      size_t got = 0;
      while (got < dataLen && !stopFlag_ && !hasPendingReq()) {
        size_t r = f.read(psBuf + got, min((size_t)16384, dataLen - got));
        if (r == 0) break;
        got += r;
        vTaskDelay(1);
      }
      f.close();
      playMp3FromBuffer(psBuf, got);
      free(psBuf);
      return;
    }

    mp3dec_init(&mp3d_);
    size_t bufFill = 0;
    while (!stopFlag_ && !hasPendingReq()) {
      if (waitIfPaused()) continue;
      if (bufFill < 2048 && f.available()) {
        bufFill += f.read(mp3InBuf_ + bufFill, sizeof(mp3InBuf_) - bufFill);
      }
      if (bufFill == 0) break;
      mp3dec_frame_info_t info;
      int samples = mp3dec_decode_frame(&mp3d_, mp3InBuf_, bufFill, pcmBuf_, &info);
      if (info.frame_bytes > 0) {
        bufFill -= info.frame_bytes;
        if (bufFill > 0) memmove(mp3InBuf_, mp3InBuf_ + info.frame_bytes, bufFill);
      } else {
        if (!f.available()) break;
        bufFill = 0;
        continue;
      }
      writeDecodedPcm(samples, info.hz, info.channels);
    }
  }

  void playWavFile(File& f) {
    uint8_t hdr[44];
    int sr = 16000;
    if (f.read(hdr, 44) == 44) {
      uint32_t rate = hdr[24] | (hdr[25] << 8) | (hdr[26] << 16) | (hdr[27] << 24);
      if (rate >= 8000 && rate <= 48000) sr = rate;
    }
    while (f.available() && !stopFlag_ && !hasPendingReq()) {
      if (waitIfPaused()) continue;
      size_t n = f.read((uint8_t*)pcmBuf_, 512 * sizeof(int16_t));
      if (n == 0) break;
      writeDecodedPcm((int)(n / 2), sr, 1);
    }
  }

  void playRadioStream(const std::string& url) {
    if (WiFi.status() != WL_CONNECTED) return;
    mp3dec_init(&mp3d_);

    HTTPClient http;
    WiFiClient plainClient;
    WiFiClientSecure secClient;
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(10000);

    bool ok = false;
    if (url.rfind("https://", 0) == 0) {
      secClient.setInsecure();
      ok = http.begin(secClient, url.c_str());
    } else {
      ok = http.begin(plainClient, url.c_str());
    }
    if (!ok) return;

    http.addHeader("User-Agent", "ESP32-LoveTV/2.0");
    if (http.GET() != 200) { http.end(); return; }

    const size_t RING_CAP = psramFound() ? (128 * 1024) : sizeof(mp3InBuf_);
    uint8_t* ring = psramFound() ? (uint8_t*)ps_malloc(RING_CAP) : nullptr;
    bool ownRing = (ring != nullptr);
    if (!ring) ring = mp3InBuf_;

    WiFiClient* stream = http.getStreamPtr();
    size_t rHead = 0, rTail = 0, rCount = 0;
    uint32_t lastDataMs = millis();
    bool buffering = true;
    const size_t PREBUF = ownRing ? 24576 : 6144;

    auto pushNet = [&]() {
      int avail = stream->available();
      while (avail > 0 && rCount < RING_CAP - 512) {
        size_t toRead = min((size_t)avail, min(RING_CAP - rHead, RING_CAP - rCount));
        toRead = min(toRead, (size_t)4096);
        size_t r = stream->readBytes(ring + rHead, toRead);
        if (r == 0) break;
        rHead = (rHead + r) % RING_CAP;
        rCount += r;
        avail -= (int)r;
        lastDataMs = millis();
      }
    };

    uint8_t frameWin[4096];
    while (!stopFlag_ && !hasPendingReq()) {
      pushNet();
      if (waitIfPaused()) { lastDataMs = millis(); continue; }
      if (buffering) {
        flushSilence(256);
        audioLevel_ = 0;
        if (rCount >= PREBUF) { buffering = false; continue; }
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
      size_t winLen = min(sizeof(frameWin), rCount);
      size_t p1 = min(winLen, RING_CAP - rTail);
      memcpy(frameWin, ring + rTail, p1);
      if (winLen > p1) memcpy(frameWin + p1, ring, winLen - p1);

      mp3dec_frame_info_t info;
      int samples = mp3dec_decode_frame(&mp3d_, frameWin, (int)winLen, pcmBuf_, &info);
      if (info.frame_bytes > 0) {
        size_t n = min((size_t)info.frame_bytes, rCount);
        rTail = (rTail + n) % RING_CAP;
        rCount -= n;
      } else {
        size_t skip = 1;
        while (skip + 1 < winLen && !(frameWin[skip] == 0xFF && (frameWin[skip + 1] & 0xE0) == 0xE0)) skip++;
        size_t n = min(skip, rCount);
        rTail = (rTail + n) % RING_CAP;
        rCount -= n;
        continue;
      }
      writeDecodedPcm(samples, info.hz, info.channels);
    }

    if (ownRing) free(ring);
    http.end();
  }

  void playBeep() {
    setI2SRate(44100);
    const int sr = 44100, total = sr / 4;
    int16_t b[256];
    int done = 0;
    float gain = (volPercent_ / 100.0f) * 8000.0f;
    while (done < total) {
      int n = min(256, total - done);
      for (int i = 0; i < n; i++) {
        int idx = done + i;
        float env = (idx < 400) ? (idx / 400.0f) : ((idx > total - 800) ? max(0.0f, (total - idx) / 800.0f) : 1.0f);
        b[i] = (int16_t)(sinf(2.0f * PI * 880.0f * idx / sr) * env * gain);
      }
      i2s_.write((uint8_t*)b, n * sizeof(int16_t));
      done += n;
    }
    flushSilence(256);
  }

  void runPrefetch() {
    static constexpr size_t MAX_PSRAM_PREFETCH = 3200 * 1024;
    static constexpr size_t MAX_FLASH_PREFETCH = 6 * 1024 * 1024;
    uint8_t chunk[4096];

    for (;;) {
      std::string url, title;
      if (prefetchMutex_) {
        xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
        if (prefetchReqActive_) {
          url = prefetchReqUrl_;
          title = prefetchReqTitle_;
          prefetchReqActive_ = false;
          prefetchCancel_ = false;
          prefetching_ = true;
          prefetchCurUrl_ = url;
          prefetchCurTitle_ = title;
        }
        xSemaphoreGive(prefetchMutex_);
      }

      if (url.empty()) {
        vTaskDelay(pdMS_TO_TICKS(150));
        continue;
      }

      if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        WiFiClient plainClient;
        WiFiClientSecure secClient;
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http.setTimeout(12000);
        bool ok = (url.rfind("https://", 0) == 0)
          ? (secClient.setInsecure(), http.begin(secClient, url.c_str()))
          : http.begin(plainClient, url.c_str());

        if (ok) {
          http.addHeader("User-Agent", "ESP32-LoveTV/2.6");
          int code = http.GET();
          if (code == 200) {
            int cLen = http.getSize();
            WiFiClient* st = http.getStreamPtr();
            bool usePsram = (psramFound() && cLen > 1024 && (size_t)cLen <= MAX_PSRAM_PREFETCH &&
                             ESP.getFreePsram() > (size_t)cLen + 600 * 1024);

            if (usePsram) {
              uint8_t* buf = (uint8_t*)ps_malloc((size_t)cLen);
              size_t got = 0;
              uint32_t lastRx = millis();
              while (buf && got < (size_t)cLen && !prefetchCancel_) {
                int avail = st->available();
                if (avail > 0) {
                  size_t toR = min((size_t)avail, min((size_t)4096, (size_t)cLen - got));
                  size_t r = st->readBytes(buf + got, toR);
                  if (r > 0) { got += r; lastRx = millis(); }
                } else {
                  if (!http.connected() || millis() - lastRx > 10000) break;
                }
                vTaskDelay(pdMS_TO_TICKS(2));
              }
              if (buf && got >= 1024 && !prefetchCancel_) {
                xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
                if (!prefetchCancel_) {
                  if (prefetchBuf_) free(prefetchBuf_);
                  prefetchBuf_ = buf;
                  prefetchLen_ = got;
                  prefetchInFlash_ = false;
                  prefetchReady_ = true;
                  prefetchReadyUrl_ = url;
                  prefetchReadyTitle_ = title;
                  buf = nullptr;
                }
                xSemaphoreGive(prefetchMutex_);
              }
              if (buf) free(buf);
            } else if (storage_) {
              File f = storage_->open("/_next.mp3", "w");
              size_t got = 0;
              uint32_t lastRx = millis();
              while (f && got < MAX_FLASH_PREFETCH && !prefetchCancel_) {
                int avail = st->available();
                if (avail > 0) {
                  size_t toR = min((size_t)avail, min(sizeof(chunk), MAX_FLASH_PREFETCH - got));
                  size_t r = st->readBytes(chunk, toR);
                  if (r > 0) {
                    f.write(chunk, r);
                    got += r;
                    lastRx = millis();
                  }
                } else {
                  if (!http.connected() || millis() - lastRx > 10000) break;
                }
                vTaskDelay(pdMS_TO_TICKS(3));
              }
              if (f) f.close();
              if (got >= 1024 && !prefetchCancel_) {
                xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
                if (!prefetchCancel_) {
                  if (prefetchBuf_) { free(prefetchBuf_); prefetchBuf_ = nullptr; prefetchLen_ = 0; }
                  prefetchInFlash_ = true;
                  prefetchReady_ = true;
                  prefetchReadyUrl_ = url;
                  prefetchReadyTitle_ = title;
                }
                xSemaphoreGive(prefetchMutex_);
              }
            }
          }
          http.end();
        }
      }

      if (prefetchMutex_) {
        xSemaphoreTake(prefetchMutex_, portMAX_DELAY);
        prefetching_ = false;
        prefetchCurUrl_.clear();
        prefetchCurTitle_.clear();
        xSemaphoreGive(prefetchMutex_);
      }
      vTaskDelay(pdMS_TO_TICKS(80));
    }
  }

  void run() {
    for (;;) {
      if (beepFlag_) { beepFlag_ = false; playBeep(); }

      std::string file, rawPath, rawTitle, url, rTitle, mTitle;
      uint8_t* mBuf = nullptr;
      size_t mLen = 0;

      xSemaphoreTake(cmdMutex_, portMAX_DELAY);
      if (reqMemReady_ && reqMemBuf_) {
        mBuf = reqMemBuf_; mLen = reqMemLen_; mTitle = reqMemTitle_;
        reqMemBuf_ = nullptr; reqMemLen_ = 0; reqMemReady_ = false;
        stopFlag_ = false; paused_ = false;
      } else if (!reqRawPath_.empty()) {
        rawPath = reqRawPath_; rawTitle = reqRawTitle_;
        reqRawPath_.clear(); reqRawTitle_.clear();
        stopFlag_ = false; paused_ = false;
      } else if (!reqUrl_.empty()) {
        url = reqUrl_; rTitle = reqRadioTitle_;
        reqUrl_.clear(); reqRadioTitle_.clear();
        stopFlag_ = false; paused_ = false;
      } else if (!reqFile_.empty()) {
        file = reqFile_;
        reqFile_.clear();
        stopFlag_ = false; paused_ = false;
      }
      xSemaphoreGive(cmdMutex_);

      if (mBuf) {
        setStatus(true, "RADIO", mTitle);
        playMp3FromBuffer(mBuf, mLen);
        free(mBuf);
        flushSilence();
        bool naturalEnd = (!stopFlag_ && !hasPendingReq());
        setStatus(false, stopFlag_ ? "" : "RADIO", stopFlag_ ? "" : mTitle);
        if (naturalEnd && onNaturalEnd_) onNaturalEnd_("RADIO");
        continue;
      }
      if (!rawPath.empty() && storage_) {
        File f = storage_->open(rawPath.c_str(), "r");
        if (f) {
          setStatus(true, "RADIO", rawTitle);
          playMp3File(f);
          f.close();
          flushSilence();
          bool naturalEnd = (!stopFlag_ && !hasPendingReq());
          setStatus(false, stopFlag_ ? "" : "RADIO", stopFlag_ ? "" : rawTitle);
          if (naturalEnd && onNaturalEnd_) onNaturalEnd_("RADIO");
        }
        continue;
      }
      if (!url.empty()) {
        setStatus(true, "RADIO", rTitle);
        playRadioStream(url);
        flushSilence();
        bool naturalEnd = (!stopFlag_ && !hasPendingReq());
        setStatus(false, stopFlag_ ? "" : "RADIO", stopFlag_ ? "" : rTitle);
        if (naturalEnd && onNaturalEnd_) onNaturalEnd_("RADIO");
        continue;
      }
      if (file.empty() || !storage_) {
        vTaskDelay(pdMS_TO_TICKS(40));
        continue;
      }

      std::string full = "/music/" + file;
      File f = storage_->open(full.c_str(), "r");
      if (!f) continue;

      setStatus(true, file, "");
      bool isMp3 = (file.size() >= 4 &&
                    (file.substr(file.size() - 4) == ".mp3" || file.substr(file.size() - 4) == ".MP3"));
      if (isMp3) playMp3File(f);
      else       playWavFile(f);
      f.close();
      flushSilence();

      bool naturalEnd = (!stopFlag_ && !hasPendingReq());
      setStatus(false, stopFlag_ ? "" : file, "");

      if (naturalEnd && onNaturalEnd_) onNaturalEnd_(file);
    }
  }

  fs::FS* storage_ = nullptr;
  I2SClass i2s_;
  int sampleRate_ = 0;
  volatile int volPercent_ = 45;
  volatile bool isPlaying_ = false;
  volatile bool paused_    = false;
  volatile bool stopFlag_  = false;
  volatile bool beepFlag_  = false;
  volatile int audioLevel_ = 0;
  volatile int eqMode_     = 1; // 0=原声 1=暖音人声 2=复古电台 3=饱满低音
  volatile bool eqDirty_   = true;
  int eqSampleRate_        = 0;
  uint32_t playStartMs_    = 0;
  BiquadFilter f1_, f2_, f3_;

  SemaphoreHandle_t cmdMutex_      = nullptr;
  SemaphoreHandle_t statusMutex_   = nullptr;
  SemaphoreHandle_t prefetchMutex_ = nullptr;
  std::string reqFile_, reqRawPath_, reqRawTitle_, reqUrl_, reqRadioTitle_, reqMemTitle_;
  uint8_t* reqMemBuf_ = nullptr;
  size_t   reqMemLen_ = 0;
  bool     reqMemReady_ = false;

  // 后台预缓冲槽位（PSRAM 优先，超大文件自动兜底 Flash /_next.mp3）
  std::string prefetchReqUrl_, prefetchReqTitle_;
  bool        prefetchReqActive_ = false;
  volatile bool prefetchCancel_  = false;
  bool        prefetching_       = false;
  std::string prefetchCurUrl_, prefetchCurTitle_;
  uint8_t*    prefetchBuf_       = nullptr;
  size_t      prefetchLen_       = 0;
  bool        prefetchInFlash_   = false;
  bool        prefetchReady_     = false;
  std::string prefetchReadyUrl_, prefetchReadyTitle_;

  std::string curTrack_, curRadioTitle_;
  NextTrackFn onNaturalEnd_;

  mp3dec_t mp3d_;
  uint8_t  mp3InBuf_[16384];
  int16_t  pcmBuf_[MINIMP3_MAX_SAMPLES_PER_FRAME];
  int16_t  monoOut_[MINIMP3_MAX_SAMPLES_PER_FRAME];
};
#endif
