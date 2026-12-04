#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <FS.h>
#include <time.h>
#include "soc/gpio_reg.h"

extern "C" {
  #include "tjpgd.h"
}

// ============================================================================
// 2.4 寸 ST7789 SPI 彩屏 (320x240 横屏) + EC11 旋钮 + K0 按键驱动 v1.2.5
//   - 精致 Bento 圆角卡片 UI：立体爱心纪念日 / 桌面时钟天气+峰值频谱音响 / 呼吸心跳星空
//   - 单字符整块 SPI 渲染 (35x 提速) + 16MHz 稳态抗干扰 + 4MHz 慢速安全初始化
// ============================================================================

const int TFT_CS   = 10;
const int TFT_SDA  = 11;
const int TFT_SCL  = 12;
const int TFT_RES  = 13;
const int TFT_DC   = 14;
const int TFT_BLK  = 21;

const int ENC_A    = 4;
const int ENC_B    = 5;
const int ENC_PUSH = 6;
const int BTN_K0   = 7;

const int TFT_W = 320;
const int TFT_H = 240;

// 精致深樱花夜色 + 柔雾霓虹 RGB565 调色板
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
#define C_RED      0xE9A7  // #EC343C 爱心红
#define C_MINT     0x5F36  // #58E6B0 薄荷绿
#define C_CYAN     0x9B4A  // #9A6B55 摩卡棕 (副文字)
#define C_GRAY     0xA470  // #A58F86 柔和咖灰
#define C_DIM      0xEEDA  // #EBD9D2 浅粉空槽
#define C_CLOUD    0xCE9C  // #C9D3E3 云朵灰蓝
#define C_CLOUD2   0xDF3E  // #DDE5F0 云朵高光
#define C_RAIN     0x6D5B  // #6FA8DC 雨滴蓝
#define C_ESPRESSO 0x3923  // #3D241C 浓缩深咖 (黑胶唱片/高对比)
#define C_LATTE    0xE636  // #E5C3B3 拿铁奶泡棕

static SPIClass tftSPI(FSPI);
static bool tftSpiBegun = false;
static uint16_t lineBuf[320];
static uint16_t charBuf[36 * 42];

inline uint16_t swap16(uint16_t c) { return (c >> 8) | (c << 8); }

static void tftCmd(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  tftSPI.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
}

static void tftData(uint8_t d) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  tftSPI.transfer(d);
  digitalWrite(TFT_CS, HIGH);
}

static void tftSetAddr(int x0, int y0, int x1, int y1) {
  tftCmd(0x2A);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)(x0 & 0xFF), (uint8_t)(x1 >> 8), (uint8_t)(x1 & 0xFF)};
  tftSPI.transferBytes(ca, nullptr, 4);
  digitalWrite(TFT_CS, HIGH);

  tftCmd(0x2B);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)(y0 & 0xFF), (uint8_t)(y1 >> 8), (uint8_t)(y1 & 0xFF)};
  tftSPI.transferBytes(ra, nullptr, 4);
  digitalWrite(TFT_CS, HIGH);

  tftCmd(0x2C);
}

static void tftFillRect(int x, int y, int w, int h, uint16_t color) {
  if (x >= TFT_W || y >= TFT_H || w <= 0 || h <= 0) return;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > TFT_W) w = TFT_W - x;
  if (y + h > TFT_H) h = TFT_H - y;
  if (w <= 0 || h <= 0) return; // 裁剪后完全在屏幕外的矩形直接丢弃，防止负宽度导致超大 SPI 传输死机

  uint16_t sw = swap16(color);
  for (int i = 0; i < w; i++) lineBuf[i] = sw;

  tftSPI.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
  tftSetAddr(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  for (int row = 0; row < h; row++) {
    tftSPI.transferBytes((uint8_t*)lineBuf, nullptr, w * 2);
  }
  digitalWrite(TFT_CS, HIGH);
  tftSPI.endTransaction();
}

static void tftFillScreen(uint16_t color) { tftFillRect(0, 0, TFT_W, TFT_H, color); }

// 精致圆角矩形 (Bento 卡片核心绘图原语)
static void tftFillRoundRect(int x, int y, int w, int h, int r, uint16_t color) {
  if (r <= 0) { tftFillRect(x, y, w, h, color); return; }
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  tftFillRect(x, y + r, w, h - 2 * r, color);
  for (int dy = 0; dy < r; dy++) {
    int dx = r - (int)sqrtf((float)(r * r - (r - dy) * (r - dy)));
    tftFillRect(x + dx, y + dy, w - 2 * dx, 1, color);
    tftFillRect(x + dx, y + h - 1 - dy, w - 2 * dx, 1, color);
  }
  yield();
}

static void tftDrawRoundCard(int x, int y, int w, int h, int r, uint16_t fill, uint16_t border) {
  tftFillRoundRect(x, y, w, h, r, border);
  tftFillRoundRect(x + 1, y + 1, w - 2, h - 2, max(0, r - 1), fill);
}

static void tftFillCircle(int cx, int cy, int r, uint16_t color) {
  if (r <= 0) return;
  for (int dy = -r; dy <= r; dy++) {
    int dx = (int)sqrtf((float)(r * r - dy * dy));
    tftFillRect(cx - dx, cy + dy, 2 * dx + 1, 1, color);
    if ((dy & 15) == 0) yield();
  }
}

