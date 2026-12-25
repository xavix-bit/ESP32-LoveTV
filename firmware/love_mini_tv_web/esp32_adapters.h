#pragma once
#ifdef ARDUINO
#include "platform_ports.h"
#include <Arduino.h>
#include <Preferences.h>
#include <FS.h>
#include <FFat.h>
#include <LittleFS.h>
#include <time.h>
#include <esp_timer.h>
#include "soc/gpio_reg.h"

// ============================================================================
// ESP32 Hardware Adapters (Candidate 5)
// Binds KvStore, StoragePort, ClockPort, and IRAM-safe EC11/K0 InputAdapter.
// ============================================================================

class Esp32KvStore : public KvStore {
public:
  void begin(const char* ns) { prefs_.begin(ns, false); }
  int  getInt(const char* k, int d) override { return prefs_.getInt(k, d); }
  void putInt(const char* k, int v) override { prefs_.putInt(k, v); }
  bool getBool(const char* k, bool d) override { return prefs_.getBool(k, d); }
  void putBool(const char* k, bool v) override { prefs_.putBool(k, v); }
  std::string getString(const char* k, const char* d) override {
    String s = prefs_.getString(k, d);
    return std::string(s.c_str());
  }
  void putString(const char* k, const std::string& v) override {
    prefs_.putString(k, v.c_str());
  }
private:
  Preferences prefs_;
};

class Esp32StoragePort : public StoragePort {
public:
  bool begin() {
    if (FFat.begin(true)) {
      fs_ = &FFat; usingFFat_ = true;
    } else if (LittleFS.begin(true)) {
      fs_ = &LittleFS; usingFFat_ = false;
    } else {
      return false;
    }
    if (!fs_->exists("/music"))  fs_->mkdir("/music");
    if (!fs_->exists("/photos")) fs_->mkdir("/photos");
    return true;
  }

  fs::FS* rawFs() const { return fs_; }
  bool isFFat() const { return usingFFat_; }

  bool listDir(const char* dirPath, std::vector<DirEntry>& out) override {
    if (!fs_) return false;
    File dir = fs_->open(dirPath);
    if (!dir || !dir.isDirectory()) return false;
    File f = dir.openNextFile();
    while (f) {
      DirEntry e;
      e.name = f.name();
      e.sizeBytes = f.size();
      e.isDir = f.isDirectory();
      out.push_back(e);
      f = dir.openNextFile();
    }
    dir.close();
    return true;
  }

  bool readFile(const char* path, std::string& out) override {
    if (!fs_ || !fs_->exists(path)) return false;
    File f = fs_->open(path, "r");
    if (!f) return false;
    out.clear();
    out.reserve(f.size());
    while (f.available()) out.push_back((char)f.read());
    f.close();
    return true;
  }

  bool writeFile(const char* path, const std::string& content) override {
    if (!fs_) return false;
    File f = fs_->open(path, "w");
    if (!f) return false;
    f.write((const uint8_t*)content.data(), content.size());
    f.close();
    return true;
  }

  bool remove(const char* path) override { return fs_ ? fs_->remove(path) : false; }
  bool exists(const char* path) override { return fs_ ? fs_->exists(path) : false; }
  size_t totalBytes() const override { return fs_ ? (usingFFat_ ? FFat.totalBytes() : LittleFS.totalBytes()) : 0; }
  size_t usedBytes()  const override { return fs_ ? (usingFFat_ ? FFat.usedBytes()  : LittleFS.usedBytes())  : 0; }

private:
  fs::FS* fs_ = nullptr;
  bool usingFFat_ = false;
};

