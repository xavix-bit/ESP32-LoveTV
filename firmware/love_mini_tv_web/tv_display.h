#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <FS.h>
#include <time.h>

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

  tftSPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));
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
}

static void tftDrawRoundCard(int x, int y, int w, int h, int r, uint16_t fill, uint16_t border) {
  tftFillRoundRect(x, y, w, h, r, border);
  tftFillRoundRect(x + 1, y + 1, w - 2, h - 2, max(0, r - 1), fill);
}

static void tftFillCircle(int cx, int cy, int r, uint16_t color) {
  for (int dy = -r; dy <= r; dy++) {
    int dx = (int)sqrtf((float)(r * r - dy * dy));
    tftFillRect(cx - dx, cy + dy, 2 * dx + 1, 1, color);
  }
}

// 水平渐变装饰条 (樱花粉 -> 柔雾青)
static void tftDrawGradBar(int x, int y, int w, int h) {
  for (int i = 0; i < w; i++) {
    float t = (float)i / max(1, w - 1);
    uint8_t r = (uint8_t)(255 * (1.0f - t) + 184 * t);
    uint8_t g = (uint8_t)(127 * (1.0f - t) + 116 * t);
    uint8_t b = (uint8_t)(168 * (1.0f - t) +  60 * t);
    uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    lineBuf[i] = swap16(c);
  }
  tftSPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));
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
      tftSPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));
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
  int w = rect->right - rect->left + 1;
  int h = rect->bottom - rect->top + 1;
  uint16_t* src = (uint16_t*)bitmap;
  tftSPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));
  tftSetAddr(rect->left, rect->top, rect->right, rect->bottom);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  tftSPI.transferBytes((uint8_t*)src, nullptr, w * h * 2);
  digitalWrite(TFT_CS, HIGH);
  tftSPI.endTransaction();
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

  if (pct >= 0) {
    if (!sameBar) {
      tftDrawRoundCard(38, 188, 244, 40, 10, C_CARD, C_PINK);
    }
    char pad[12];
    snprintf(pad, sizeof(pad), "%-8s", label.c_str());
    tftDrawText(50, 201, pad, C_CREAM, C_CARD, 2);
    int barX = 156, barY = 203, barW = 112, barH = 10;
    int fillW = (barW * constrain(pct, 0, 100)) / 100;
    if (fillW > 0)    tftFillRect(barX, barY, fillW, barH, C_PINK);
    if (fillW < barW) tftFillRect(barX + fillW, barY, barW - fillW, barH, C_DIM);
  } else {
    // 固定 142px 胶囊宽度居中显示，连续切模式时 100% 覆盖旧文字不留残影！
    int w = 142;
    int x = TFT_W - w - 10;
    tftFillRoundRect(x, 10, w, 24, 8, C_ROSE);
    tftDrawTextCenter(x + w / 2, 15, label.c_str(), C_WHITE, C_ROSE, 2);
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
    tftFillCircle(cx - 2, cy - 2, 4, C_GOLD);
    tftFillRect(cx - 1, cy - 16, 2, 4, C_GOLD);
    tftFillRect(cx - 1, cy + 12, 2, 4, C_GOLD);
    tftFillRect(cx - 16, cy - 1, 4, 2, C_GOLD);
    tftFillRect(cx + 12, cy - 1, 4, 2, C_GOLD);
  } else if (code <= 48) {
    tftFillCircle(cx - 5, cy + 1, 7, C_CLOUD);
    tftFillCircle(cx + 5, cy + 2, 6, C_CLOUD);
    tftFillCircle(cx, cy - 4, 7, C_CLOUD2);
    tftFillRect(cx - 10, cy + 2, 20, 6, C_CLOUD);
  } else {
    tftFillCircle(cx - 5, cy - 2, 6, C_CLOUD);
    tftFillCircle(cx + 5, cy - 1, 5, C_CLOUD);
    tftFillCircle(cx, cy - 6, 6, C_CLOUD2);
    tftFillRect(cx - 9, cy - 1, 18, 5, C_CLOUD);
    tftFillRect(cx - 7, cy + 7, 2, 6, C_RAIN);
    tftFillRect(cx,     cy + 9, 2, 6, C_RAIN);
    tftFillRect(cx + 7, cy + 7, 2, 6, C_RAIN);
  }
}

// 旋钮中断 (标准 16 态格雷码查表)
static volatile int encDelta = 0;
static uint8_t encLastState = 0;

void IRAM_ATTR onEncISR() {
  static const int8_t QEM[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };
  uint8_t s = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  encDelta += QEM[(encLastState << 2) | s];
  encLastState = s;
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
  tftDrawHeart(160, 88, 6, C_PINK, true);
  tftDrawTextCenter(160, 140, "LOVE MINI TV", C_CREAM, C_CARD, 2);
  tftDrawTextCenter(160, 174, "UPLOAD PHOTOS ON WEB", C_CYAN, C_CARD, 2);
}