// 水平渐变装饰条 (樱花粉 -> 柔雾青)
static void tftDrawGradBar(int x, int y, int w, int h) {
  if (w <= 0 || h <= 0) return;
  if (w > TFT_W) w = TFT_W;
  for (int i = 0; i < w; i++) {
    float t = (float)i / max(1, w - 1);
    uint8_t r = (uint8_t)(255 * (1.0f - t) + 184 * t);
    uint8_t g = (uint8_t)(127 * (1.0f - t) + 116 * t);
    uint8_t b = (uint8_t)(168 * (1.0f - t) +  60 * t);
    uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    lineBuf[i] = swap16(c);
  }
  tftSPI.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
  tftSetAddr(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  for (int row = 0; row < h; row++) tftSPI.transferBytes((uint8_t*)lineBuf, nullptr, w * 2);
  digitalWrite(TFT_CS, HIGH);
  tftSPI.endTransaction();
}

// -------------------- PWM 无级背光 (人眼伽马校正曲线 + 智能夜间护眼) --------------------
static int  tvBrightness = 85;
static bool tvNightMode  = false;
static bool tvScreenOff  = false;
static bool nightOverride = false; // 夜间手动拧亮后临时解除 15% 限制
static int  lastPwmVal   = -1;

static void applyBacklight() {
  int pct = tvBrightness;
  if (tvScreenOff) {
    pct = 0;
  } else if (tvNightMode && !nightOverride) {
    struct tm ti;
    if (getLocalTime(&ti, 2)) {
      if (ti.tm_hour >= 23 || ti.tm_hour < 7) pct = min(pct, 15);
    }
  }
  // 人眼伽马非线性曲线 (pwm ∝ pct²)，10%~100% 每一格亮度变化肉眼清晰可见！
  int pwm = 0;
  if (pct > 0) {
    int p = constrain(pct, 1, 100);
    pwm = max(4, (p * p * 255) / 10000);
  }
  if (pwm != lastPwmVal) {
    lastPwmVal = pwm;
    ledcWrite(TFT_BLK, pwm);
  }
}

static void tftInit() {
  pinMode(TFT_CS, OUTPUT);  digitalWrite(TFT_CS, HIGH);
  pinMode(TFT_DC, OUTPUT);  digitalWrite(TFT_DC, HIGH);
  pinMode(TFT_RES, OUTPUT); digitalWrite(TFT_RES, HIGH);
  ledcAttach(TFT_BLK, 5000, 8);
  ledcWrite(TFT_BLK, 220);

  if (tftSpiBegun) tftSPI.end();
  tftSPI.begin(TFT_SCL, -1, TFT_SDA, -1);
  tftSpiBegun = true;

  // 稳态硬件复位 + 4MHz 慢速初始化指令，杜绝软重启白屏
  digitalWrite(TFT_RES, LOW);  delay(50);
  digitalWrite(TFT_RES, HIGH); delay(150);

  tftSPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  tftCmd(0x01); delay(120); // SWRESET
  tftCmd(0x11); delay(120); // SLPOUT
  tftCmd(0x3A); tftData(0x55); // 16-bit RGB565
  tftCmd(0x36); tftData(0x60); // 横屏 320x240
  tftCmd(0x20); // INVOFF
  tftCmd(0x13); // NORON
  tftCmd(0x29); // DISPON
  tftSPI.endTransaction();
  delay(20);

  tftFillScreen(C_DARK);
}

// -------------------- 5x7 ASCII 像素字库 + 单字符整块高速渲染 --------------------
static const uint8_t* asciiGlyph(char c) {
  static const uint8_t FONT[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // ' ' 32
    {0x00,0x00,0x5F,0x00,0x00}, // '!' 33
    {0x00,0x07,0x00,0x07,0x00}, // '"' 34
    {0x14,0x7F,0x14,0x7F,0x14}, // '#' 35
    {0x24,0x2A,0x7F,0x2A,0x12}, // '$' 36
    {0x23,0x13,0x08,0x64,0x62}, // '%' 37
    {0x36,0x49,0x55,0x22,0x50}, // '&' 38
    {0x00,0x05,0x03,0x00,0x00}, // ''' 39
    {0x00,0x1C,0x22,0x41,0x00}, // '(' 40
    {0x00,0x41,0x22,0x1C,0x00}, // ')' 41
    {0x14,0x08,0x3E,0x08,0x14}, // '*' 42
    {0x08,0x08,0x3E,0x08,0x08}, // '+' 43
    {0x00,0x50,0x30,0x00,0x00}, // ',' 44
    {0x08,0x08,0x08,0x08,0x08}, // '-' 45
    {0x00,0x60,0x60,0x00,0x00}, // '.' 46
    {0x20,0x10,0x08,0x04,0x02}, // '/' 47
    {0x3E,0x51,0x49,0x45,0x3E}, // '0' 48
    {0x00,0x42,0x7F,0x40,0x00}, // '1' 49
    {0x42,0x61,0x51,0x49,0x46}, // '2' 50
    {0x21,0x41,0x45,0x4B,0x31}, // '3' 51
    {0x18,0x14,0x12,0x7F,0x10}, // '4' 52
    {0x27,0x45,0x45,0x45,0x39}, // '5' 53
    {0x3C,0x4A,0x49,0x49,0x30}, // '6' 54
    {0x01,0x71,0x09,0x05,0x03}, // '7' 55
    {0x36,0x49,0x49,0x49,0x36}, // '8' 56
    {0x06,0x49,0x49,0x29,0x1E}, // '9' 57
    {0x00,0x36,0x36,0x00,0x00}, // ':' 58
    {0x00,0x56,0x36,0x00,0x00}, // ';' 59
    {0x08,0x14,0x22,0x41,0x00}, // '<' 60
    {0x14,0x14,0x14,0x14,0x14}, // '=' 61
    {0x00,0x41,0x22,0x14,0x08}, // '>' 62
    {0x02,0x01,0x51,0x09,0x06}, // '?' 63
    {0x32,0x49,0x79,0x41,0x3E}, // '@' 64
    {0x7E,0x11,0x11,0x11,0x7E}, // 'A' 65
    {0x7F,0x49,0x49,0x49,0x36}, // 'B' 66
    {0x3E,0x41,0x41,0x41,0x22}, // 'C' 67
    {0x7F,0x41,0x41,0x22,0x1C}, // 'D' 68
    {0x7F,0x49,0x49,0x49,0x41}, // 'E' 69
    {0x7F,0x09,0x09,0x09,0x01}, // 'F' 70
    {0x3E,0x41,0x49,0x49,0x7A}, // 'G' 71
    {0x7F,0x08,0x08,0x08,0x7F}, // 'H' 72
    {0x00,0x41,0x7F,0x41,0x00}, // 'I' 73
    {0x20,0x40,0x41,0x3F,0x01}, // 'J' 74
    {0x7F,0x08,0x14,0x22,0x41}, // 'K' 75
    {0x7F,0x40,0x40,0x40,0x40}, // 'L' 76
    {0x7F,0x02,0x0C,0x02,0x7F}, // 'M' 77
    {0x7F,0x04,0x08,0x10,0x7F}, // 'N' 78
    {0x3E,0x41,0x41,0x41,0x3E}, // 'O' 79
    {0x7F,0x09,0x09,0x09,0x06}, // 'P' 80
    {0x3E,0x41,0x51,0x21,0x5E}, // 'Q' 81
    {0x7F,0x09,0x19,0x29,0x46}, // 'R' 82
    {0x46,0x49,0x49,0x49,0x31}, // 'S' 83
    {0x01,0x01,0x7F,0x01,0x01}, // 'T' 84
    {0x3F,0x40,0x40,0x40,0x3F}, // 'U' 85
    {0x1F,0x20,0x40,0x20,0x1F}, // 'V' 86
    {0x3F,0x40,0x38,0x40,0x3F}, // 'W' 87
    {0x63,0x14,0x08,0x14,0x63}, // 'X' 88
    {0x07,0x08,0x70,0x08,0x07}, // 'Y' 89
    {0x61,0x51,0x49,0x45,0x43}  // 'Z' 90
  };
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c < 32 || c > 90) c = ' ';
  return FONT[c - 32];
}

