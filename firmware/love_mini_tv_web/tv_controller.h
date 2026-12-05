#pragma once
#include "platform_ports.h"
#include <algorithm>
#include <cstdio>

// ============================================================================
// TvController (Deep Module — Candidate 1)
// Sole mutator of device state across EC11, K0, and Web inputs.
// Owns mode transitions, debounced NVS saves, backlight gamma policy, and OSD.
// ============================================================================

class TvController {
public:
  static const char* modeOsdLabel(int mode) {
    static const char* kLabels[5] = {
      "MODE: CH", "MODE: PIC", "MODE: VOL", "MODE: BRI", "MODE: SONG"
    };
    return kLabels[(mode >= 0 && mode < 5) ? mode : 0];
  }

  static const char* knobBadgeLabel(int mode) {
    static const char* kBadges[5] = {
      "KNOB: CH", "KNOB: PIC", "KNOB: VOL", "KNOB: BRI", "KNOB: SONG"
    };
    return kBadges[(mode >= 0 && mode < 5) ? mode : 0];
  }

  void hydrate(KvStore& kv) {
    state_.volPercent = clampInt(kv.getInt("vol", 45), 0, 100);
    state_.brightness = clampInt(kv.getInt("bri", 85), 10, 100);
    state_.nightMode  = kv.getBool("night", false);
    state_.nightOverride = kv.getBool("nightOvr", false);
    state_.knobMode   = clampInt(kv.getInt("knobMode", 0), 0, 4);
    state_.slideSec   = clampInt(kv.getInt("slideSec", 10), 0, 300);
    state_.transStyle = clampInt(kv.getInt("trans", 5), 0, 6);
    state_.playMode   = kv.getString("playMode", "seq");
    state_.loveDate   = kv.getString("loveDate", "2024-05-20");
    state_.weatherCity = kv.getString("wCity", "Shanghai");
    dirty_ = true;
  }

  TvAction dispatch(const TvEvent& ev, uint32_t nowMs) {
    TvAction act;
    switch (ev.type) {
      case TvEventType::KnobRotate:
        handleKnobRotate(ev.value, ev.flag, nowMs, act);
        break;
      case TvEventType::KnobClick:
        if (wakeIfOff(act)) break;
        osdPendingBar_ = false;
        state_.knobMode = (state_.knobMode + 1) % 5;
        knobSavePending_ = true;
        knobLastAdjMs_ = nowMs;
        act.knobBadgeChanged = true;
        triggerOsd(modeOsdLabel(state_.knobMode), -1, nowMs, 1800, act);
        break;
      case TvEventType::KnobDoubleClick:
        if (wakeIfOff(act)) break;
        if (state_.knobMode == 4) {
          cyclePlayMode(nowMs, act);
        } else if (state_.channel == 5) {
          togglePomo(nowMs, act);
        } else if (state_.channel == 0) {
          state_.photoIdx++;
          dirty_ = true;
          lastSlideMs_ = nowMs;
        }
        break;
      case TvEventType::K0Click:
        if (wakeIfOff(act)) break;
        act.audio = AudioActionType::TogglePlayPause;
        break;
      case TvEventType::K0DoubleClick:
        if (wakeIfOff(act)) break;
        act.audio = AudioActionType::NextTrack;
        triggerOsd("NEXT SONG", -1, nowMs, 1800, act);
        break;
      case TvEventType::K0LongPress:
        state_.screenOff = !state_.screenOff;
        act.backlightDirty = true;
        if (!state_.screenOff) {
          dirty_ = true;
          triggerOsd("WAKE UP", -1, nowMs, 1600, act);
        }
        break;
      case TvEventType::WebSetChannel:
        state_.channel = clampInt(ev.value, 0, 5);
        staticTransReq_ = true;
        dirty_ = true;
        break;
      case TvEventType::WebSetKnobMode:
        osdPendingBar_ = false;
        state_.knobMode = clampInt(ev.value, 0, 4);
        knobSavePending_ = true;
        knobLastAdjMs_ = nowMs;
        act.knobBadgeChanged = true;
        if (!state_.screenOff) triggerOsd(modeOsdLabel(state_.knobMode), -1, nowMs, 1800, act);
        break;
      case TvEventType::WebSetVolume:
        state_.volPercent = clampInt(ev.value, 0, 100);
        volSavePending_ = true;
        volLastAdjMs_ = nowMs;
        act.audio = AudioActionType::SetVolume;
        act.audioValue = state_.volPercent;
        if (!state_.screenOff) {
          char b[16]; snprintf(b, sizeof(b), "VOL %3d%%", state_.volPercent);
          triggerOsd(b, state_.volPercent, nowMs, 2000, act);
        }
        break;
      case TvEventType::WebSetBrightness:
        state_.brightness = clampInt(ev.value, 10, 100);
        state_.nightOverride = true;
        briSavePending_ = true;
        briLastAdjMs_ = nowMs;
        nightOvrSavePending_ = true;
        act.backlightDirty = true;
        if (!state_.screenOff) {
          char b[16]; snprintf(b, sizeof(b), "BRI %3d%%", state_.brightness);
          triggerOsd(b, state_.brightness, nowMs, 2000, act);
        }
        break;
      case TvEventType::WebSetNightMode:
        state_.nightMode = (ev.value != 0);
        state_.nightOverride = false;
        nightSavePending_ = true;
        nightOvrSavePending_ = true;
        act.backlightDirty = true;
        break;
      case TvEventType::WebSetScreenOff:
        state_.screenOff = (ev.value != 0);
        act.backlightDirty = true;
        if (!state_.screenOff) dirty_ = true;
        break;
      case TvEventType::WebSetSlideSec:
        state_.slideSec = clampInt(ev.value, 0, 300);
        slideSavePending_ = true;
        break;
      case TvEventType::WebSetTransStyle:
        state_.transStyle = clampInt(ev.value, 0, 6);
        transSavePending_ = true;
        break;
      case TvEventType::WebSetPlayMode:
        if (ev.text == "seq" || ev.text == "one" || ev.text == "rand" || ev.text == "once") {
          state_.playMode = ev.text;
          playModeSavePending_ = true;
        }
        break;
      case TvEventType::WebSetLoveDate:
        if (!ev.text.empty()) {
          state_.loveDate = ev.text;
          loveDateSavePending_ = true;
          dirty_ = true;
        }
        break;
      case TvEventType::WeatherUpdated:
        state_.weatherTemp = ev.fval;
        state_.weatherCode = ev.value;
        if (!ev.text.empty()) state_.weatherCity = ev.text;
        dirty_ = true;
        break;
      case TvEventType::PomoToggle:
        togglePomo(nowMs, act);
        break;
      case TvEventType::PomoReset:
        state_.pomoRunning = false;
        state_.pomoRemainSec = state_.pomoTotalSec;
        if (state_.channel == 5) {
          act.pomoPartialRedraw = true;
        } else {
          triggerOsd("POMO RESET", -1, nowMs, 1400, act);
        }
        break;
      case TvEventType::PomoPreset: {
        int mins = clampInt(ev.value, 1, 90);
        state_.pomoRunning = false;
        state_.pomoBreak = ev.flag;
        if (!ev.flag) pomoFocusMin_ = mins;
        state_.pomoTotalSec = mins * 60;
        state_.pomoRemainSec = mins * 60;
        if (state_.channel == 5) {
          act.pomoPartialRedraw = true;
        } else {
          state_.channel = 5;
          dirty_ = true;
        }
        break;
      }
      case TvEventType::ForceRedraw:
        dirty_ = true;
        break;
    }
    return act;
  }

