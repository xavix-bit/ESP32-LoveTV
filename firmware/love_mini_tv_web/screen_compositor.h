#pragma once
#include "display_driver.h"
#include "tv_controller.h"
#include <cstdio>
#include <ctime>
#include <functional>

// ============================================================================
// ScreenCompositor (Deep Module — Candidate 2)
// Pure snapshot-driven renderer for all 4 Sakura Cafe channels, unified 2-rect
// OSD overlay, and OTA progress overlay. Zero Wi-Fi / NVS / FS leaks.
// ============================================================================

class ScreenCompositor {
public:
  using JpegRenderer = std::function<bool(const std::string& photoPath)>;

  explicit ScreenCompositor(DisplaySurface& surface) : gfx_(surface) {}

  SurfaceGfx& gfx() { return gfx_; }

  void renderBootSplash(const char* fwVer) {
    gfx_.fillScreen(C_DARK);
    char buf[32];
    snprintf(buf, sizeof(buf), "LOVE TV %s", fwVer);
    gfx_.drawTextCenter(160, 108, buf, C_ROSE, C_DARK, 2);
  }

  void renderTransition(int style, uint32_t seed, void (*sleepMs)(uint32_t) = nullptr) {
    gfx_.drawTransition(style, seed, sleepMs);
  }

  void resetOsdCache() { lastOsdWasBar_ = false; }

  // Unified 244x40 bottom-center OSD (auto-tracks bar vs text pill, zero overlap!)
  void renderOsd(const OsdState& osd) {
    if (!osd.active) return;
    if (osd.barPct >= 0) {
      if (!lastOsdWasBar_) {
        gfx_.fillRect(38, 188, 244, 40, C_PINK);
        gfx_.fillRect(40, 190, 240, 36, C_CARD);
      }
      lastOsdWasBar_ = true;
      char pad[12];
      snprintf(pad, sizeof(pad), "%-8s", osd.label.c_str());
      gfx_.drawText(50, 201, pad, C_CREAM, C_CARD, 2);
      const int barX = 156, barY = 203, barW = 112, barH = 10;
      int pct = osd.barPct < 0 ? 0 : (osd.barPct > 100 ? 100 : osd.barPct);
      int fillW = (barW * pct) / 100;
      if (fillW > 0)    gfx_.fillRect(barX, barY, fillW, barH, C_PINK);
      if (fillW < barW) gfx_.fillRect(barX + fillW, barY, barW - fillW, barH, C_DIM);
    } else {
      lastOsdWasBar_ = false;
      gfx_.fillRect(38, 188, 244, 40, C_PINK);
      gfx_.fillRect(40, 190, 240, 36, C_ESPRESSO);
      gfx_.drawTextCenter(160, 201, osd.label.c_str(), C_WHITE, C_ESPRESSO, 2);
    }
  }

  void renderChannel(const TvSnapshot& s, const std::string& photoPath, const JpegRenderer& drawJpeg) {
    lastOsdWasBar_ = false;
    if (s.channel == 0) {
      renderPhotoChannel(photoPath, drawJpeg);
    } else if (s.channel == 1) {
      renderCalendarChannel(s);
    } else if (s.channel == 2) {
      renderClockChannel(s, true, false);
    } else if (s.channel == 3) {
      renderCafeChannel(s, true);
    } else if (s.channel == 4) {
      renderTodoChannel(drawJpeg);
    } else {
      renderPomodoroChannel(s, true);
    }
  }

  void renderClockTopStatus(const TvSnapshot& s) {
    gfx_.fillRect(160, 4, 154, 18, C_DARK);
    gfx_.fillRoundRect(166, 5, 86, 15, 6, C_PINK_DK);
    gfx_.drawTextCenter(209, 9, TvController::knobBadgeLabel(s.knobMode), C_ROSE, C_PINK_DK, 1);
    gfx_.drawWifiBars(294, 7, s.wifiConnected);
  }

