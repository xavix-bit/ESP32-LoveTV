#pragma once
#include "platform_ports.h"
#include <cmath>
#include <cstring>
#include <algorithm>

#ifdef ARDUINO
#include <Arduino.h>
#include <SPI.h>
#include <FS.h>
extern "C" {
  #include "tjpgd.h"
}
#endif

// ============================================================================
// DisplayDriver (Deep Module — Candidate 2)
// Pure SurfaceGfx primitives + Sakura Cafe palette + ESP32 ST7789 SPI adapter.
// ============================================================================

static constexpr int TFT_W = 320;
static constexpr int TFT_H = 240;

// 奶油白 / 樱花粉 / 咖啡棕 RGB565 调色板
#define C_BLACK    0x0000
#define C_WHITE    0xFFFF
#define C_CREAM    0x59C5  // #5A3A2E 咸啡深棕 (主文字)
#define C_DARK     0xFFBD  // #FBF4EE 奶油白屏幕底
#define C_CARD     0xFFDE  // #FFF9F5 暖白卡片底
#define C_CARD2    0xFF5D  // #FCE8EE 浅樱粉内嵌子卡片
#define C_BORDER   0xF67A  // #F3CCD6 柔粉描边
#define C_ORANGE   0xCBC9  // #C97B4B 拿铁棕橙
#define C_GOLD     0xBBA7  // #B8743C 焦糖咸啡
#define C_PINK     0xFBF5  // #FF7FA8 樱花粉
#define C_PINK_DK  0xFEDC  // #FFD9E4 浅樱粉底晕
#define C_ROSE     0xF1CF  // #F33A7B 玫瑰粉
#define C_RED      0xE9A7  // #EC343C 提示红
#define C_MINT     0x5F36  // #58E6B0 薄荷绿
#define C_CYAN     0x9B4A  // #9A6B55 摩卡棕 (副文字)
#define C_GRAY     0xA470  // #A58F86 柔和咖灰
#define C_DIM      0xEEDA  // #EBD9D2 浅粉空槽
#define C_CLOUD    0xCE9C  // #C9D3E3 云朵灰蓝
#define C_CLOUD2   0xDF3E  // #DDE5F0 云朵高光
#define C_RAIN     0x6D5B  // #6FA8DC 雨滴蓝
#define C_ESPRESSO 0x3923  // #3D241C 浓缩深咖
#define C_LATTE    0xE636  // #E5C3B3 拿铁奶泡棕