static void tftDrawText(int x, int y, const char* s, uint16_t fg, uint16_t bg, int scale = 2) {
  uint16_t fgSw = swap16(fg);
  uint16_t bgSw = swap16(bg);
  bool fastBlock = (bg != 0x0001 && scale >= 1 && scale <= 6);
  int cw = 6 * scale, ch = 7 * scale;

  while (*s) {
    const uint8_t* g = asciiGlyph(*s++);
    if (fastBlock && x >= 0 && y >= 0 && x + cw <= TFT_W && y + ch <= TFT_H) {
      for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 6; col++) {
          uint16_t pix = (col < 5 && (g[col] & (1 << row))) ? fgSw : bgSw;
          for (int sy = 0; sy < scale; sy++) {
            int base = (row * scale + sy) * cw + col * scale;
            for (int sx = 0; sx < scale; sx++) charBuf[base + sx] = pix;
          }
        }
      }
      tftSPI.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
      tftSetAddr(x, y, x + cw - 1, y + ch - 1);
      digitalWrite(TFT_DC, HIGH);
      digitalWrite(TFT_CS, LOW);
      tftSPI.transferBytes((uint8_t*)charBuf, nullptr, cw * ch * 2);
      digitalWrite(TFT_CS, HIGH);
      tftSPI.endTransaction();
    } else {
      for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
          uint16_t colr = (g[col] & (1 << row)) ? fg : bg;
          if (colr != bg || bg != 0x0001) {
            tftFillRect(x + col * scale, y + row * scale, scale, scale, colr);
          }
        }
      }
      if (bg != 0x0001) tftFillRect(x + 5 * scale, y, scale, 7 * scale, bg);
    }
    x += cw;
  }
}

static void tftDrawTextCenter(int cx, int y, const char* s, uint16_t fg, uint16_t bg, int scale = 2) {
  int w = (int)strlen(s) * 6 * scale;
  tftDrawText(cx - w / 2, y, s, fg, bg, scale);
}

// 高清立体像素爱心 (按行合并连续像素，单颗仅 11 次 SPI 传输)
static void tftDrawHeart(int cx, int cy, int s, uint16_t color, bool glossy = false) {
  static const uint16_t HEART[9] = {
    0b00110001100,
    0b01111011110,
    0b11111111111,
    0b11111111111,
    0b11111111111,
    0b01111111110,
    0b00111111100,
    0b00011111000,
    0b00001110000
  };
  int x0 = cx - (11 * s) / 2;
  int y0 = cy - (9 * s) / 2;
  for (int r = 0; r < 9; r++) {
    int c = 0;
    while (c < 11) {
      if (!(HEART[r] & (1 << (10 - c)))) { c++; continue; }
      int start = c;
      while (c < 11 && (HEART[r] & (1 << (10 - c)))) c++;
      tftFillRect(x0 + start * s, y0 + r * s, (c - start) * s, s, color);
    }
  }
  if (glossy) {
    tftFillRect(x0 + 2 * s, y0 + 2 * s, 2 * s, s, C_WHITE);
    tftFillRect(x0 + 2 * s, y0 + 3 * s, s, s, C_WHITE);
  }
}

// 轻量换台转场 (全部控制为低 SPI 事务数 + yield，杜绝切台花屏/死机)
static int tvTransStyle = 5; // 0=樱花帘幕 1=百叶窗 2=爱心绽放 3=中心展开 4=樱花马赛克 5=随机 6=关闭

static void transCurtain() {
  for (int x = 0; x < TFT_W; x += 40) {
    tftFillRect(x, 0, 40, TFT_H, C_PINK_DK);
    tftFillRect(x + 36, 0, 4, TFT_H, C_PINK);
    yield();
    delay(10);
  }
}

static void transBlinds() {
  for (int pass = 0; pass < 2; pass++) {
    for (int i = pass; i < 12; i += 2) {
      tftFillRect(0, i * 20, TFT_W, 20, pass == 0 ? C_PINK_DK : C_BORDER);
      yield();
      delay(8);
    }
  }
}

static void transHeart() {
  static const int S[4] = {6, 12, 19, 26}; // 最大 286x234，完全在屏幕内不越界
  static const uint16_t COL[4] = {C_ROSE, C_PINK, C_PINK_DK, C_CARD2};
  for (int i = 0; i < 4; i++) {
    tftDrawHeart(TFT_W / 2, TFT_H / 2, S[i], COL[i], false);
    yield();
    delay(14);
  }
  tftFillScreen(C_DARK);
}

static void transIris() {
  static const uint16_t COL[4] = {C_PINK, C_PINK_DK, C_CARD2, C_DARK};
  static const int PCT[4] = {25, 50, 75, 100};
  for (int i = 0; i < 4; i++) {
    int w = TFT_W * PCT[i] / 100, h = TFT_H * PCT[i] / 100;
    tftFillRect((TFT_W - w) / 2, (TFT_H - h) / 2, w, h, COL[i]);
    yield();
    delay(14);
  }
}

static void transMosaic() {
  static const uint16_t COL[4] = {C_PINK_DK, C_CARD2, C_BORDER, C_PINK};
  const int cols = 8, rows = 6, n = cols * rows; // 8x6=48 块 (40x40)，轻量不堵 SPI
  for (int i = 0; i < n; i++) {
    int k = (i * 29) % n; // 29 与 48 互质，均匀伪随机覆盖全屏
    tftFillRect((k % cols) * 40, (k / cols) * 40, 40, 40, COL[(k * 7 + k / cols) % 4]);
    if (i % 8 == 7) { yield(); delay(6); }
  }
}