  // Called periodically from main loop: flushes debounced NVS, throttled OSD bars,
  // OSD expiry, and slideshow timer. Returns true if OSD state changed.
  struct TickResult {
    bool osdBarDraw = false;
    bool osdExpired = false;
    bool slideAdvance = false;
    bool pomoTick = false;
    bool pomoFinishedChime = false;
  };

  TickResult tick(uint32_t nowMs, KvStore& kv) {
    TickResult res;

    // 1) Throttled OSD progress bar (~16fps max)
    if (osdPendingBar_ && (nowMs - lastOsdBarMs_ >= 60)) {
      osdPendingBar_ = false;
      lastOsdBarMs_ = nowMs;
      char b[16];
      if (osdPendingKind_ == 1) {
        snprintf(b, sizeof(b), "VOL %3d%%", state_.volPercent);
        setOsdState(b, state_.volPercent, nowMs, 2000);
      } else {
        snprintf(b, sizeof(b), "BRI %3d%%", state_.brightness);
        setOsdState(b, state_.brightness, nowMs, 2000);
      }
      res.osdBarDraw = true;
    }

    // 2) Debounced NVS writes (prevents flash churn while twisting/clicking)
    if (volSavePending_ && nowMs - volLastAdjMs_ > 900) {
      volSavePending_ = false;
      kv.putInt("vol", state_.volPercent);
    }
    if (briSavePending_ && nowMs - briLastAdjMs_ > 900) {
      briSavePending_ = false;
      kv.putInt("bri", state_.brightness);
    }
    if (knobSavePending_ && nowMs - knobLastAdjMs_ > 1200) {
      knobSavePending_ = false;
      kv.putInt("knobMode", state_.knobMode);
    }
    if (nightSavePending_) { nightSavePending_ = false; kv.putBool("night", state_.nightMode); }
    if (nightOvrSavePending_) { nightOvrSavePending_ = false; kv.putBool("nightOvr", state_.nightOverride); }
    // 白天 (07:00~22:59) 自动重置夜间手动覆盖标志，确保次日 23:00 依然自动护眼降亮
    if (state_.nightOverride && state_.time.valid && state_.time.hour >= 7 && state_.time.hour < 23) {
      state_.nightOverride = false;
      kv.putBool("nightOvr", false);
    }
    if (slideSavePending_) { slideSavePending_ = false; kv.putInt("slideSec", state_.slideSec); }
    if (transSavePending_) { transSavePending_ = false; kv.putInt("trans", state_.transStyle); }
    if (playModeSavePending_) { playModeSavePending_ = false; kv.putString("playMode", state_.playMode); }
    if (loveDateSavePending_) { loveDateSavePending_ = false; kv.putString("loveDate", state_.loveDate); }

    // 3) OSD expiry (CH 2/3/5 do targeted bottom restore -> zero full-screen flash!)
    if (state_.osd.active && (int32_t)(nowMs - state_.osd.untilMs) >= 0) {
      state_.osd.active = false;
      state_.osd.barPct = -1;
      res.osdExpired = true;
      if (state_.channel != 2 && state_.channel != 3 && state_.channel != 5) dirty_ = true;
    }

    // 4) Album slideshow auto-advance
    if (state_.channel == 0 && !state_.osd.active && !state_.screenOff &&
        state_.slideSec > 0 && (nowMs - lastSlideMs_ > (uint32_t)state_.slideSec * 1000UL)) {
      state_.photoIdx++;
      lastSlideMs_ = nowMs;
      res.slideAdvance = true;
    }

    // 5) Pomodoro 1Hz countdown
    if (state_.pomoRunning && (nowMs - lastPomoMs_ >= 1000)) {
      lastPomoMs_ = nowMs;
      if (state_.pomoRemainSec > 0) state_.pomoRemainSec--;
      res.pomoTick = true;
      if (state_.pomoRemainSec <= 0) {
        state_.pomoRunning = false;
        if (!state_.pomoBreak) state_.pomoCompleted++;
        state_.pomoBreak = !state_.pomoBreak;
        int nextMin = state_.pomoBreak ? 5 : pomoFocusMin_;
        state_.pomoTotalSec = nextMin * 60;
        state_.pomoRemainSec = nextMin * 60;
        res.pomoFinishedChime = true;
        setOsdState(state_.pomoBreak ? "BREAK TIME!" : "FOCUS TIME!", -1, nowMs, 2600);
        if (state_.channel == 5) dirty_ = true;
      }
    }

    return res;
  }