// -------------------- CH 2: 精致 Bento 纪念日卡片 --------------------
static void renderLoveDaysChannel(const String& loveDate, const String& ip) {
  int days = calcLoveDays(loveDate);
  tftFillScreen(C_DARK);
  tftDrawRoundCard(12, 12, 296, 216, 16, C_CARD, C_BORDER);
  tftDrawGradBar(28, 14, 264, 4);

  // 左侧双层柔光立体爱心徽章
  tftFillCircle(82, 106, 44, C_PINK_DK);
  tftDrawHeart(82, 108, 5, C_ROSE, true);

  // 右侧天数 Bento 卡片
  tftFillRoundRect(142, 34, 150, 26, 12, C_PINK_DK);
  tftDrawTextCenter(217, 41, "LOVE DAYS", C_ROSE, C_PINK_DK, 2);

  char numBuf[16];
  snprintf(numBuf, sizeof(numBuf), "%d", days);
  int scale = (days >= 1000) ? 4 : 5;
  tftDrawTextCenter(217, 78, numBuf, C_GOLD, C_CARD, scale);
  tftDrawTextCenter(217, 134, "DAYS TOGETHER", C_CREAM, C_CARD, 1);

  // 底部圆角纪念日期胶囊
  tftDrawRoundCard(26, 172, 268, 40, 12, C_CARD2, C_BORDER);
  tftDrawHeart(46, 192, 2, C_PINK, false);
  char subBuf[32];
  snprintf(subBuf, sizeof(subBuf), "SINCE %s", loveDate.c_str());
  tftDrawTextCenter(166, 186, subBuf, C_CYAN, C_CARD2, 2);
  tftDrawHeart(274, 192, 2, C_PINK, false);
}

// -------------------- CH 3: 精致 Bento 时钟天气 + 峰值悬浮频谱音响 --------------------
static int visPeak[14] = {0};

static void drawAudioVisualizer(bool active, int audioLvl = 0) {
  static const uint16_t BAR_COL[14] = {
    C_ROSE, C_ROSE, C_PINK, C_PINK, C_ORANGE, C_GOLD, C_GOLD,
    C_MINT, C_MINT, C_CYAN, C_CYAN, C_PINK, C_ROSE, C_ROSE
  };
  // 真实音乐能量包络权重曲线（中间低音/人声更饱满，两侧高频微颤）
  static const uint8_t BAND_W[14] = {55, 70, 82, 92, 98, 100, 100, 96, 90, 84, 76, 68, 60, 52};
  const int baseX = 24, topY = 174, barW = 12, totalH = 42, maxH = 38;
  uint16_t bgSw   = swap16(C_CARD2);
  uint16_t peakSw = swap16(C_CREAM);
  uint16_t dimSw  = swap16(C_DIM);
  static uint8_t smoothH[14] = {3};

  for (int i = 0; i < 14; i++) {
    int targetH = 3;
    if (active) {
      int jitter = (int)(esp_random() % 11) - 4; // 细微频段差异
      int scaled = (audioLvl * BAND_W[i]) / 100 + jitter;
      targetH = constrain(scaled * maxH / 100, 4, maxH);
    }
    // 升快降慢，模拟专业音乐频谱阻尼感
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

    int x = baseX + i * 20;
    tftSPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));
    tftSetAddr(x, topY, x + barW - 1, topY + totalH - 1);
    digitalWrite(TFT_DC, HIGH);
    digitalWrite(TFT_CS, LOW);
    tftSPI.transferBytes((uint8_t*)charBuf, nullptr, barW * totalH * 2);
    digitalWrite(TFT_CS, HIGH);
    tftSPI.endTransaction();
  }
}

static void drawClockWeatherCard() {
  tftDrawRoundCard(214, 10, 96, 120, 14, C_CARD, C_BORDER);
  if (weatherCode >= 0 && weatherTemp > -90.0f) {
    drawWeatherIcon(262, 42, weatherCode);
    char tBuf[12];
    snprintf(tBuf, sizeof(tBuf), "%.0fC", weatherTemp);
    tftDrawTextCenter(262, 74, tBuf, C_GOLD, C_CARD, 2);
    tftDrawTextCenter(262, 102, weatherLabel(weatherCode), C_CREAM, C_CARD, 1);
    String cShort = weatherCity.substring(0, 10);
    tftDrawTextCenter(262, 114, cShort.c_str(), C_CYAN, C_CARD, 1);
  } else {
    tftDrawTextCenter(262, 58, "WEATHER", C_GRAY, C_CARD, 1);
    tftDrawTextCenter(262, 74, "WAIT...", C_CYAN, C_CARD, 1);
  }
}