  void renderClockChannel(const TvSnapshot& s, bool fullRedraw, bool forceBottom) {
    if (fullRedraw) {
      lastHr_.clear(); lastMn_.clear(); lastSec_.clear(); lastDate_.clear();
      lastVolShown_ = -1; lastPlayShown_ = -1; lastKnobShown_ = s.knobMode;
      gfx_.fillScreen(C_DARK);
      gfx_.fillRoundRect(12, 8, 4, 10, 2, C_PINK);
      gfx_.drawText(22, 9, "LOVE TV / HIFI", C_CYAN, C_DARK, 1);
      gfx_.drawRoundCard(10, 24, 196, 110, 14, C_CARD, C_BORDER);
      gfx_.drawRoundCard(18, 34, 68, 58, 10, C_CARD2, C_BORDER);
      gfx_.drawRoundCard(96, 34, 68, 58, 10, C_CARD2, C_BORDER);
      gfx_.fillCircle(91, 55, 2, C_ROSE);
      gfx_.fillCircle(91, 71, 2, C_ROSE);
      gfx_.fillRoundRect(170, 38, 28, 22, 6, C_PINK_DK);
      renderWeatherCard(s);
      gfx_.drawRoundCard(10, 142, 300, 88, 14, C_CARD2, C_BORDER);
      gfx_.drawVinylStatic(44, 186, 26);
    } else if (forceBottom) {
      lastVolShown_ = -1; lastPlayShown_ = -1;
      gfx_.drawRoundCard(10, 142, 300, 88, 14, C_CARD2, C_BORDER);
      gfx_.drawVinylStatic(44, 186, 26);
    }

    if (lastKnobShown_ != s.knobMode) {
      lastKnobShown_ = s.knobMode;
      renderClockTopStatus(s);
    }

    char hrBuf[12] = "--", mnBuf[12] = "--", secBuf[12] = "--";
    char dateBuf[36] = "SYNCING NTP";
    static const char* WDAYS[7] = {"SUN","MON","TUE","WED","THU","FRI","SAT"};
    if (s.time.valid) {
      snprintf(hrBuf,  sizeof(hrBuf),  "%02d", s.time.hour);
      snprintf(mnBuf,  sizeof(mnBuf),  "%02d", s.time.min);
      snprintf(secBuf, sizeof(secBuf), "%02d", s.time.sec);
      snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d  %s",
               s.time.year, s.time.month, s.time.day, WDAYS[s.time.wday % 7]);
    }

    if (lastHr_ != hrBuf) {
      lastHr_ = hrBuf;
      gfx_.drawTextCenter(52, 48, hrBuf, C_CREAM, C_CARD2, 4);
      gfx_.fillRect(20, 62, 64, 2, C_CARD);
    }
    if (lastMn_ != mnBuf) {
      lastMn_ = mnBuf;
      gfx_.drawTextCenter(130, 48, mnBuf, C_CREAM, C_CARD2, 4);
      gfx_.fillRect(98, 62, 64, 2, C_CARD);
    }
    if (lastSec_ != secBuf) {
      lastSec_ = secBuf;
      gfx_.drawTextCenter(184, 43, secBuf, C_ROSE, C_PINK_DK, 2);
    }
    if (lastDate_ != dateBuf) {
      lastDate_ = dateBuf;
      gfx_.fillRoundRect(20, 102, 176, 22, 8, C_DARK);
      gfx_.drawTextCenter(108, 109, dateBuf, C_CYAN, C_DARK, 1);
    }