class Esp32ClockPort : public ClockPort {
public:
  uint32_t nowMs() const override { return millis(); }
  bool localTime(LocalTime& out) const override {
    struct tm ti;
    if (!getLocalTime(&ti, 2)) { out.valid = false; return false; }
    out.year  = ti.tm_year + 1900;
    out.month = ti.tm_mon + 1;
    out.day   = ti.tm_mday;
    out.hour  = ti.tm_hour;
    out.min   = ti.tm_min;
    out.sec   = ti.tm_sec;
    out.wday  = ti.tm_wday;
    out.valid = true;
    return true;
  }
  int64_t epochSec() const override { return (int64_t)time(nullptr); }
};

// -------------------- IRAM/DRAM-Safe EC11 + K0 Input Adapter --------------------
namespace enc_isr_detail {
  static constexpr int PIN_A = 4;
  static constexpr int PIN_B = 5;
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  static DRAM_ATTR volatile int delta = 0;
  static DRAM_ATTR volatile uint8_t lastState = 0;
  static DRAM_ATTR volatile int64_t lastEdgeUs = 0;
  static DRAM_ATTR const int8_t QEM[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };

  static void IRAM_ATTR onEdge() {
    int64_t nowUs = esp_timer_get_time();
    uint32_t in = REG_READ(GPIO_IN_REG);
    uint8_t s = (((in >> PIN_A) & 1U) << 1) | ((in >> PIN_B) & 1U);
    portENTER_CRITICAL_ISR(&mux);
    if (s != lastState && (nowUs - lastEdgeUs) >= 350) {
      int8_t step = QEM[(lastState << 2) | s];
      if (step != 0) {
        delta += step;
        lastEdgeUs = nowUs;
      }
      lastState = s;
    }
    portEXIT_CRITICAL_ISR(&mux);
  }
}

class Esp32InputAdapter {
public:
  static constexpr int PIN_A    = 4;
  static constexpr int PIN_B    = 5;
  static constexpr int PIN_PUSH = 6;
  static constexpr int PIN_K0   = 7;