static void renderClockChannel(bool fullRedraw, const String& ip, bool playing, int volPct, int audioLvl = 0, bool forceBottom = false) {
  static String lastHm = "", lastSec = "", lastDate = "";
  static int lastVolShown = -1;
  static int lastPlayShown = -1;

  if (fullRedraw) {
    lastHm = ""; lastSec = ""; lastDate = ""; lastVolShown = -1; lastPlayShown = -1;
    tftFillScreen(C_DARK);
    tftDrawRoundCard(10, 10, 196, 120, 14, C_CARD, C_BORDER);
    tftDrawGradBar(22, 12, 172, 3);
    drawClockWeatherCard();
    tftDrawRoundCard(10, 138, 300, 92, 14, C_CARD2, C_BORDER);
    tftFillRoundRect(162, 36, 32, 22, 6, C_PINK_DK);
  } else if (forceBottom) {
    lastVolShown = -1; lastPlayShown = -1;
    tftDrawRoundCard(10, 138, 300, 92, 14, C_CARD2, C_BORDER);
  }

  struct tm ti;
  char hmBuf[8]   = "--:--";
  char secBuf[6]  = "--";
  char dateBuf[24]= "SYNCING NTP";
  static const char* WDAYS[7] = {"SUN","MON","TUE","WED","THU","FRI","SAT"};
  if (getLocalTime(&ti, 5)) {
    snprintf(hmBuf,  sizeof(hmBuf),  "%02d:%02d", ti.tm_hour, ti.tm_min);
    snprintf(secBuf, sizeof(secBuf), "%02d", ti.tm_sec);
    snprintf(dateBuf,sizeof(dateBuf),"%04d-%02d-%02d %s", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, WDAYS[ti.tm_wday % 7]);
  }

  if (lastHm != hmBuf) {
    lastHm = hmBuf;
    tftDrawText(22, 32, hmBuf, C_CREAM, C_CARD, 4);
  }
  if (lastSec != secBuf) {
    lastSec = secBuf;
    tftDrawText(166, 40, secBuf, C_ROSE, C_PINK_DK, 2);
  }
  if (lastDate != dateBuf) {
    lastDate = dateBuf;
    tftDrawText(22, 96, dateBuf, C_CYAN, C_CARD, 1);
  }

  int pFlag = playing ? 1 : 0;
  if (lastPlayShown != pFlag) {
    lastPlayShown = pFlag;
    tftFillCircle(28, 156, 5, playing ? C_MINT : C_DIM);
    tftDrawText(40, 150, playing ? "ON AIR · PLAYING" : "K0: PLAY MUSIC  ", playing ? C_CREAM : C_GRAY, C_CARD2, 1);
  }
  if (lastVolShown != volPct) {
    lastVolShown = volPct;
    char vTag[12];
    snprintf(vTag, sizeof(vTag), "VOL %3d%%", volPct);
    tftDrawText(246, 150, vTag, C_ROSE, C_CARD2, 1);
  }
  drawAudioVisualizer(playing, audioLvl);
}

// -------------------- CH 4: 浪漫星空 + 无闪烁呼吸大爱心 --------------------
static void renderFireworkFrame(bool reset) {
  static int sx[12] = {24, 62, 108, 212, 258, 294, 42, 86, 236, 276, 148, 178};
  static int sy[12] = {26, 54, 30,  28,  52,  34,  156,184,158, 182, 22,  24};
  static int hx[4]  = {44, 92, 228, 274};
  static int hy[4]  = {170,130,150, 110};
  static uint8_t beat = 0;
  static int lastHeartS = -1;

  if (reset) {
    tftFillScreen(C_DARK);
    tftDrawRoundCard(10, 10, 300, 220, 16, C_DARK, C_BORDER);
    tftDrawRoundCard(42, 182, 236, 32, 12, C_CARD, C_PINK_DK);
    tftDrawTextCenter(160, 192, "YOU ARE MY SPECIAL", C_CREAM, C_CARD, 2);
    beat = 0;
    lastHeartS = -1;
  }

  for (int i = 0; i < 12; i++) {
    uint16_t sc = ((beat + i) % 4 == 0) ? C_GOLD : (((beat + i) % 4 == 2) ? C_CYAN : C_DIM);
    tftFillRect(sx[i], sy[i], 3, 3, sc);
  }

  for (int i = 0; i < 4; i++) {
    tftDrawHeart(hx[i], hy[i], 2, C_DARK, false);
    hy[i] -= 4;
    if (hy[i] < 38) hy[i] = 166;
    tftDrawHeart(hx[i], hy[i], 2, (i % 2 == 0) ? C_PINK : C_CYAN, false);
  }

  // 仅在心跳尺寸变化时才重绘中央大爱心，彻底消除闪烁！
  static const int SIZES[8] = {6, 6, 7, 6, 7, 6, 6, 6};
  int curS = SIZES[(beat / 2) % 8];
  if (curS != lastHeartS) {
    if (curS < lastHeartS) tftFillCircle(160, 102, 46, C_DARK);
    lastHeartS = curS;
    tftFillCircle(160, 102, curS * 6, C_PINK_DK);
    tftDrawHeart(160, 102, curS, C_ROSE, true);
  }
  beat++;
}