static void tftDrawStaticTransition() {
  int s = tvTransStyle;
  if (s == 6) return;
  if (s < 0 || s > 5 || s == 5) s = (int)(esp_random() % 5);
  switch (s) {
    case 0: transCurtain(); break;
    case 1: transBlinds();  break;
    case 2: transHeart();   break;
    case 3: transIris();    break;
    default: transMosaic(); break;
  }
}

// -------------------- TJpgDec 实时解码 320x240 JPEG --------------------
static File jpgFile;
static uint8_t jpgWork[TJPGD_WORKSPACE_SIZE];

static size_t jpgInFunc(JDEC* jd, uint8_t* buff, size_t nbyte) {
  if (buff) return jpgFile.read(buff, nbyte);
  jpgFile.seek(jpgFile.position() + nbyte);
  return nbyte;
}

static int jpgOutFunc(JDEC* jd, void* bitmap, JRECT* rect) {
  if (rect->left >= TFT_W || rect->top >= TFT_H) return 1;
  int w = rect->right - rect->left + 1;
  int h = rect->bottom - rect->top + 1;
  if (w <= 0 || h <= 0 || rect->right >= TFT_W || rect->bottom >= TFT_H) return 1;
  uint16_t* src = (uint16_t*)bitmap;
  tftSPI.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
  tftSetAddr(rect->left, rect->top, rect->right, rect->bottom);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  tftSPI.transferBytes((uint8_t*)src, nullptr, w * h * 2);
  digitalWrite(TFT_CS, HIGH);
  tftSPI.endTransaction();
  yield();
  return 1;
}

static bool tftDrawJpeg(fs::FS* fs, const String& path) {
  jpgFile = fs->open(path, "r");
  if (!jpgFile) return false;
  JDEC jdec;
  memset(&jdec, 0, sizeof(jdec));
  jdec.swap = 1;
  JRESULT res = jd_prepare(&jdec, jpgInFunc, jpgWork, sizeof(jpgWork), nullptr);
  bool ok = false;
  if (res == JDR_OK) {
    res = jd_decomp(&jdec, jpgOutFunc, 0);
    ok = (res == JDR_OK);
  }
  jpgFile.close();
  return ok;
}

// -------------------- 状态机、OSD 与实时天气 --------------------
static int  tvChannel   = 0;
static int  photoIdx    = 0;
static bool tvDirty     = true;
static bool tvStaticReq = false;
static int  knobMode    = 0; // 0=切频道(CH), 1=翻相册(PIC), 2=调音量(VOL), 3=调亮度(BRI), 4=切歌(SONG)

static uint32_t lastSlideMs = 0;
static uint32_t lastClockMs = 0;
static uint32_t lastAnimMs  = 0;

static String   osdLabel    = "";
static int      osdBarPct   = -1;
static uint32_t osdUntilMs  = 0;
static bool     osdActive   = false;

static void showOSD(const String& label, int pct = -1, uint32_t ms = 2200) {
  bool sameBar = (osdActive && osdBarPct >= 0 && pct >= 0);
  osdLabel   = label;
  osdBarPct  = pct;
  osdUntilMs = millis() + ms;
  osdActive  = true;

  // 统一使用 244x40 底部居中卡片 (仅 2 次整块 SPI 传输，替代 48 次圆角逐行传输，彻底杜绝花屏/卡死与旧条残留)
  if (pct >= 0) {
    if (!sameBar) {
      tftFillRect(38, 188, 244, 40, C_PINK);
      tftFillRect(40, 190, 240, 36, C_CARD);
    }
    char pad[12];
    snprintf(pad, sizeof(pad), "%-8s", label.c_str());
    tftDrawText(50, 201, pad, C_CREAM, C_CARD, 2);
    int barX = 156, barY = 203, barW = 112, barH = 10;
    int fillW = (barW * constrain(pct, 0, 100)) / 100;
    if (fillW > 0)    tftFillRect(barX, barY, fillW, barH, C_PINK);
    if (fillW < barW) tftFillRect(barX + fillW, barY, barW - fillW, barH, C_DIM);
  } else {
    tftFillRect(38, 188, 244, 40, C_PINK);
    tftFillRect(40, 190, 240, 36, C_ESPRESSO);
    tftDrawTextCenter(160, 201, label.c_str(), C_WHITE, C_ESPRESSO, 2);
  }
}

static float  weatherTemp = -99.0f;
static int    weatherCode = -1;
static String weatherCity = "Shanghai";

static const char* weatherLabel(int code) {
  if (code == 0) return "SUNNY";
  if (code <= 3) return "CLOUDY";
  if (code <= 48) return "FOGGY";
  if (code <= 67) return "RAINY";
  if (code <= 77) return "SNOWY";
  if (code <= 82) return "SHOWER";
  if (code >= 95) return "STORM";
  return "CLEAR";
}

static void drawWeatherIcon(int cx, int cy, int code) {
  if (code == 0) {
    tftFillCircle(cx, cy, 10, C_GOLD);
    tftFillCircle(cx, cy, 7, C_ORANGE);
    tftFillCircle(cx - 2, cy - 2, 3, C_CARD);
    tftFillRect(cx - 1, cy - 16, 2, 4, C_GOLD);
    tftFillRect(cx - 1, cy + 12, 2, 4, C_GOLD);
    tftFillRect(cx - 16, cy - 1, 4, 2, C_GOLD);
    tftFillRect(cx + 12, cy - 1, 4, 2, C_GOLD);
    tftFillRect(cx - 11, cy - 11, 3, 3, C_GOLD);
    tftFillRect(cx + 9,  cy - 11, 3, 3, C_GOLD);
    tftFillRect(cx - 11, cy + 9,  3, 3, C_GOLD);
    tftFillRect(cx + 9,  cy + 9,  3, 3, C_GOLD);
  } else if (code <= 48) {
    tftFillCircle(cx - 6, cy + 2, 7, C_CLOUD);
    tftFillCircle(cx + 6, cy + 3, 6, C_CLOUD);
    tftFillCircle(cx, cy - 3, 8, C_CLOUD2);
    tftFillRect(cx - 11, cy + 3, 22, 6, C_CLOUD);
  } else {
    tftFillCircle(cx - 6, cy - 2, 6, C_CLOUD);
    tftFillCircle(cx + 6, cy - 1, 5, C_CLOUD);
    tftFillCircle(cx, cy - 6, 7, C_CLOUD2);
    tftFillRect(cx - 10, cy - 1, 20, 5, C_CLOUD);
    tftFillRect(cx - 7, cy + 7, 2, 6, C_RAIN);
    tftFillRect(cx,     cy + 9, 2, 6, C_RAIN);
    tftFillRect(cx + 7, cy + 7, 2, 6, C_RAIN);
  }
}