  void begin() {
    pinMode(PIN_A, INPUT_PULLUP);
    pinMode(PIN_B, INPUT_PULLUP);
    pinMode(PIN_PUSH, INPUT_PULLUP);
    pinMode(PIN_K0, INPUT_PULLUP);
    enc_isr_detail::lastState = (uint8_t)((digitalRead(PIN_A) << 1) | digitalRead(PIN_B));
    attachInterrupt(digitalPinToInterrupt(PIN_A), enc_isr_detail::onEdge, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_B), enc_isr_detail::onEdge, CHANGE);
  }

  void poll(int knobMode, uint32_t nowMs, std::vector<TvEvent>& outEvents) {
    bool encDown = (digitalRead(PIN_PUSH) == LOW);
    portENTER_CRITICAL(&enc_isr_detail::mux);
    int d = enc_isr_detail::delta;
    enc_isr_detail::delta = 0;
    portEXIT_CRITICAL(&enc_isr_detail::mux);

    if (d != 0) {
      // Clear stale half-detent remainder after 280ms of inactivity so next click never misses
      if (encAcc_ != 0 && (nowMs - encLastTurnMs_) > 280) encAcc_ = 0;
      encLastTurnMs_ = nowMs;
      encAcc_ += d;
      bool isDiscrete = (!encDown && (knobMode == 0 || knobMode == 1 || knobMode == 4));
      // Full 4-edge detent across ALL modes eliminates half-step VOL/BRI reversal chatter
      constexpr int thresh = 4;
      int steps = 0;
      while (encAcc_ >= thresh)  { encAcc_ -= thresh; steps++; }
      while (encAcc_ <= -thresh) { encAcc_ += thresh; steps--; }
      if (steps != 0) {
        int dir = (steps > 0) ? 1 : -1;
        // Anti-reversal guard: ignore a single opposite-direction bounce within 140ms of a valid step
        if (encLastDir_ != 0 && dir != encLastDir_ && (nowMs - encLastStepMs_) < 140 && (steps == 1 || steps == -1)) {
          steps = 0;
          encAcc_ = 0;
        }
      }
      if (steps != 0) {
        encLastDir_ = (steps > 0) ? 1 : -1;
        encLastStepMs_ = nowMs;
        if (encDown) encHeldUsed_ = true;
        if (isDiscrete) encAcc_ = 0;
        TvEvent ev;
        ev.type  = TvEventType::KnobRotate;
        ev.value = steps;
        ev.flag  = encDown;
        outEvents.push_back(ev);
      }
    } else if (encAcc_ != 0 && (nowMs - encLastTurnMs_) > 280) {
      encAcc_ = 0;
    }

    // EC11 push button with 35ms hardware debounce
    if (lastEncBtn_ == HIGH && encDown && nowMs - encEdgeMs_ > 35) {
      encEdgeMs_ = nowMs;
      encHeldUsed_ = false;
      lastEncBtn_ = LOW;
    } else if (lastEncBtn_ == LOW && !encDown && nowMs - encEdgeMs_ > 35) {
      encEdgeMs_ = nowMs;
      lastEncBtn_ = HIGH;
      if (!encHeldUsed_) {
        if (encWaitSecond_ && nowMs - encLastClickMs_ < 320) {
          encWaitSecond_ = false;
          TvEvent ev; ev.type = TvEventType::KnobDoubleClick;
          outEvents.push_back(ev);
        } else {
          encWaitSecond_ = true;
          encLastClickMs_ = nowMs;
        }
      }
    }
    if (encWaitSecond_ && nowMs - encLastClickMs_ >= 320) {
      encWaitSecond_ = false;
      encAcc_ = 0;
      TvEvent ev; ev.type = TvEventType::KnobClick;
      outEvents.push_back(ev);
    }

    // K0 3-in-1 button (click, double-click, 900ms long-press) with 35ms debounce
    bool k0Down = (digitalRead(PIN_K0) == LOW);
    if (lastK0_ == HIGH && k0Down && nowMs - k0EdgeMs_ > 35) {
      k0EdgeMs_ = nowMs;
      k0DownMs_ = nowMs;
      k0LongFired_ = false;
      lastK0_ = LOW;
    } else if (lastK0_ == LOW && k0Down && !k0LongFired_ && nowMs - k0DownMs_ >= 900) {
      k0LongFired_ = true;
      k0WaitSecond_ = false;
      TvEvent ev; ev.type = TvEventType::K0LongPress;
      outEvents.push_back(ev);
    } else if (lastK0_ == LOW && !k0Down && nowMs - k0EdgeMs_ > 35) {
      k0EdgeMs_ = nowMs;
      lastK0_ = HIGH;
      if (!k0LongFired_) {
        if (k0WaitSecond_ && nowMs - k0LastClickMs_ < 380) {
          k0WaitSecond_ = false;
          TvEvent ev; ev.type = TvEventType::K0DoubleClick;
          outEvents.push_back(ev);
        } else {
          k0WaitSecond_ = true;
          k0LastClickMs_ = nowMs;
        }
      }
    }
    if (k0WaitSecond_ && nowMs - k0LastClickMs_ >= 380) {
      k0WaitSecond_ = false;
      TvEvent ev; ev.type = TvEventType::K0Click;
      outEvents.push_back(ev);
    }
  }

private:
  int encAcc_ = 0;
  int encLastDir_ = 0;
  uint32_t encLastTurnMs_ = 0;
  uint32_t encLastStepMs_ = 0;
  bool encHeldUsed_ = false;
  int lastEncBtn_ = HIGH;
  uint32_t encEdgeMs_ = 0;
  uint32_t encLastClickMs_ = 0;
  bool encWaitSecond_ = false;

  int lastK0_ = HIGH;
  uint32_t k0EdgeMs_ = 0;
  uint32_t k0DownMs_ = 0;
  bool k0LongFired_ = false;
  uint32_t k0LastClickMs_ = 0;
  bool k0WaitSecond_ = false;
};
#endif
