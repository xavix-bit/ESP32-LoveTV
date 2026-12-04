# 📺 ESP32-LoveTV

> 基于 `ESP32-S3-N16R8` 的复古迷你彩色桌面小电视 —— 支持原生 MP3 播放、电子相册、恋爱纪念日、时钟天气、远程悄悄话与无线 Web/云端 OTA 升级。

![ESP32-LoveTV 成品预览](hardware/preview.jpg)

## ✨ 核心特性
- **复古 3D 打印外壳**：`94 × 64 × 46 mm` 零支撑纯原生 OpenSCAD 设计（`hardware/love_mini_tv.scad`），奶油白机身 + 焦糖棕屏幕框 + 兔耳天线 + 小短脚。
- **内置极简网页控制台**（无需 App）：
  - 🎵 **原生 MP3 直放**（`minimp3` Core 0 独立解码，支持 44.1kHz 完整长歌、实时音量调节与播放控制）
  - 🖼️ **相册自动裁切上传**（浏览器端自动裁切为 `320×240` JPEG，16MB Flash 可存上百张合照）
  - 💌 **纪念日 & 悄悄话**（断电记忆，支持局域网与后续异地云端推送）
  - 🚀 **无线 OTA 升级**（16MB 双分区防变砖，支持网页 `.bin` 上传与 GitHub Release 云端升级）

## 🛠️ 硬件清单
| 模块 | 规格 |
| :--- | :--- |
| 主控 | `ESP32-S3-N16R8` (`YD-ESP32-23`, 16MB Flash + 8MB PSRAM) |
| 屏幕与旋钮 | `2.4 寸 ST7789 SPI 彩屏 + 板载 EC11 编码器` |
| 音频 | `MicroDeer ICS43434 + MAX98357A` 音频二合一板 + `24×13mm` 小喇叭 |

## 🔌 当前测试接线（`love_mini_tv_web`）
| 音频板引脚 | `ESP32-S3-N16R8` |
| :---: | :---: |
| `VCC` | `3V3` |
| `GND` | `GND` |
| `LRCLK` | `GPIO 15` |
| `BCLK` | `GPIO 16` |
| `DIN` | `GPIO 17` |

## 🚀 快速烧录（Arduino IDE 2.3.4 + `esp32@3.3.12`）
1. 打开 `firmware/love_mini_tv_web/love_mini_tv_web.ino`（**无需安装任何第三方库**）
2. `Tools → Flash Size → 16MB (128Mb)`
3. `Tools → Partition Scheme → 16M Flash (3MB APP/9.9MB FATFS)`
4. 上传后连接 Wi-Fi 热点 `LoveTV-Setup`，浏览器访问 `http://192.168.4.1` 即可配网与传歌。