    int pFlag = s.playing ? 1 : 0;
    if (lastPlayShown_ != pFlag) {
      lastPlayShown_ = pFlag;
      gfx_.fillCircle(90, 156, 4, s.playing ? C_MINT : C_DIM);
      gfx_.drawText(100, 152, s.playing ? "ON AIR - PLAYING" : "K0: PLAY MUSIC  ",
                    s.playing ? C_CREAM : C_GRAY, C_CARD2, 1);
    }
    if (lastVolShown_ != s.volPercent) {
      lastVolShown_ = s.volPercent;
      char vTag[16];
      snprintf(vTag, sizeof(vTag), "VOL %3d%%", s.volPercent);
      gfx_.drawText(246, 152, vTag, C_ROSE, C_CARD2, 1);
    }
    if (!s.osd.active) renderVisualizer(s.playing, s.audioLevel);
  }

  void renderVisualizer(bool active, int audioLvl, uint32_t randSeed = 0) {
    static const uint16_t BAR_COL[10] = {
      C_ROSE, C_PINK, C_PINK, C_ORANGE, C_GOLD,
      C_GOLD, C_ORANGE, C_PINK, C_PINK, C_ROSE
    };
    static const uint8_t BAND_W[10] = {62, 78, 90, 98, 100, 98, 92, 82, 72, 58};
    const int baseX = 86, topY = 172, barW = 14, totalH = 46, maxH = 42;
    uint16_t bgSw   = rgb565Swap(C_CARD2);
    uint16_t peakSw = rgb565Swap(C_CREAM);
    uint16_t dimSw  = rgb565Swap(C_DIM);
    uint16_t* buf   = gfx_.scratchBuf();

    if (active) {
      miniSpin_ = (miniSpin_ + 1) & 7;
      gfx_.updateVinylSpin(44, 186, 26, miniSpin_);
    }

    uint32_t rng = randSeed ^ (miniSpin_ * 2654435761u + 17u);
    for (int i = 0; i < 10; i++) {
      int targetH = 3;
      if (active) {
        rng = rng * 1664525u + 1013904223u;
        int jitter = (int)((rng >> 16) % 11) - 4;
        int scaled = (audioLvl * BAND_W[i]) / 100 + jitter;
        targetH = scaled * maxH / 100;
        if (targetH < 4) targetH = 4;
        if (targetH > maxH) targetH = maxH;
      }
      if (targetH > smoothH_[i]) smoothH_[i] = (uint8_t)targetH;
      else if (smoothH_[i] > targetH) {
        int dec = (int)smoothH_[i] - 4;
        smoothH_[i] = (uint8_t)(dec > targetH ? dec : targetH);
      }
      int h = smoothH_[i];
      if (h >= visPeak_[i]) visPeak_[i] = h;
      else if (visPeak_[i] > 3) visPeak_[i] -= 1;

      uint16_t colSw = active ? rgb565Swap(BAR_COL[i]) : dimSw;
      int barTop  = totalH - h;
      int peakRow = totalH - visPeak_[i] - 3;

      for (int row = 0; row < totalH; row++) {
        uint16_t pix = bgSw;
        if (row >= barTop) pix = colSw;
        else if (active && row >= peakRow && row < peakRow + 2) pix = peakSw;
        int base = row * barW;
        for (int c = 0; c < barW; c++) buf[base + c] = pix;
      }
      gfx_.surface().blitRgb565(baseX + i * 21, topY, barW, totalH, buf);
    }
  }

  void restoreCafeBottom() {
    gfx_.fillRect(14, 184, 292, 44, C_CARD);
    gfx_.drawRoundCard(24, 188, 272, 30, 12, C_CARD2, C_BORDER);
    gfx_.fillRect(42, 202, 20, 2, C_PINK);
    gfx_.fillRect(258, 202, 20, 2, C_PINK);
    gfx_.drawTextCenter(160, 196, "SAKURA CAFE", C_CREAM, C_CARD2, 2);
  }

  void restorePomoBottom(const TvSnapshot& s) {
    gfx_.fillRect(16, 182, 288, 44, C_CARD);
    lastPomoRun_ = -1;
    gfx_.drawTextCenter(160, 206, "DBL-CLICK: START/PAUSE | PIC: MIN", C_GRAY, C_CARD, 1);
    renderPomodoroChannel(s, false);
  }

  void renderCafeChannel(const TvSnapshot&, bool reset) {
    if (reset) {
      gfx_.fillScreen(C_DARK);
      gfx_.drawRoundCard(10, 10, 300, 220, 16, C_CARD, C_BORDER);
      for (int i = 0; i < 12; i++) {
        int ax = 20 + i * 23;
        uint16_t ac = (i % 2 == 0) ? C_PINK : C_PINK_DK;
        gfx_.fillRect(ax, 12, 23, 12, ac);
        gfx_.fillCircle(ax + 11, 24, 6, ac);
      }
      gfx_.drawRoundCard(24, 44, 134, 134, 16, C_CARD2, C_BORDER);
      gfx_.drawVinylStatic(91, 111, 52);
      gfx_.drawCoffeeCup(234, 132, 0, C_CARD);
      gfx_.fillRoundRect(184, 162, 100, 14, 6, C_PINK_DK);
      gfx_.drawTextCenter(234, 165, "LATTE TIME", C_ROSE, C_PINK_DK, 1);
      gfx_.drawRoundCard(24, 188, 272, 30, 12, C_CARD2, C_BORDER);
      gfx_.fillRect(42, 202, 20, 2, C_PINK);
      gfx_.fillRect(258, 202, 20, 2, C_PINK);
      gfx_.drawTextCenter(160, 196, "SAKURA CAFE", C_CREAM, C_CARD2, 2);
      cafeFrame_ = 0;
    }

    cafeFrame_++;
    gfx_.updateVinylSpin(91, 111, 52, cafeFrame_);
    if (cafeFrame_ % 2 == 0) gfx_.drawCoffeeSteam(234, 116, cafeFrame_ / 2, C_CARD);

    for (int i = 0; i < 5; i++) {
      gfx_.fillRect(px_[i], py_[i], 5, 4, C_CARD);
      py_[i] += 3;
      px_[i] += ((cafeFrame_ + i) % 3 == 0) ? -1 : 1;
      if (py_[i] > 94) { py_[i] = 36; px_[i] = 172 + ((i * 29 + cafeFrame_ * 7) % 120); }
      if (px_[i] < 168) px_[i] = 292;
      if (px_[i] > 294) px_[i] = 170;
      gfx_.fillRect(px_[i], py_[i], 5, 4, (i % 2 == 0) ? C_PINK : C_PINK_DK);
    }
  }

  void renderOtaBegin() {
    lastOtaPct_ = -1;
    gfx_.fillScreen(C_DARK);
    gfx_.fillRect(16, 16, 288, 208, C_CARD);
    gfx_.fillRect(16, 16, 288, 5, C_PINK);
    gfx_.drawText(56, 56, "CLOUD OTA UPDATE", C_PINK, C_CARD, 2);
    gfx_.drawText(64, 90, "DOWNLOADING...", C_CREAM, C_CARD, 2);
    gfx_.fillRect(40, 134, 240, 18, C_DIM);
  }

  void renderOtaProgress(int pct) {
    pct = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
    if (pct == lastOtaPct_ || (pct % 3 != 0 && pct != 100)) return;
    lastOtaPct_ = pct;
    int w = (240 * pct) / 100;
    if (w > 0) gfx_.fillRect(40, 134, w, 18, C_PINK);
    char b[16];
    snprintf(b, sizeof(b), "%3d%%  ", pct);
    gfx_.drawText(132, 166, b, C_GOLD, C_CARD, 2);
  }

  void renderOtaFailed() {
    gfx_.drawText(60, 166, "OTA FAILED!     ", C_RED, C_CARD, 2);
  }