// -------------------- 咖啡馆主题像素插画原语 (无冗余爱心) --------------------
// 5 瓣小樱花
static void tftDrawSakura(int cx, int cy, int r, uint16_t petalCol = C_PINK, uint16_t centerCol = C_GOLD) {
  static const int8_t DX[5] = { 0,  9,  6, -6, -9};
  static const int8_t DY[5] = {-9, -3,  8,  8, -3};
  int pr = max(2, r / 2);
  for (int i = 0; i < 5; i++) {
    tftFillCircle(cx + (DX[i] * r) / 10, cy + (DY[i] * r) / 10, pr, petalCol);
  }
  tftFillCircle(cx, cy, max(1, r / 3), centerCol);
}

// 复古拍立得相机插画 (空相册占位)
static void tftDrawCameraIcon(int cx, int cy) {
  tftFillRoundRect(cx - 38, cy - 22, 76, 50, 10, C_CREAM);
  tftFillRoundRect(cx - 38, cy - 22, 76, 16, 8, C_CARD2);
  tftFillRect(cx - 38, cy - 12, 76, 6, C_CARD2);
  tftFillRoundRect(cx - 14, cy - 30, 28, 12, 4, C_BORDER); // 顶部取景器突起
  tftFillCircle(cx + 24, cy - 15, 4, C_ROSE);              // 樱花快门键
  tftFillRect(cx - 28, cy - 18, 10, 6, C_GOLD);            // 闪光灯
  tftFillCircle(cx, cy + 5, 17, C_LATTE);                  // 镜头外圈
  tftFillCircle(cx, cy + 5, 13, C_ESPRESSO);               // 镜头深圈
  tftFillCircle(cx, cy + 5, 8, C_CYAN);                    // 镜片反光
  tftFillCircle(cx - 3, cy + 2, 3, C_WHITE);               // 镜片高光
}

// 热气腾腾拿铁咖啡杯 (支持蒸汽动画 phase 0..3)
static void tftDrawCoffeeSteam(int cx, int topY, int phase, uint16_t bgCol) {
  tftFillRect(cx - 16, topY - 18, 32, 18, bgCol);
  int off = (phase % 2 == 0) ? 0 : 2;
  for (int i = -1; i <= 1; i++) {
    int sx = cx + i * 10;
    int sy = topY - 4 - ((phase + i + 2) % 3) * 3;
    tftFillRect(sx + off - 1, sy - 6, 2, 5, C_LATTE);
    tftFillRect(sx - off,     sy - 11, 2, 5, C_BORDER);
  }
}

static void tftDrawCoffeeCup(int cx, int cy, int steamPhase = 0, uint16_t bgCol = C_CARD) {
  // 底部杯碟
  tftFillRoundRect(cx - 28, cy + 16, 56, 8, 4, C_BORDER);
  tftFillRect(cx - 22, cy + 16, 44, 3, C_WHITE);
  // 咖啡杯把手 (右侧 C 型)
  tftFillRoundRect(cx + 16, cy - 6, 12, 16, 5, C_BORDER);
  tftFillRoundRect(cx + 18, cy - 2, 7, 8, 3, bgCol);
  // 奶油白杯身 + 樱花杯套
  tftFillRoundRect(cx - 20, cy - 14, 40, 31, 8, C_WHITE);
  tftFillRect(cx - 20, cy - 14, 40, 6, C_WHITE);
  tftFillRect(cx - 20, cy - 2, 40, 10, C_PINK_DK);
  tftFillCircle(cx, cy + 3, 3, C_ROSE);
  // 顶部拿铁咖啡液面 + 拉花奶泡点
  tftFillRoundRect(cx - 17, cy - 14, 34, 6, 3, C_GOLD);
  tftFillRect(cx - 6, cy - 12, 8, 2, C_WHITE);
  // 袅袅蒸汽
  tftDrawCoffeeSteam(cx, cy - 16, steamPhase, bgCol);
}

// 复古黑胶唱片 (轻量 3 层同心圆，减少 300+ 次多余 SPI 事务)
static void tftDrawVinylStatic(int cx, int cy, int r) {
  tftFillCircle(cx, cy, r, C_ESPRESSO);
  int lr = max(8, r * 36 / 100);
  tftFillCircle(cx, cy, lr, C_PINK);
  tftFillCircle(cx, cy, max(2, r / 12), C_WHITE);
  // 右上角简易唱臂
  tftFillCircle(cx + r - 2, cy - r + 8, 5, C_LATTE);
  tftFillRect(cx + r - 4, cy - r + 12, 3, r - 4, C_LATTE);
  tftFillRect(cx + r - 9, cy + 4, 8, 5, C_ROSE);
}

static void tftUpdateVinylSpin(int cx, int cy, int r, int step) {
  static const int8_t COS8[8] = {10,  7,  0, -7, -10, -7,  0,  7};
  static const int8_t SIN8[8] = { 0,  7, 10,  7,   0, -7,-10, -7};
  int gr = r - 10;
  int prev = (step + 7) & 7;
  int cur  = step & 7;
  tftFillRect(cx + (COS8[prev] * gr) / 10 - 2, cy + (SIN8[prev] * gr) / 10 - 2, 4, 4, C_ESPRESSO);
  tftFillRect(cx - (COS8[prev] * gr) / 10 - 2, cy - (SIN8[prev] * gr) / 10 - 2, 4, 4, C_ESPRESSO);
  tftFillRect(cx + (COS8[cur]  * gr) / 10 - 2, cy + (SIN8[cur]  * gr) / 10 - 2, 4, 4, C_LATTE);
  tftFillRect(cx - (COS8[cur]  * gr) / 10 - 2, cy - (SIN8[cur]  * gr) / 10 - 2, 4, 4, C_PINK_DK);
}

// 顶部极简 Wi-Fi 信号图标
static void tftDrawWifiBars(int x, int y, bool ok) {
  uint16_t c = ok ? C_MINT : C_DIM;
  tftFillRect(x,      y + 6, 3, 4, c);
  tftFillRect(x + 5,  y + 3, 3, 7, c);
  tftFillRect(x + 10, y,     3, 10, c);
}