  void showTransientOsd(const std::string& label, uint32_t nowMs, uint32_t ms = 1800) {
    setOsdState(label, -1, nowMs, ms);
  }

  // Gamma-corrected PWM (0..255) with night-mode clamp + manual override
  int computeBacklightPwm(const ClockPort& clock) const {
    int pct = state_.brightness;
    if (state_.screenOff) {
      pct = 0;
    } else if (state_.nightMode && !state_.nightOverride) {
      LocalTime lt;
      if (clock.localTime(lt) && lt.valid) {
        if (lt.hour >= 23 || lt.hour < 7) pct = std::min(pct, 35); // 柔和舒适夜间护眼亮度 (伽马曲线下清晰不刺眼)
      }
    }
    if (pct <= 0) return 0;
    int p = clampInt(pct, 1, 100);
    int pwm = (p * p * 255) / 10000;
    return pwm < 4 ? 4 : pwm;
  }

  bool consumeDirty(bool& outStaticTransition) {
    if (!dirty_) return false;
    dirty_ = false;
    outStaticTransition = staticTransReq_;
    staticTransReq_ = false;
    return true;
  }

  void markSlideShown(uint32_t nowMs) { lastSlideMs_ = nowMs; }
  void updateRuntime(bool wifiOk, bool playing, int audioLvl, const ClockPort& clock) {
    state_.wifiConnected = wifiOk;
    state_.playing = playing;
    state_.audioLevel = audioLvl;
    clock.localTime(state_.time);
    state_.epochSec = clock.epochSec();
  }

  const TvSnapshot& snapshot() const { return state_; }

private:
  static int clampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  bool wakeIfOff(TvAction& act) {
    if (!state_.screenOff) return false;
    state_.screenOff = false;
    act.backlightDirty = true;
    dirty_ = true;
    return true;
  }

  void setOsdState(const std::string& label, int pct, uint32_t nowMs, uint32_t ms) {
    state_.osd.active = true;
    state_.osd.label = label;
    state_.osd.barPct = pct;
    state_.osd.untilMs = nowMs + ms;
  }

  void triggerOsd(const std::string& label, int pct, uint32_t nowMs, uint32_t ms, TvAction& act) {
    setOsdState(label, pct, nowMs, ms);
    act.osdChanged = true;
  }