private:
  static const char* weatherLabel(int code) {
    if (code == 0)  return "SUNNY";
    if (code <= 3)  return "CLOUDY";
    if (code <= 48) return "FOGGY";
    if (code <= 67) return "RAINY";
    if (code <= 77) return "SNOWY";
    if (code <= 82) return "SHOWER";
    if (code >= 95) return "STORM";
    return "CLEAR";
  }

  static int calcLoveDays(const std::string& dateStr, int64_t epochSec) {
    int y = 2024, m = 5, d = 20;
    if (sscanf(dateStr.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return 520;
    if (epochSec < 1700000000LL) return 520;
    struct tm startTm = {};
    startTm.tm_year = y - 1900;
    startTm.tm_mon  = m - 1;
    startTm.tm_mday = d;
    time_t t0 = mktime(&startTm);
    int diff = (int)((epochSec - (int64_t)t0) / 86400LL);
    return diff > 1 ? diff : 1;
  }

  void renderPhotoChannel(const std::string& photoPath, const JpegRenderer& drawJpeg) {
    if (!photoPath.empty() && drawJpeg && drawJpeg(photoPath)) return;
    gfx_.fillScreen(C_DARK);
    gfx_.drawRoundCard(14, 14, 292, 212, 16, C_CARD, C_BORDER);
    gfx_.drawGradBar(28, 16, 264, 4);
    gfx_.drawCameraIcon(160, 92);
    gfx_.drawTextCenter(160, 142, "POLAROID ALBUM", C_CREAM, C_CARD, 2);
    gfx_.drawTextCenter(160, 174, "UPLOAD AT LOVETV.LOCAL", C_CYAN, C_CARD, 2);
  }

  void renderTodoChannel(const JpegRenderer& drawJpeg) {
    if (drawJpeg && drawJpeg("/todo_card.jpg")) return;
    gfx_.fillScreen(C_DARK);
    gfx_.drawRoundCard(12, 12, 296, 216, 16, C_CARD, C_BORDER);
    gfx_.fillRoundRect(13, 13, 294, 34, 14, C_PINK);
    gfx_.fillRect(13, 32, 294, 15, C_PINK);
    gfx_.fillRoundRect(24, 23, 4, 14, 2, C_WHITE);
    gfx_.drawText(36, 23, "CAFE TO-DO LIST", C_WHITE, C_PINK, 2);
    gfx_.fillRoundRect(246, 22, 50, 16, 6, C_PINK_DK);
    gfx_.drawTextCenter(271, 26, "CH 05", C_ROSE, C_PINK_DK, 1);

    for (int i = 0; i < 3; i++) {
      int ry = 66 + i * 42;
      gfx_.drawRoundCard(28, ry, 264, 32, 10, C_CARD2, C_BORDER);
      gfx_.drawRoundCard(38, ry + 7, 18, 18, 5, C_WHITE, C_PINK);
      gfx_.fillRoundRect(66, ry + 13, 150 - i * 24, 6, 3, C_DIM);
    }
    gfx_.drawTextCenter(160, 202, "ADD TASKS AT LOVETV.LOCAL", C_CYAN, C_CARD, 1);
  }

public:
  void renderPomodoroChannel(const TvSnapshot& s, bool fullRedraw) {
    if (fullRedraw) {
      lastPomoMin_ = -1; lastPomoSec_ = -1; lastPomoRun_ = -1; lastPomoPct_ = -1;
      lastPomoBreak_ = -1; lastPomoDone_ = -1;
      gfx_.fillScreen(C_DARK);
      // 顶部状态栏
      gfx_.fillRoundRect(12, 8, 4, 10, 2, C_PINK);
      gfx_.drawText(22, 9, "POMODORO / CAFE", C_CYAN, C_DARK, 1);
      gfx_.fillRoundRect(256, 5, 52, 15, 6, C_PINK_DK);
      gfx_.drawTextCenter(282, 9, "CH 06", C_ROSE, C_PINK_DK, 1);

      // 主卡片
      gfx_.drawRoundCard(12, 26, 296, 202, 16, C_CARD, C_BORDER);

      // 中央大号翻页倒计时双格
      gfx_.drawRoundCard(36, 70, 108, 76, 12, C_CARD2, C_BORDER);
      gfx_.drawRoundCard(176, 70, 108, 76, 12, C_CARD2, C_BORDER);
      gfx_.fillCircle(160, 98, 4, C_ROSE);
      gfx_.fillCircle(160, 118, 4, C_ROSE);

      // 底部进度条底槽 + 提示
      gfx_.fillRoundRect(28, 164, 264, 12, 6, C_DIM);
      gfx_.drawTextCenter(160, 206, "DBL-CLICK: START/PAUSE | PIC: MIN", C_GRAY, C_CARD, 1);
    }

    if (s.pomoCompleted != lastPomoDone_) {
      lastPomoDone_ = s.pomoCompleted;
      char dBuf[24];
      snprintf(dBuf, sizeof(dBuf), "DONE: %d", s.pomoCompleted);
      gfx_.fillRoundRect(184, 5, 66, 15, 6, C_CARD2);
      gfx_.drawTextCenter(217, 9, dBuf, C_CREAM, C_CARD2, 1);
    }

    int brkFlag = s.pomoBreak ? 1 : 0;
    if (brkFlag != lastPomoBreak_) {
      lastPomoBreak_ = brkFlag;
      lastPomoPct_ = -1;
      uint16_t pillBg = s.pomoBreak ? C_CARD2 : C_PINK_DK;
      uint16_t pillFg = s.pomoBreak ? C_GOLD  : C_ROSE;
      gfx_.fillRoundRect(92, 38, 136, 22, 10, pillBg);
      gfx_.drawTextCenter(160, 45, s.pomoBreak ? "BREAK TIME" : "FOCUS TIME", pillFg, pillBg, 1);
    }

    int rem = s.pomoRemainSec < 0 ? 0 : s.pomoRemainSec;
    int mm = rem / 60, ss = rem % 60;
    if (mm != lastPomoMin_) {
      lastPomoMin_ = mm;
      char b[16]; snprintf(b, sizeof(b), "%02d", mm);
      gfx_.drawTextCenter(90, 90, b, C_CREAM, C_CARD2, 5);
      gfx_.fillRect(38, 107, 104, 2, C_CARD);
    }
    if (ss != lastPomoSec_) {
      lastPomoSec_ = ss;
      char b[16]; snprintf(b, sizeof(b), "%02d", ss);
      gfx_.drawTextCenter(230, 90, b, C_CREAM, C_CARD2, 5);
      gfx_.fillRect(178, 107, 104, 2, C_CARD);
    }

    int runFlag = s.pomoRunning ? 1 : 0;
    if (runFlag != lastPomoRun_) {
      lastPomoRun_ = runFlag;
      gfx_.fillRoundRect(104, 184, 112, 16, 6, C_CARD);
      gfx_.fillCircle(122, 192, 4, s.pomoRunning ? C_MINT : C_GOLD);
      gfx_.drawText(132, 188, s.pomoRunning ? "RUNNING" : "PAUSED ", s.pomoRunning ? C_CREAM : C_CYAN, C_CARD, 1);
    }

    int tot = s.pomoTotalSec > 0 ? s.pomoTotalSec : 1;
    int elapsed = tot - rem;
    int pct = (elapsed * 100) / tot;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    if (pct != lastPomoPct_) {
      lastPomoPct_ = pct;
      gfx_.fillRoundRect(28, 164, 264, 12, 6, C_DIM);
      int fw = (264 * pct) / 100;
      if (fw >= 8) gfx_.fillRoundRect(28, 164, fw, 12, 6, s.pomoBreak ? C_MINT : C_PINK);
    }
  }

private:

  void renderCalendarChannel(const TvSnapshot& s) {
    int days = calcLoveDays(s.loveDate, s.epochSec);
    int weeks = days / 7;
    int yrs10 = (days * 10) / 365;
    int nextMile = ((days / 100) + 1) * 100;
    int milePct = days % 100;
    if (milePct < 1) milePct = 1;

    gfx_.fillScreen(C_DARK);
    gfx_.fillRoundRect(14, 9, 4, 10, 2, C_PINK);
    gfx_.drawText(24, 10, "CALENDAR / CAFE EDITION", C_CYAN, C_DARK, 1);
    gfx_.fillRoundRect(246, 6, 62, 16, 6, C_PINK_DK);
    gfx_.drawTextCenter(277, 10, "CH 02", C_ROSE, C_PINK_DK, 1);

    gfx_.drawRoundCard(12, 32, 166, 144, 14, C_CARD, C_BORDER);
    gfx_.fillRoundRect(13, 33, 164, 28, 12, C_PINK);
    gfx_.fillRect(13, 49, 164, 12, C_PINK);
    for (int rx = 46; rx <= 140; rx += 94) {
      gfx_.fillCircle(rx, 40, 4, C_ESPRESSO);
      gfx_.fillRoundRect(rx - 3, 25, 6, 16, 3, C_CARD);
      gfx_.fillRect(rx - 1, 27, 2, 12, C_LATTE);
    }
    gfx_.drawTextCenter(95, 42, "TOGETHER", C_WHITE, C_PINK, 2);

    char numBuf[16];
    snprintf(numBuf, sizeof(numBuf), "%d", days);
    gfx_.drawTextCenter(95, 76, numBuf, C_CREAM, C_CARD, days >= 1000 ? 4 : 5);
    gfx_.drawTextCenter(95, 122, "DAYS", C_ROSE, C_CARD, 2);

    char mBuf[24], pBuf[16];
    snprintf(mBuf, sizeof(mBuf), "NEXT %dD", nextMile);
    snprintf(pBuf, sizeof(pBuf), "%d%%", milePct);
    gfx_.drawText(24, 145, mBuf, C_CYAN, C_CARD, 1);
    gfx_.drawText(142, 145, pBuf, C_GOLD, C_CARD, 1);
    gfx_.fillRoundRect(24, 158, 142, 8, 4, C_DIM);
    int barW = (142 * milePct) / 100;
    gfx_.fillRoundRect(24, 158, barW > 8 ? barW : 8, 8, 4, C_PINK);

    gfx_.drawRoundCard(186, 32, 122, 144, 14, C_CARD, C_BORDER);
    gfx_.drawCoffeeCup(246, 80, 0, C_CARD);

    char wBuf[24], yBuf[24];
    snprintf(wBuf, sizeof(wBuf), "%d WEEKS", weeks);
    snprintf(yBuf, sizeof(yBuf), "%d.%d YRS", yrs10 / 10, yrs10 % 10);
    gfx_.fillRoundRect(196, 114, 102, 22, 8, C_CARD2);
    gfx_.drawTextCenter(247, 121, wBuf, C_CREAM, C_CARD2, 1);
    gfx_.fillRoundRect(196, 142, 102, 22, 8, C_PINK_DK);
    gfx_.drawTextCenter(247, 149, yBuf, C_ROSE, C_PINK_DK, 1);

    gfx_.drawRoundCard(12, 184, 296, 44, 12, C_CARD2, C_BORDER);
    gfx_.fillCircle(12, 206, 7, C_DARK);
    gfx_.fillCircle(308, 206, 7, C_DARK);
    gfx_.fillRect(30, 205, 16, 2, C_PINK);
    gfx_.fillRect(274, 205, 16, 2, C_PINK);
    char subBuf[48];
    snprintf(subBuf, sizeof(subBuf), "SINCE %s", s.loveDate.c_str());
    gfx_.drawTextCenter(160, 199, subBuf, C_CREAM, C_CARD2, 2);
  }

  void renderWeatherCard(const TvSnapshot& s) {
    renderClockTopStatus(s);
    gfx_.drawRoundCard(214, 24, 96, 110, 14, C_CARD, C_BORDER);
    if (s.weatherCode >= 0 && s.weatherTemp > -90.0f) {
      gfx_.drawWeatherIcon(262, 54, s.weatherCode);
      char tBuf[24];
      snprintf(tBuf, sizeof(tBuf), "%.0fC", s.weatherTemp);
      gfx_.drawTextCenter(262, 82, tBuf, C_GOLD, C_CARD, 2);
      gfx_.drawTextCenter(262, 106, weatherLabel(s.weatherCode), C_CREAM, C_CARD, 1);
      std::string cShort = s.weatherCity.substr(0, 10);
      gfx_.drawTextCenter(262, 118, cShort.c_str(), C_CYAN, C_CARD, 1);
    } else {
      gfx_.drawTextCenter(262, 66, "WEATHER", C_GRAY, C_CARD, 1);
      gfx_.drawTextCenter(262, 82, "WAIT...", C_CYAN, C_CARD, 1);
    }
  }

  SurfaceGfx gfx_;
  std::string lastHr_, lastMn_, lastSec_, lastDate_;
  int lastVolShown_ = -1;
  int lastPlayShown_ = -1;
  int lastKnobShown_ = -1;
  int visPeak_[10] = {0};
  uint8_t smoothH_[10] = {3};
  uint8_t miniSpin_ = 0;
  uint8_t cafeFrame_ = 0;
  int px_[5] = {174, 206, 268, 294, 232};
  int py_[5] = {44,  68,  48,  86,  54};
  int lastOtaPct_ = -1;
  bool lastOsdWasBar_ = false;
  int lastPomoMin_ = -1;
  int lastPomoSec_ = -1;
  int lastPomoRun_ = -1;
  int lastPomoPct_ = -1;
  int lastPomoBreak_ = -1;
  int lastPomoDone_ = -1;
};