inline uint16_t rgb565Swap(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

class SurfaceGfx {
public:
  explicit SurfaceGfx(DisplaySurface& surface) : s_(surface) {}

  DisplaySurface& surface() { return s_; }

  void fillRect(int x, int y, int w, int h, uint16_t color) {
    s_.fillRect(x, y, w, h, color);
  }

  void fillScreen(uint16_t color) {
    s_.fillRect(0, 0, s_.width(), s_.height(), color);
  }

  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t color) {
    if (r <= 0) { s_.fillRect(x, y, w, h, color); return; }
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    s_.fillRect(x, y + r, w, h - 2 * r, color);
    for (int dy = 0; dy < r; dy++) {
      int dx = r - (int)std::sqrt((float)(r * r - (r - dy) * (r - dy)));
      s_.fillRect(x + dx, y + dy, w - 2 * dx, 1, color);
      s_.fillRect(x + dx, y + h - 1 - dy, w - 2 * dx, 1, color);
    }
    s_.yieldNow();
  }

  void drawRoundCard(int x, int y, int w, int h, int r, uint16_t fill, uint16_t border) {
    fillRoundRect(x, y, w, h, r, border);
    fillRoundRect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, fill);
  }

  void fillCircle(int cx, int cy, int r, uint16_t color) {
    if (r <= 0) return;
    for (int dy = -r; dy <= r; dy++) {
      int dx = (int)std::sqrt((float)(r * r - dy * dy));
      s_.fillRect(cx - dx, cy + dy, 2 * dx + 1, 1, color);
      if ((dy & 15) == 0) s_.yieldNow();
    }
  }

  void drawGradBar(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (w > TFT_W) w = TFT_W;
    static uint16_t rowBuf[TFT_W];
    for (int i = 0; i < w; i++) {
      float t = (float)i / (w > 1 ? (w - 1) : 1);
      uint8_t r = (uint8_t)(255 * (1.0f - t) + 184 * t);
      uint8_t g = (uint8_t)(127 * (1.0f - t) + 116 * t);
      uint8_t b = (uint8_t)(168 * (1.0f - t) +  60 * t);
      uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
      rowBuf[i] = rgb565Swap(c);
    }
    for (int row = 0; row < h; row++) {
      s_.blitRgb565(x, y + row, w, 1, rowBuf);
    }
  }

  static const uint8_t* asciiGlyph(char c) {
    static const uint8_t FONT[][5] = {
      {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
      {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
      {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
      {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
      {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
      {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
      {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
      {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
      {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
      {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
      {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
      {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
      {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
      {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
      {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
      {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
      {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
      {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
      {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
      {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}
    };
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c < 32 || c > 90) c = ' ';
    return FONT[c - 32];
  }

  void drawText(int x, int y, const char* str, uint16_t fg, uint16_t bg, int scale = 2) {
    uint16_t fgSw = rgb565Swap(fg);
    uint16_t bgSw = rgb565Swap(bg);
    bool fastBlock = (bg != 0x0001 && scale >= 1 && scale <= 6);
    int cw = 6 * scale, ch = 7 * scale;

    while (*str) {
      const uint8_t* g = asciiGlyph(*str++);
      if (fastBlock && x >= 0 && y >= 0 && x + cw <= s_.width() && y + ch <= s_.height()) {
        for (int row = 0; row < 7; row++) {
          for (int col = 0; col < 6; col++) {
            uint16_t pix = (col < 5 && (g[col] & (1 << row))) ? fgSw : bgSw;
            for (int sy = 0; sy < scale; sy++) {
              int base = (row * scale + sy) * cw + col * scale;
              for (int sx = 0; sx < scale; sx++) charBuf_[base + sx] = pix;
            }
          }
        }
        s_.blitRgb565(x, y, cw, ch, charBuf_);
      } else {
        for (int col = 0; col < 5; col++) {
          for (int row = 0; row < 7; row++) {
            uint16_t colr = (g[col] & (1 << row)) ? fg : bg;
            if (colr != bg || bg != 0x0001) {
              s_.fillRect(x + col * scale, y + row * scale, scale, scale, colr);
            }
          }
        }
        if (bg != 0x0001) s_.fillRect(x + 5 * scale, y, scale, 7 * scale, bg);
      }
      x += cw;
    }
  }

  void drawTextCenter(int cx, int y, const char* str, uint16_t fg, uint16_t bg, int scale = 2) {
    int w = (int)std::strlen(str) * 6 * scale;
    drawText(cx - w / 2, y, str, fg, bg, scale);
  }

  void drawHeart(int cx, int cy, int s, uint16_t color, bool glossy = false) {
    static const uint16_t HEART[9] = {
      0b00110001100, 0b01111011110, 0b11111111111, 0b11111111111, 0b11111111111,
      0b01111111110, 0b00111111100, 0b00011111000, 0b00001110000
    };
    int x0 = cx - (11 * s) / 2;
    int y0 = cy - (9 * s) / 2;
    for (int r = 0; r < 9; r++) {
      int c = 0;
      while (c < 11) {
        if (!(HEART[r] & (1 << (10 - c)))) { c++; continue; }
        int start = c;
        while (c < 11 && (HEART[r] & (1 << (10 - c)))) c++;
        s_.fillRect(x0 + start * s, y0 + r * s, (c - start) * s, s, color);
      }
    }
    if (glossy) {
      s_.fillRect(x0 + 2 * s, y0 + 2 * s, 2 * s, s, C_WHITE);
      s_.fillRect(x0 + 2 * s, y0 + 3 * s, s, s, C_WHITE);
    }
  }

  void drawSakura(int cx, int cy, int r, uint16_t petalCol = C_PINK, uint16_t centerCol = C_GOLD) {
    static const int8_t DX[5] = { 0,  9,  6, -6, -9};
    static const int8_t DY[5] = {-9, -3,  8,  8, -3};
    int pr = r / 2 > 2 ? r / 2 : 2;
    for (int i = 0; i < 5; i++) {
      fillCircle(cx + (DX[i] * r) / 10, cy + (DY[i] * r) / 10, pr, petalCol);
    }
    fillCircle(cx, cy, r / 3 > 1 ? r / 3 : 1, centerCol);
  }

  void drawCameraIcon(int cx, int cy) {
    fillRoundRect(cx - 38, cy - 22, 76, 50, 10, C_CREAM);
    fillRoundRect(cx - 38, cy - 22, 76, 16, 8, C_CARD2);
    s_.fillRect(cx - 38, cy - 12, 76, 6, C_CARD2);
    fillRoundRect(cx - 14, cy - 30, 28, 12, 4, C_BORDER);
    fillCircle(cx + 24, cy - 15, 4, C_ROSE);
    s_.fillRect(cx - 28, cy - 18, 10, 6, C_GOLD);
    fillCircle(cx, cy + 5, 17, C_LATTE);
    fillCircle(cx, cy + 5, 13, C_ESPRESSO);
    fillCircle(cx, cy + 5, 8, C_CYAN);
    fillCircle(cx - 3, cy + 2, 3, C_WHITE);
  }

  void drawCoffeeSteam(int cx, int topY, int phase, uint16_t bgCol) {
    s_.fillRect(cx - 16, topY - 18, 32, 18, bgCol);
    int off = (phase % 2 == 0) ? 0 : 2;
    for (int i = -1; i <= 1; i++) {
      int sx = cx + i * 10;
      int sy = topY - 4 - ((phase + i + 2) % 3) * 3;
      s_.fillRect(sx + off - 1, sy - 6, 2, 5, C_CYAN);
      s_.fillRect(sx - off,     sy - 11, 2, 5, C_LATTE);
    }
  }

  void drawCoffeeCup(int cx, int cy, int steamPhase = 0, uint16_t bgCol = C_CARD) {
    // 杯碟 (带咖色轮廓增强白底辨识度)
    fillRoundRect(cx - 29, cy + 15, 58, 9, 4, C_CYAN);
    fillRoundRect(cx - 27, cy + 16, 54, 7, 3, C_BORDER);
    s_.fillRect(cx - 20, cy + 16, 40, 2, C_WHITE);
    // 把手
    fillRoundRect(cx + 16, cy - 7, 13, 18, 5, C_CYAN);
    fillRoundRect(cx + 18, cy - 3, 7, 10, 3, bgCol);
    // 奶油白杯身 + 咖色细描边 + 樱花杯套
    fillRoundRect(cx - 21, cy - 15, 42, 33, 8, C_CYAN);
    fillRoundRect(cx - 19, cy - 13, 38, 29, 7, C_WHITE);
    s_.fillRect(cx - 19, cy - 13, 38, 6, C_WHITE);
    s_.fillRect(cx - 19, cy - 2, 38, 10, C_PINK_DK);
    fillCircle(cx, cy + 3, 3, C_ROSE);
    // 咖啡液面 + 拉花高光
    fillRoundRect(cx - 17, cy - 14, 34, 6, 3, C_GOLD);
    s_.fillRect(cx - 6, cy - 12, 8, 2, C_WHITE);
    drawCoffeeSteam(cx, cy - 16, steamPhase, bgCol);
  }

  void drawVinylStatic(int cx, int cy, int r) {
    fillCircle(cx, cy, r, C_ESPRESSO);
    int lr = (r * 36 / 100) > 8 ? (r * 36 / 100) : 8;
    fillCircle(cx, cy, lr, C_PINK);
    fillCircle(cx, cy, (r / 12) > 2 ? (r / 12) : 2, C_WHITE);
    fillCircle(cx + r - 2, cy - r + 8, 5, C_LATTE);
    s_.fillRect(cx + r - 4, cy - r + 12, 3, r - 4, C_LATTE);
    s_.fillRect(cx + r - 9, cy + 4, 8, 5, C_ROSE);
  }

  void updateVinylSpin(int cx, int cy, int r, int step) {
    static const int8_t COS8[8] = {10,  7,  0, -7, -10, -7,  0,  7};
    static const int8_t SIN8[8] = { 0,  7, 10,  7,   0, -7,-10, -7};
    int gr = r - 10;
    int prev = (step + 7) & 7;
    int cur  = step & 7;
    s_.fillRect(cx + (COS8[prev] * gr) / 10 - 2, cy + (SIN8[prev] * gr) / 10 - 2, 4, 4, C_ESPRESSO);
    s_.fillRect(cx - (COS8[prev] * gr) / 10 - 2, cy - (SIN8[prev] * gr) / 10 - 2, 4, 4, C_ESPRESSO);
    s_.fillRect(cx + (COS8[cur]  * gr) / 10 - 2, cy + (SIN8[cur]  * gr) / 10 - 2, 4, 4, C_LATTE);
    s_.fillRect(cx - (COS8[cur]  * gr) / 10 - 2, cy - (SIN8[cur]  * gr) / 10 - 2, 4, 4, C_PINK_DK);
  }

  void drawWifiBars(int x, int y, bool ok) {
    uint16_t c = ok ? C_MINT : C_DIM;
    s_.fillRect(x,      y + 6, 3, 4, c);
    s_.fillRect(x + 5,  y + 3, 3, 7, c);
    s_.fillRect(x + 10, y,     3, 10, c);
  }

  void drawWeatherIcon(int cx, int cy, int code) {
    if (code == 0) {
      fillCircle(cx, cy, 10, C_GOLD);
      fillCircle(cx, cy, 7, C_ORANGE);
      fillCircle(cx - 2, cy - 2, 3, C_CARD);
      s_.fillRect(cx - 1, cy - 16, 2, 4, C_GOLD);
      s_.fillRect(cx - 1, cy + 12, 2, 4, C_GOLD);
      s_.fillRect(cx - 16, cy - 1, 4, 2, C_GOLD);
      s_.fillRect(cx + 12, cy - 1, 4, 2, C_GOLD);
      s_.fillRect(cx - 11, cy - 11, 3, 3, C_GOLD);
      s_.fillRect(cx + 9,  cy - 11, 3, 3, C_GOLD);
      s_.fillRect(cx - 11, cy + 9,  3, 3, C_GOLD);
      s_.fillRect(cx + 9,  cy + 9,  3, 3, C_GOLD);
    } else if (code <= 48) {
      fillCircle(cx - 6, cy + 2, 7, C_CLOUD);
      fillCircle(cx + 6, cy + 3, 6, C_CLOUD);
      fillCircle(cx, cy - 3, 8, C_CLOUD2);
      s_.fillRect(cx - 11, cy + 3, 22, 6, C_CLOUD);
    } else {
      fillCircle(cx - 6, cy - 2, 6, C_CLOUD);
      fillCircle(cx + 6, cy - 1, 5, C_CLOUD);
      fillCircle(cx, cy - 6, 7, C_CLOUD2);
      s_.fillRect(cx - 10, cy - 1, 20, 5, C_CLOUD);
      s_.fillRect(cx - 7, cy + 7, 2, 6, C_RAIN);
      s_.fillRect(cx,     cy + 9, 2, 6, C_RAIN);
      s_.fillRect(cx + 7, cy + 7, 2, 6, C_RAIN);
    }
  }

  void drawTransition(int style, uint32_t seed, void (*sleepMs)(uint32_t) = nullptr) {
    if (style == 6) return;
    int s = (style < 0 || style > 5 || style == 5) ? (int)(seed % 5) : style;
    auto pause = [&](uint32_t ms) { s_.yieldNow(); if (sleepMs) sleepMs(ms); };
    switch (s) {
      case 0: // 樱花帘幕
        for (int x = 0; x < s_.width(); x += 40) {
          s_.fillRect(x, 0, 40, s_.height(), C_PINK_DK);
          s_.fillRect(x + 36, 0, 4, s_.height(), C_PINK);
          pause(10);
        }
        break;
      case 1: // 百叶窗
        for (int pass = 0; pass < 2; pass++) {
          for (int i = pass; i < 12; i += 2) {
            s_.fillRect(0, i * 20, s_.width(), 20, pass == 0 ? C_PINK_DK : C_BORDER);
            pause(8);
          }
        }
        break;
      case 2: { // 爱心绽放 (全屏内安全尺寸)
        static const int S[4] = {6, 12, 19, 26};
        static const uint16_t COL[4] = {C_ROSE, C_PINK, C_PINK_DK, C_CARD2};
        for (int i = 0; i < 4; i++) {
          drawHeart(s_.width() / 2, s_.height() / 2, S[i], COL[i], false);
          pause(14);
        }
        fillScreen(C_DARK);
        break;
      }
      case 3: { // 中心展开
        static const uint16_t COL[4] = {C_PINK, C_PINK_DK, C_CARD2, C_DARK};
        static const int PCT[4] = {25, 50, 75, 100};
        for (int i = 0; i < 4; i++) {
          int w = s_.width() * PCT[i] / 100, h = s_.height() * PCT[i] / 100;
          s_.fillRect((s_.width() - w) / 2, (s_.height() - h) / 2, w, h, COL[i]);
          pause(14);
        }
        break;
      }
      default: { // 樱花马赛克 (8x6=48 块)
        static const uint16_t COL[4] = {C_PINK_DK, C_CARD2, C_BORDER, C_PINK};
        const int cols = 8, rows = 6, n = cols * rows;
        for (int i = 0; i < n; i++) {
          int k = (i * 29) % n;
          s_.fillRect((k % cols) * 40, (k / cols) * 40, 40, 40, COL[(k * 7 + k / cols) % 4]);
          if (i % 8 == 7) pause(6);
        }
        break;
      }
    }
  }

  uint16_t* scratchBuf() { return charBuf_; }

private:
  DisplaySurface& s_;
  uint16_t charBuf_[36 * 42];
};

#ifdef ARDUINO
// -------------------- ESP32 ST7789 SPI Hardware Adapter --------------------
class St7789Surface : public DisplaySurface {
public:
  static constexpr int PIN_CS  = 10;
  static constexpr int PIN_SDA = 11;
  static constexpr int PIN_SCL = 12;
  static constexpr int PIN_RES = 13;
  static constexpr int PIN_DC  = 14;
  static constexpr int PIN_BLK = 21;

  St7789Surface() : spi_(FSPI) {}

  int width()  const override { return TFT_W; }
  int height() const override { return TFT_H; }

  void init() {
    pinMode(PIN_CS, OUTPUT);  digitalWrite(PIN_CS, HIGH);
    pinMode(PIN_DC, OUTPUT);  digitalWrite(PIN_DC, HIGH);
    pinMode(PIN_RES, OUTPUT); digitalWrite(PIN_RES, HIGH);
    // 冷启动先关闭背光并等待电源稳压，彻底消除上电白屏与复位时序竞争
    ledcAttach(PIN_BLK, 5000, 8);
    ledcWrite(PIN_BLK, 0);
    lastPwm_ = 0;

    if (begun_) spi_.end();
    spi_.begin(PIN_SCL, -1, PIN_SDA, -1);
    begun_ = true;

    delay(120);
    digitalWrite(PIN_RES, LOW);  delay(80);
    digitalWrite(PIN_RES, HIGH); delay(180);

    spi_.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    cmd(0x01); delay(150);
    cmd(0x11); delay(150);
    cmd(0x3A); data(0x55);
    cmd(0x36); data(0x60);
    cmd(0x20);
    cmd(0x13);
    cmd(0x29);
    spi_.endTransaction();
    delay(25);
    if (!mirrorFb_ && psramFound()) {
      mirrorFb_ = (uint16_t*)ps_malloc(TFT_W * TFT_H * sizeof(uint16_t));
    }
    fillRect(0, 0, TFT_W, TFT_H, C_DARK);
  }

  const uint16_t* mirrorBuffer() const { return mirrorFb_; }

  void setBacklightPwm(int pwm) {
    if (pwm != lastPwm_) {
      lastPwm_ = pwm;
      ledcWrite(PIN_BLK, pwm);
    }
  }

  void fillRect(int x, int y, int w, int h, uint16_t color) override {
    if (x >= TFT_W || y >= TFT_H || w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > TFT_W) w = TFT_W - x;
    if (y + h > TFT_H) h = TFT_H - y;
    if (w <= 0 || h <= 0) return;

    uint16_t sw = rgb565Swap(color);
    for (int i = 0; i < w; i++) lineBuf_[i] = sw;

    spi_.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
    setAddr(x, y, x + w - 1, y + h - 1);
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_CS, LOW);
    for (int row = 0; row < h; row++) {
      spi_.transferBytes((uint8_t*)lineBuf_, nullptr, w * 2);
    }
    digitalWrite(PIN_CS, HIGH);
    spi_.endTransaction();

    if (mirrorFb_) {
      for (int r = 0; r < h; r++) {
        uint16_t* dst = mirrorFb_ + (y + r) * TFT_W + x;
        for (int c = 0; c < w; c++) dst[c] = color;
      }
    }
  }

  void blitRgb565(int x, int y, int w, int h, const uint16_t* pixelsSwapped) override {
    if (!pixelsSwapped || x < 0 || y < 0 || w <= 0 || h <= 0) return;
    if (x + w > TFT_W || y + h > TFT_H) return;
    spi_.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
    setAddr(x, y, x + w - 1, y + h - 1);
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_CS, LOW);
    spi_.transferBytes((uint8_t*)pixelsSwapped, nullptr, w * h * 2);
    digitalWrite(PIN_CS, HIGH);
    spi_.endTransaction();

    if (mirrorFb_) {
      for (int r = 0; r < h; r++) {
        uint16_t* dst = mirrorFb_ + (y + r) * TFT_W + x;
        const uint16_t* src = pixelsSwapped + r * w;
        for (int c = 0; c < w; c++) dst[c] = rgb565Swap(src[c]);
      }
    }
  }

  void yieldNow() override { yield(); }

  bool drawJpeg(fs::FS* fs, const char* path) {
    if (!fs || !path || !path[0]) return false;
    activeSurface_ = this;
    jpgFile_ = fs->open(path, "r");
    if (!jpgFile_) return false;
    JDEC jdec;
    memset(&jdec, 0, sizeof(jdec));
    jdec.swap = 1;
    bool ok = false;
    if (jd_prepare(&jdec, jpgInCb, jpgWork_, sizeof(jpgWork_), nullptr) == JDR_OK) {
      ok = (jd_decomp(&jdec, jpgOutCb, 0) == JDR_OK);
    }
    jpgFile_.close();
    return ok;
  }

private:
  void cmd(uint8_t c) {
    digitalWrite(PIN_DC, LOW);
    digitalWrite(PIN_CS, LOW);
    spi_.transfer(c);
    digitalWrite(PIN_CS, HIGH);
  }

  void data(uint8_t d) {
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_CS, LOW);
    spi_.transfer(d);
    digitalWrite(PIN_CS, HIGH);
  }

  void setAddr(int x0, int y0, int x1, int y1) {
    cmd(0x2A);
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_CS, LOW);
    uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)(x0 & 0xFF), (uint8_t)(x1 >> 8), (uint8_t)(x1 & 0xFF)};
    spi_.transferBytes(ca, nullptr, 4);
    digitalWrite(PIN_CS, HIGH);

    cmd(0x2B);
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_CS, LOW);
    uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)(y0 & 0xFF), (uint8_t)(y1 >> 8), (uint8_t)(y1 & 0xFF)};
    spi_.transferBytes(ra, nullptr, 4);
    digitalWrite(PIN_CS, HIGH);

    cmd(0x2C);
  }

  static size_t jpgInCb(JDEC*, uint8_t* buff, size_t nbyte) {
    if (buff) return jpgFile_.read(buff, nbyte);
    jpgFile_.seek(jpgFile_.position() + nbyte);
    return nbyte;
  }

  static int jpgOutCb(JDEC*, void* bitmap, JRECT* rect) {
    if (!activeSurface_ || rect->left >= TFT_W || rect->top >= TFT_H) return 1;
    int w = rect->right - rect->left + 1;
    int h = rect->bottom - rect->top + 1;
    if (w <= 0 || h <= 0 || rect->right >= TFT_W || rect->bottom >= TFT_H) return 1;
    activeSurface_->blitRgb565(rect->left, rect->top, w, h, (const uint16_t*)bitmap);
    yield();
    return 1;
  }

  SPIClass spi_;
  bool begun_ = false;
  int lastPwm_ = -1;
  uint16_t lineBuf_[TFT_W];
  uint16_t* mirrorFb_ = nullptr;
  static inline St7789Surface* activeSurface_ = nullptr;
  static inline File jpgFile_;
  static inline uint8_t jpgWork_[TJPGD_WORKSPACE_SIZE];
};
#endif