// 旋钮中断 (100% IRAM + DRAM 安全：绝不访问 Flash .rodata，彻底杜绝写 Flash/NVS 时触发中断导致 Cache Panic 死机！)
static portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
static DRAM_ATTR volatile int encDelta = 0;
static DRAM_ATTR volatile uint8_t encLastState = 0;
static DRAM_ATTR const int8_t ENC_QEM[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void IRAM_ATTR onEncISR() {
  uint32_t in = REG_READ(GPIO_IN_REG);
  uint8_t s = (((in >> ENC_A) & 1U) << 1) | ((in >> ENC_B) & 1U);
  portENTER_CRITICAL_ISR(&encMux);
  encDelta += ENC_QEM[(encLastState << 2) | s];
  encLastState = s;
  portEXIT_CRITICAL_ISR(&encMux);
}

static void tvControlsInit() {
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(ENC_PUSH, INPUT_PULLUP);
  pinMode(BTN_K0, INPUT_PULLUP);
  encLastState = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  attachInterrupt(digitalPinToInterrupt(ENC_A), onEncISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), onEncISR, CHANGE);
}

static int calcLoveDays(const String& dateStr) {
  int y = 2024, m = 5, d = 20;
  if (sscanf(dateStr.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return 520;
  struct tm startTm = {};
  startTm.tm_year = y - 1900;
  startTm.tm_mon  = m - 1;
  startTm.tm_mday = d;
  time_t t0 = mktime(&startTm);
  time_t now = time(nullptr);
  if (now < 1700000000) return 520;
  return max(1, (int)((now - t0) / 86400));
}

// -------------------- CH 1: 全屏高清相册 --------------------
static void renderPhotoChannel(fs::FS* fs) {
  String chosen = "";
  int count = 0;
  if (fs) {
    File dir = fs->open("/photos");
    if (dir && dir.isDirectory()) {
      File f = dir.openNextFile();
      while (f) { if (!f.isDirectory()) count++; f = dir.openNextFile(); }
      dir.close();
      if (count > 0) {
        int target = ((photoIdx % count) + count) % count;
        dir = fs->open("/photos");
        int idx = 0;
        f = dir.openNextFile();
        while (f) {
          if (!f.isDirectory()) {
            if (idx == target) {
              String n = String(f.name());
              int sl = n.lastIndexOf('/');
              if (sl >= 0) n = n.substring(sl + 1);
              chosen = "/photos/" + n;
              break;
            }
            idx++;
          }
          f = dir.openNextFile();
        }
        dir.close();
      }
    }
  }
  if (chosen.length() > 0 && tftDrawJpeg(fs, chosen)) return;

  tftFillScreen(C_DARK);
  tftDrawRoundCard(14, 14, 292, 212, 16, C_CARD, C_BORDER);
  tftDrawGradBar(28, 16, 264, 4);
  tftDrawSakura(36, 38, 7, C_PINK_DK, C_GOLD);
  tftDrawSakura(284, 38, 7, C_PINK_DK, C_GOLD);
  tftDrawCameraIcon(160, 92);
  tftDrawTextCenter(160, 142, "POLAROID ALBUM", C_CREAM, C_CARD, 2);
  tftDrawTextCenter(160, 174, "UPLOAD AT LOVETV.LOCAL", C_CYAN, C_CARD, 2);
}

// -------------------- CH 2: 日式咖啡馆撕页台历 + 里程碑进度 --------------------
static void renderLoveDaysChannel(const String& loveDate, const String& ip) {
  int days = calcLoveDays(loveDate);
  int weeks = days / 7;
  int yrs10 = (days * 10) / 365;
  int nextMile = ((days / 100) + 1) * 100;
  int milePct  = constrain((days % 100), 1, 100);

  tftFillScreen(C_DARK);

  // 顶部咖啡馆状态栏
  tftDrawSakura(20, 14, 5, C_PINK, C_GOLD);
  tftDrawText(32, 10, "CALENDAR / CAFE EDITION", C_CYAN, C_DARK, 1);
  tftFillRoundRect(246, 6, 62, 16, 6, C_PINK_DK);
  tftDrawTextCenter(277, 10, "CH 02", C_ROSE, C_PINK_DK, 1);

  // 左侧 3D 双环撕页台历 (12, 32, 166, 144)
  tftDrawRoundCard(12, 32, 166, 144, 14, C_CARD, C_BORDER);
  tftFillRoundRect(13, 33, 164, 28, 12, C_PINK);
  tftFillRect(13, 49, 164, 12, C_PINK);
  // 顶部双金属装订环
  for (int rx = 46; rx <= 140; rx += 94) {
    tftFillCircle(rx, 40, 4, C_ESPRESSO);
    tftFillRoundRect(rx - 3, 25, 6, 16, 3, C_CARD);
    tftFillRect(rx - 1, 27, 2, 12, C_LATTE);
  }
  tftDrawTextCenter(95, 42, "TOGETHER", C_WHITE, C_PINK, 2);

  // 台历核心天数
  char numBuf[16];
  snprintf(numBuf, sizeof(numBuf), "%d", days);
  int scale = (days >= 1000) ? 4 : 5;
  tftDrawTextCenter(95, 76, numBuf, C_CREAM, C_CARD, scale);
  tftDrawTextCenter(95, 122, "DAYS", C_ROSE, C_CARD, 2);

  // 下一个百日里程碑进度条
  char mBuf[20];
  snprintf(mBuf, sizeof(mBuf), "NEXT %dD", nextMile);
  tftDrawText(24, 145, mBuf, C_CYAN, C_CARD, 1);
  char pBuf[8];
  snprintf(pBuf, sizeof(pBuf), "%d%%", milePct);
  tftDrawText(142, 145, pBuf, C_GOLD, C_CARD, 1);
  tftFillRoundRect(24, 158, 142, 8, 4, C_DIM);
  tftFillRoundRect(24, 158, max(8, 142 * milePct / 100), 8, 4, C_PINK);

  // 右侧咖啡伴侣卡片 (186, 32, 122, 144)
  tftDrawRoundCard(186, 32, 122, 144, 14, C_CARD, C_BORDER);
  tftDrawCoffeeCup(246, 80, 0, C_CARD);

  char wBuf[16], yBuf[16];
  snprintf(wBuf, sizeof(wBuf), "%d WEEKS", weeks);
  snprintf(yBuf, sizeof(yBuf), "%d.%d YRS", yrs10 / 10, yrs10 % 10);
  tftFillRoundRect(196, 114, 102, 22, 8, C_CARD2);
  tftDrawTextCenter(247, 121, wBuf, C_CREAM, C_CARD2, 1);
  tftFillRoundRect(196, 142, 102, 22, 8, C_PINK_DK);
  tftDrawTextCenter(247, 149, yBuf, C_ROSE, C_PINK_DK, 1);

  // 底部咖啡票根样式日期栏 (12, 184, 296, 44)
  tftDrawRoundCard(12, 184, 296, 44, 12, C_CARD2, C_BORDER);
  tftFillCircle(12, 206, 7, C_DARK);   // 左侧票根缺口
  tftFillCircle(308, 206, 7, C_DARK);  // 右侧票根缺口
  tftDrawSakura(38, 206, 6, C_PINK, C_GOLD);
  tftDrawSakura(282, 206, 6, C_PINK, C_GOLD);
  char subBuf[32];
  snprintf(subBuf, sizeof(subBuf), "SINCE %s", loveDate.c_str());
  tftDrawTextCenter(160, 199, subBuf, C_CREAM, C_CARD2, 2);
}

// -------------------- CH 3: 翻页时钟 + 天气 + 黑胶频谱 Hi-Fi 台 --------------------
static int visPeak[10] = {0};

static void drawAudioVisualizer(bool active, int audioLvl = 0) {
  static const uint16_t BAR_COL[10] = {
    C_ROSE, C_PINK, C_PINK, C_ORANGE, C_GOLD,
    C_GOLD, C_ORANGE, C_PINK, C_PINK, C_ROSE
  };
  static const uint8_t BAND_W[10] = {62, 78, 90, 98, 100, 98, 92, 82, 72, 58};
  const int baseX = 86, topY = 172, barW = 14, totalH = 46, maxH = 42;
  uint16_t bgSw   = swap16(C_CARD2);
  uint16_t peakSw = swap16(C_CREAM);
  uint16_t dimSw  = swap16(C_DIM);
  static uint8_t smoothH[10] = {3};
  static uint8_t miniSpin = 0;

  if (active) {
    miniSpin = (miniSpin + 1) & 7;
    tftUpdateVinylSpin(44, 186, 26, miniSpin);
  }

  for (int i = 0; i < 10; i++) {
    int targetH = 3;
    if (active) {
      int jitter = (int)(esp_random() % 11) - 4;
      int scaled = (audioLvl * BAND_W[i]) / 100 + jitter;
      targetH = constrain(scaled * maxH / 100, 4, maxH);
    }
    if (targetH > smoothH[i]) smoothH[i] = targetH;
    else if (smoothH[i] > targetH) smoothH[i] = max(targetH, (int)smoothH[i] - 4);
    int h = smoothH[i];

    if (h >= visPeak[i]) visPeak[i] = h;
    else if (visPeak[i] > 3) visPeak[i] -= 1;

    uint16_t colSw = active ? swap16(BAR_COL[i]) : dimSw;
    int barTop  = totalH - h;
    int peakRow = totalH - visPeak[i] - 3;

    for (int row = 0; row < totalH; row++) {
      uint16_t pix = bgSw;
      if (row >= barTop) pix = colSw;
      else if (active && row >= peakRow && row < peakRow + 2) pix = peakSw;
      int base = row * barW;
      for (int c = 0; c < barW; c++) charBuf[base + c] = pix;
    }

    int x = baseX + i * 21;
    tftSPI.beginTransaction(SPISettings(12000000, MSBFIRST, SPI_MODE0));
    tftSetAddr(x, topY, x + barW - 1, topY + totalH - 1);
    digitalWrite(TFT_DC, HIGH);
    digitalWrite(TFT_CS, LOW);
    tftSPI.transferBytes((uint8_t*)charBuf, nullptr, barW * totalH * 2);
    digitalWrite(TFT_CS, HIGH);
    tftSPI.endTransaction();
  }
}

static void drawClockTopRightStatus() {
  tftFillRect(160, 4, 154, 18, C_DARK);
  static const char* MTAG[5] = {"KNOB: CH", "KNOB: PIC", "KNOB: VOL", "KNOB: BRI", "KNOB: SONG"};
  tftFillRoundRect(166, 5, 86, 15, 6, C_PINK_DK);
  tftDrawTextCenter(209, 9, MTAG[knobMode % 5], C_ROSE, C_PINK_DK, 1);
  tftDrawWifiBars(294, 7, WiFi.status() == WL_CONNECTED);
}

static void drawClockWeatherCard() {
  drawClockTopRightStatus();
  tftDrawRoundCard(214, 24, 96, 110, 14, C_CARD, C_BORDER);
  if (weatherCode >= 0 && weatherTemp > -90.0f) {
    drawWeatherIcon(262, 54, weatherCode);
    char tBuf[12];
    snprintf(tBuf, sizeof(tBuf), "%.0fC", weatherTemp);
    tftDrawTextCenter(262, 82, tBuf, C_GOLD, C_CARD, 2);
    tftDrawTextCenter(262, 106, weatherLabel(weatherCode), C_CREAM, C_CARD, 1);
    String cShort = weatherCity.substring(0, 10);
    tftDrawTextCenter(262, 118, cShort.c_str(), C_CYAN, C_CARD, 1);
  } else {
    tftDrawTextCenter(262, 66, "WEATHER", C_GRAY, C_CARD, 1);
    tftDrawTextCenter(262, 82, "WAIT...", C_CYAN, C_CARD, 1);
  }
}

static void renderClockChannel(bool fullRedraw, const String& ip, bool playing, int volPct, int audioLvl = 0, bool forceBottom = false) {
  static String lastHr = "", lastMn = "", lastSec = "", lastDate = "";
  static int lastVolShown = -1;
  static int lastPlayShown = -1;
  static int lastKnobShown = -1;

  if (fullRedraw) {
    lastHr = ""; lastMn = ""; lastSec = ""; lastDate = "";
    lastVolShown = -1; lastPlayShown = -1; lastKnobShown = knobMode;
    tftFillScreen(C_DARK);
    // 顶部极简状态栏
    tftDrawSakura(18, 12, 4, C_PINK, C_GOLD);
    tftDrawText(28, 9, "LOVE TV / HIFI", C_CYAN, C_DARK, 1);
    // 左侧翻页时钟主卡片
    tftDrawRoundCard(10, 24, 196, 110, 14, C_CARD, C_BORDER);
    // 两个翻页数字底座
    tftDrawRoundCard(18, 34, 68, 58, 10, C_CARD2, C_BORDER);
    tftDrawRoundCard(96, 34, 68, 58, 10, C_CARD2, C_BORDER);
    tftFillCircle(91, 55, 2, C_ROSE);
    tftFillCircle(91, 71, 2, C_ROSE);
    // 右侧秒数小胶囊
    tftFillRoundRect(170, 38, 28, 22, 6, C_PINK_DK);
    // 右侧天气卡片 + 顶部右侧状态
    drawClockWeatherCard();
    // 底部 Hi-Fi 黑胶频谱底座
    tftDrawRoundCard(10, 142, 300, 88, 14, C_CARD2, C_BORDER);
    tftDrawVinylStatic(44, 186, 26);
  } else if (forceBottom) {
    lastVolShown = -1; lastPlayShown = -1;
    tftDrawRoundCard(10, 142, 300, 88, 14, C_CARD2, C_BORDER);
    tftDrawVinylStatic(44, 186, 26);
  }

  if (lastKnobShown != knobMode) {
    lastKnobShown = knobMode;
    drawClockTopRightStatus();
  }

  struct tm ti;
  char hrBuf[4]   = "--";
  char mnBuf[4]   = "--";
  char secBuf[6]  = "--";
  char dateBuf[24]= "SYNCING NTP";
  static const char* WDAYS[7] = {"SUN","MON","TUE","WED","THU","FRI","SAT"};
  if (getLocalTime(&ti, 5)) {
    snprintf(hrBuf,  sizeof(hrBuf),  "%02d", ti.tm_hour);
    snprintf(mnBuf,  sizeof(mnBuf),  "%02d", ti.tm_min);
    snprintf(secBuf, sizeof(secBuf), "%02d", ti.tm_sec);
    snprintf(dateBuf,sizeof(dateBuf),"%04d-%02d-%02d  %s", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, WDAYS[ti.tm_wday % 7]);
  }

  if (lastHr != hrBuf) {
    lastHr = hrBuf;
    tftDrawTextCenter(52, 48, hrBuf, C_CREAM, C_CARD2, 4);
    tftFillRect(20, 62, 64, 2, C_CARD); // 复古翻页中缝线
  }
  if (lastMn != mnBuf) {
    lastMn = mnBuf;
    tftDrawTextCenter(130, 48, mnBuf, C_CREAM, C_CARD2, 4);
    tftFillRect(98, 62, 64, 2, C_CARD); // 复古翻页中缝线
  }
  if (lastSec != secBuf) {
    lastSec = secBuf;
    tftDrawTextCenter(184, 43, secBuf, C_ROSE, C_PINK_DK, 2);
  }
  if (lastDate != dateBuf) {
    lastDate = dateBuf;
    tftFillRoundRect(20, 102, 176, 22, 8, C_DARK);
    tftDrawTextCenter(108, 109, dateBuf, C_CYAN, C_DARK, 1);
  }

  int pFlag = playing ? 1 : 0;
  if (lastPlayShown != pFlag) {
    lastPlayShown = pFlag;
    tftFillCircle(90, 156, 4, playing ? C_MINT : C_DIM);
    tftDrawText(100, 152, playing ? "ON AIR - PLAYING" : "K0: PLAY MUSIC  ", playing ? C_CREAM : C_GRAY, C_CARD2, 1);
  }
  if (lastVolShown != volPct) {
    lastVolShown = volPct;
    char vTag[12];
    snprintf(vTag, sizeof(vTag), "VOL %3d%%", volPct);
    tftDrawText(246, 152, vTag, C_ROSE, C_CARD2, 1);
  }
  if (!osdActive) drawAudioVisualizer(playing, audioLvl);
}

// -------------------- CH 4: 樱花咖啡馆 · 黑胶唱片 + 热拿铁氛围屏 --------------------
static void renderFireworkFrame(bool reset) {
  static int px[5] = {174, 206, 268, 294, 232};
  static int py[5] = {44,  68,  48,  86,  54};
  static uint8_t frame = 0;

  if (reset) {
    tftFillScreen(C_DARK);
    tftDrawRoundCard(10, 10, 300, 220, 16, C_CARD, C_BORDER);
    // 顶部法式咖啡馆粉白条纹遮阳篷
    for (int i = 0; i < 12; i++) {
      int ax = 20 + i * 23;
      uint16_t ac = (i % 2 == 0) ? C_PINK : C_PINK_DK;
      tftFillRect(ax, 12, 23, 12, ac);
      tftFillCircle(ax + 11, 24, 6, ac);
    }
    // 左侧大号复古黑胶唱机
    tftDrawRoundCard(24, 44, 134, 134, 16, C_CARD2, C_BORDER);
    tftDrawVinylStatic(91, 111, 52);
    // 右侧拿铁咖啡杯与温馨桌面
    tftDrawCoffeeCup(234, 132, 0, C_CARD);
    tftFillRoundRect(184, 162, 100, 14, 6, C_PINK_DK);
    tftDrawTextCenter(234, 165, "LATTE TIME", C_ROSE, C_PINK_DK, 1);
    // 底部咖啡馆铭牌
    tftDrawRoundCard(24, 188, 272, 30, 12, C_CARD2, C_BORDER);
    tftDrawSakura(42, 203, 5, C_PINK, C_GOLD);
    tftDrawSakura(278, 203, 5, C_PINK, C_GOLD);
    tftDrawTextCenter(160, 196, "SAKURA CAFE", C_CREAM, C_CARD2, 2);
    frame = 0;
  }

  frame++;
  // 1) 黑胶唱片顺滑旋转高光 (零闪烁)
  tftUpdateVinylSpin(91, 111, 52, frame);

  // 2) 拿铁蒸汽轻柔摇曳
  if (frame % 2 == 0) {
    tftDrawCoffeeSteam(234, 116, frame / 2, C_CARD);
  }

  // 3) 右上角轻盈飘落的樱花瓣 (非爱心)
  for (int i = 0; i < 5; i++) {
    tftFillRect(px[i], py[i], 5, 4, C_CARD);
    py[i] += 3;
    px[i] += ((frame + i) % 3 == 0) ? -1 : 1;
    if (py[i] > 94) { py[i] = 36; px[i] = 172 + ((i * 29 + frame * 7) % 120); }
    if (px[i] < 168) px[i] = 292;
    if (px[i] > 294) px[i] = 170;
    tftFillRect(px[i], py[i], 5, 4, (i % 2 == 0) ? C_PINK : C_PINK_DK);
  }
}