  void cyclePlayMode(uint32_t nowMs, TvAction& act) {
    if      (state_.playMode == "seq")  { state_.playMode = "one";  triggerOsd("LOOP: ONE",  -1, nowMs, 1800, act); }
    else if (state_.playMode == "one")  { state_.playMode = "rand"; triggerOsd("LOOP: RAND", -1, nowMs, 1800, act); }
    else if (state_.playMode == "rand") { state_.playMode = "once"; triggerOsd("LOOP: ONCE", -1, nowMs, 1800, act); }
    else                                { state_.playMode = "seq";  triggerOsd("LOOP: SEQ",  -1, nowMs, 1800, act); }
    playModeSavePending_ = true;
  }

  void handleKnobRotate(int steps, bool held, uint32_t nowMs, TvAction& act) {
    if (steps == 0) return;
    if (state_.screenOff) {
      state_.screenOff = false;
      act.backlightDirty = true;
      dirty_ = true;
    }
    if (held || state_.knobMode == 2) {
      state_.volPercent = clampInt(state_.volPercent + steps * 4, 0, 100);
      volSavePending_ = true;
      volLastAdjMs_ = nowMs;
      osdPendingBar_ = true;
      osdPendingKind_ = 1;
      act.audio = AudioActionType::SetVolume;
      act.audioValue = state_.volPercent;
    } else if (state_.knobMode == 3) {
      state_.brightness = clampInt(state_.brightness + steps * 5, 10, 100);
      state_.nightOverride = true;
      briSavePending_ = true;
      briLastAdjMs_ = nowMs;
      nightOvrSavePending_ = true;
      osdPendingBar_ = true;
      osdPendingKind_ = 2;
      act.backlightDirty = true;
    } else if (state_.knobMode == 4) {
      if (nowMs - lastDiscreteMs_ > 450) {
        lastDiscreteMs_ = nowMs;
        act.audio = (steps > 0) ? AudioActionType::NextTrack : AudioActionType::PrevTrack;
        triggerOsd(steps > 0 ? "NEXT SONG" : "PREV SONG", -1, nowMs, 1800, act);
      }
    } else if (state_.knobMode == 1) {
      if (nowMs - lastDiscreteMs_ > 320) {
        lastDiscreteMs_ = nowMs;
        if (state_.channel == 5 && !state_.pomoRunning) {
          // 在 CH 06 番茄钟暂停时拧旋钮 (PIC 模式)：直接 ±5 分钟调倒计时时长 (5~60分)，免开网页！
          int curMin = state_.pomoTotalSec / 60;
          int nextMin = clampInt(curMin + (steps > 0 ? 5 : -5), 5, 60);
          pomoFocusMin_ = nextMin;
          state_.pomoBreak = false;
          state_.pomoTotalSec = nextMin * 60;
          state_.pomoRemainSec = nextMin * 60;
          act.pomoPartialRedraw = true;
        } else {
          state_.photoIdx += (steps > 0 ? 1 : -1);
          state_.channel = 0;
          dirty_ = true;
          lastSlideMs_ = nowMs;
        }
      }
    } else {
      if (nowMs - lastDiscreteMs_ > 450) {
        lastDiscreteMs_ = nowMs;
        state_.channel = (state_.channel + (steps > 0 ? 1 : 5)) % 6;
        staticTransReq_ = true;
        dirty_ = true;
      }
    }
  }

  void togglePomo(uint32_t nowMs, TvAction& act) {
    state_.pomoRunning = !state_.pomoRunning;
    lastPomoMs_ = nowMs;
    if (state_.channel == 5) {
      act.pomoPartialRedraw = true;
    } else {
      triggerOsd(state_.pomoRunning ? "POMO START" : "POMO PAUSE", -1, nowMs, 1400, act);
    }
  }

  TvSnapshot state_;
  int pomoFocusMin_ = 25;
  uint32_t lastPomoMs_ = 0;
  bool dirty_ = true;
  bool staticTransReq_ = false;
  uint32_t lastDiscreteMs_ = 0;
  uint32_t lastSlideMs_ = 0;
  uint32_t lastOsdBarMs_ = 0;
  bool osdPendingBar_ = false;
  int  osdPendingKind_ = 0; // 1=VOL, 2=BRI

  bool volSavePending_ = false;
  uint32_t volLastAdjMs_ = 0;
  bool briSavePending_ = false;
  uint32_t briLastAdjMs_ = 0;
  bool knobSavePending_ = false;
  uint32_t knobLastAdjMs_ = 0;
  bool nightSavePending_ = false;
  bool nightOvrSavePending_ = false;
  bool slideSavePending_ = false;
  bool transSavePending_ = false;
  bool playModeSavePending_ = false;
  bool loveDateSavePending_ = false;
};
