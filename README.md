# <img src="docs/icons/tv.svg" width="28" height="28" align="absmiddle" /> ESP32-LoveTV

<p>
  <img src="https://img.shields.io/badge/MCU-ESP32--S3--N16R8-d9467a?style=flat-square" alt="ESP32-S3-N16R8" />
  <img src="https://img.shields.io/badge/Firmware-v2.6.2-2563eb?style=flat-square" alt="Firmware v2.6.2" />
  <img src="https://img.shields.io/badge/3D%20Shell-v3.2%20Support--Free-8b5a2b?style=flat-square" alt="Shell v3.2" />
  <img src="https://img.shields.io/badge/Dependencies-Zero%20External%20Libs-16a34a?style=flat-square" alt="Zero External Libs" />
</p>

> 基于 `ESP32-S3-N16R8` 的开源复古迷你彩色桌面小电视 —— **零第三方库依赖、全免支撑 3D 打印外壳、不到百元即可完整复刻**。
> 集电子相册、中文拍立得情话卡、恋爱纪念日、时钟天气、原生 MP3 / 网络电台播放器、樱花咖啡馆动态摆件、中文待办手账与番茄钟于一体，自带免 App 网页控制台与云端 OTA 升级。

<p align="center">
  <img src="hardware/preview.jpg" alt="ESP32-LoveTV 成品实拍" width="88%" />
</p>

---

## <img src="docs/icons/layout.svg" width="20" height="20" align="absmiddle" /> 网页控制台预览（零 App · `http://lovetv.local`）

同局域网下手机或电脑浏览器直接打开，支持 **1:1 实时同屏预览**、闪存/内存仪表盘、快捷遥控、相册自动裁切与中文情话卡生成、本地/云端混合歌单管理及无线 OTA 升级（支持亮/暗色主题切换）：

<p align="center">
  <img src="docs/web_ui.jpg" alt="ESP32-LoveTV 网页控制台界面" width="94%" />
</p>

---

## <img src="docs/icons/sparkles.svg" width="20" height="20" align="absmiddle" /> 核心功能一览（Firmware `v2.6.2` · 外壳 `v3.2`）

### 1. 六大频道（CH 01 ~ CH 06）
| 频道 | 名称 | 功能说明 |
| :---: | :--- | :--- |
| **CH 01** | **专属相册** | 轮播合照与拍立得中文情话卡，支持自定义轮播间隔与 7 种转场特效 |
| **CH 02** | **恋爱纪念日** | 自动计算相爱天数、周数、年数，以及距离下一个百天里程碑的倒计时 |
| **CH 03** | **时钟天气音乐** | 大号翻页时钟、Open-Meteo 免费实时天气、旋转黑胶唱片与实时跳动音频频谱 |
| **CH 04** | **樱花咖啡馆** | 治愈系动态樱花雨 + 冒热气咖啡杯桌面摆件动画 |
| **CH 05** | **待办手账** | 中文 To-Do 清单，网页端新增或勾选后自动渲染推送到屏幕 |
| **CH 06** | **咖啡馆番茄钟** | 大号翻页倒计时（5–60 分钟可调），零闪烁局部刷新 + 结束提示音 |

### 2. 实体旋钮与按键操控（免开网页即可日常使用）
| 实体键 | 操作手势 | 效果 |
| :--- | :--- | :--- |
| **EC11 大旋钮** | **短按** | 顺次切换 5 档模式：`CH 切台` → `PIC 翻相册/调番茄` → `VOL 音量` → `BRI 亮度` → `SONG 切歌` |
| **EC11 大旋钮** | **左右旋转** | 调节当前档位（`CH 06` 暂停且在 `PIC` 档时拧旋钮，可直接按 `±5 分钟` 调整 5~60 分） |
| **EC11 大旋钮** | **按住并旋转** | 任意档位下直接快速调节音量 |
| **EC11 大旋钮** | **双击** | `CH 06` 番茄钟：开始/暂停；`SONG` 档：切换播放模式（列表/单曲/随机/单次）；`CH 01` 相册：下一张 |
| **K0 独立黑键** | **单击 / 双击** | 单击：播放 / 暂停音乐；双击：下一首 |
| **K0 独立黑键** | **长按 1 秒** | 一键息屏休眠 / 唤醒点亮屏幕 |

### 3. 音乐电台、氛围夜灯与稳定性设计
- **统一混合播放队列 + 后台预缓冲**：Core 1 独立 `minimp3` 软解 + I2S 输出，支持本地 44.1kHz 长歌 MP3、在线云端搜歌与网络电台混排连播；当前歌曲稳播 4 秒后自动在后台用 PSRAM / Flash 预缓冲下一首云端歌曲。
- **4 档实时 DSP 音效**：原声 / 暖音人声 / 复古电台 / 饱满低音，针对迷你腔体小喇叭调音优化。
- **夜间护眼与亮度记忆**：开启夜间护眼后，`23:00–07:00` 自动降至柔和低亮度；若手动拧亮，重启/升级均记住，次日白天自动恢复护眼。
- **四档氛围夜灯**：利用主控板载 `GPIO 48` RGB LED 提供关闭 / 暖黄夜灯 / 樱花粉 / 亮白手电四档切换，开机默认关闭不刺眼。
- **Wi-Fi 后台自愈 & 双分区防变砖 OTA**：路由器重启或临时断网后自动后台重连；16MB 双分区支持网页上传 `.bin` 与云端一键 OTA，升级后相册、音乐与设置全部保留。

---

## <img src="docs/icons/bom.svg" width="20" height="20" align="absmiddle" /> 硬件 BOM 采购清单（总成本约 ¥75–95）

| 类别 | 推荐型号 / 规格 | 数量 | 说明与选购要点 |
| :--- | :--- | :---: | :--- |
| **主控板** | `YD-ESP32-23`（`ESP32-S3-N16R8`） | 1 | **16MB Flash + 8MB OPI PSRAM**，选择**排针朝下焊接**版本（完美卡入外壳底槽） |
| **屏幕一体板** | `2.4 寸 ST7789 SPI 彩屏 + 板载 EC11 旋钮 + K0 键` | 1 | 常见蓝色 PCB，实测外尺寸 `90.8 × 43.8 mm`，四角孔距 `85.0 × 37.0 mm` |
| **音频功放板** | `MicroDeer ICS43434 + MAX98357A` 二合一板（或纯 `MAX98357A` 模块） | 1 | 仅使用 I2S 功放部分；二合一板体积小巧，注意供电红线见下文 |
| **腔体喇叭** | `27 × 27 mm`（或 `28 × 28 mm`）`4Ω 3W` 方形带腔体喇叭 | 1 | 推荐厚度 `≤ 10 mm`，带 `PH2.0 2P` 插头优先 |
| **连接线材** | `28AWG` 超软硅胶线（红/黑） | 若干 | **强烈推荐直接焊接**，不要整根插杜邦母头，机内空间和可靠性提升 10 倍 |
| **紧固与胶水** | `M3 × 6 mm` 螺丝 × 4 + `B7000` 慢干软胶 | 1 套 | M3 螺丝固定屏幕蓝板；B7000 用于粘喇叭、正面装饰框与小短腿 |
| **3D 打印耗材** | 双色 PLA（推荐：哑光象牙白 + 哑光巧克力棕） | ~95g | 机身+后盖约 `85g`，屏幕框+腿+天线约 `10g` |

---

## <img src="docs/icons/wiring.svg" width="20" height="20" align="absmiddle" /> 完整引脚接线表

### 1. 2.4 寸 ST7789 + EC11 + K0 屏幕蓝板（从左到右 12 针丝印）
| 蓝板丝印（左→右） | `YD-ESP32-23` 引脚 | 用途说明 |
| :---: | :---: | :--- |
| `GND` | `GND` | 公共地 |
| `VCC` | `3V3`（或 `5V`） | 屏幕支持 `3.3V / 5V`；若接 `5V` 需先确认开发板 `IN-OUT` 焊盘已短接 |
| `SCL` | `GPIO 12` | SPI 时钟 |
| `SDA` | `GPIO 11` | SPI 数据（MOSI） |
| `RES` | `GPIO 13` | 屏幕复位 |
| `DC` | `GPIO 14` | 数据 / 命令切换 |
| `CS` | `GPIO 10` | SPI 片选 |
| `BLK` | `GPIO 21` | 背光 PWM 调光 |
| `A` | `GPIO 4` | EC11 编码器 A 相 |
| `B` | `GPIO 5` | EC11 编码器 B 相 |
| `PUSH` | `GPIO 6` | EC11 按下按键 |
| `K0` | `GPIO 7` | 右下角独立黑键 |

### 2. 音频功放板（I2S）
| 音频板引脚 | `YD-ESP32-23` 引脚 | 用途说明 |
| :---: | :---: | :--- |
| **`VCC`** | **`3V3`** | **严禁接 `5V`** |
| `GND` | `GND` | 公共地 |
| `LRCLK` (`LRC`) | `GPIO 15` | I2S 声道时钟 |
| `BCLK` | `GPIO 16` | I2S 位时钟 |
| `DIN` | `GPIO 17` | I2S 音频数据输入 |

> ### <img src="docs/icons/alert.svg" width="18" height="18" align="absmiddle" /> 接线三大关键注意事项（必读）
> 1. **`ICS43434 + MAX98357A` 二合一板绝对不能接 `5V`**：板载 `ICS43434` 麦克风芯片最大耐压仅 `3.6V`，接 `5V` 会直接烧毁模块，请务必接 **`3V3`**（若使用纯 `MAX98357A` 单功放板则 `3V3 / 5V` 均可，接 `3V3` 同样响亮省心）。
> 2. **`YD-ESP32-23` 的 `5V` 引脚默认可能无输出**：若用 `5V` 脚给屏幕供电，需先短接开发板上的 `IN-OUT` 焊盘；最稳妥的方案是屏幕和音频板统一接 `3V3`。
> 3. **EC11 的 `A (GPIO 4)` / `B (GPIO 5)` 务必焊牢**：任意一根虚焊、内部铜芯折断或接错脚位，都会出现**朝同一方向拧旋钮但音量/频道乱跳**的现象。建议焊完先通电实测旋钮顺滑递增/递减后再封壳。

---

## <img src="docs/icons/cube.svg" width="20" height="20" align="absmiddle" /> 3D 打印外壳指南（`v3.2` 100% 零支撑防摔加固版）

外壳源码位于 [`hardware/love_mini_tv.scad`](hardware/love_mini_tv.scad)，成品尺寸 `106 × 60 × 56 mm`，已通过多轮实物试装与跌落加固精校：
- **右侧阶梯式「遮丑」Type-C 窗**：外观只露出精致的金属 C 口，彻底隐藏内部电路与焊点
- **防摔加强筋 M3 螺丝柱（v3.2）**：加粗柱体 + 根部 45° 宽底座 + 双向加强筋直连四周厚壁，大幅提升抗跌落与快递运输强度
- **底部双轨零旷量卡槽 + 后盖 3 点压板止推柱**：合盖即 6 自由度锁死开发板，插拔数据线稳固不晃动
- **后盖 6 点咔哒止口**：`4.5 mm` 深定位唇边 + 四周 6 颗卡扣凸条，免螺丝紧配且方便随时拆装维护

### 现成 STL 文件清单（全部位于 [`hardware/stl/`](hardware/stl/)）
| STL 文件 | 推荐配色 | 摆放朝向 | 说明 |
| :--- | :--- | :--- | :--- |
| `tv_body.stl` | 哑光象牙白 | 前面板朝下平放 | 电视主机身（内置屏幕遮光围挡、M3 螺丝柱、ESP32 双轨槽） |
| `back_cover.stl` | 哑光象牙白 | 背面朝下平放 | 6 点咔哒后盖（内置喇叭卡槽、声栅、3 点 ESP32 压柱） |
| `front_bezel.stl` | 哑光巧克力棕 | 正面朝上平放 | 撞色立体屏幕框，大幅提升复古层次感 |
| `tv_legs.stl` | 哑光巧克力棕 | 底面平放（一次 4 条） | 4 条复古外八字圆锥小短腿 |
| `antenna_ears.stl` | 哑光巧克力棕 | 削平背面躺平打印 | 顶部 Q 版兔耳天线（躺打让层纹沿杆身纵向受力，抗折不易断） |
| `fit_test.stl` *(可选)* | 任意 | 前面板朝下平放 | **5 分钟（约 6g）快速试装薄片**：打印整机前先验孔距与旋钮开孔 |

### 推荐切片参数（以 Bambu Lab A1 mini / 常见 FDM 为例）
- **支撑**：**全部关闭（0 支撑）**
- **层高**：`0.16 mm`（表面更细腻）或 `0.20 mm`
- **壁厚与填充**：2–3 层墙，`15%` 陀螺仪（Gyroid）填充
- **热床温度**：PLA + PEI 纹理板建议 `65°C`（防止长条外壳翘边）
- **参数化微调**：如果采购的屏幕孔距或喇叭尺寸略有差异，用 [OpenSCAD](https://openscad.org/) 打开 `hardware/love_mini_tv.scad`，修改顶部的 `pcb_hole_dx`、`pcb_hole_dz`、`spk_w` 等变量即可重新导出。

---

## <img src="docs/icons/wrench.svg" width="20" height="20" align="absmiddle" /> 组装与避坑手册

1. **走线整理**：使用 `28AWG` 硅胶线直接焊接，长度控制在 **`8–10 cm`**；线束顺着屏幕蓝板与主控之间自然盘绕，避免垫在 ESP32 底部导致板子悬空、Type-C 口错位。
2. **先装屏幕再装旋钮帽**：拔下 EC11 旋钮帽 → 屏幕蓝板对准四角螺丝柱，拧入 4 颗 `M3 × 6 mm` 螺丝 → 锁紧后从正面把旋钮帽按回金属轴上。
3. **开发板严禁涂胶水**：`YD-ESP32-23` **排针朝下**直接落入底部双轨卡槽即可对齐右侧 Type-C 窗，合上后盖会被后盖的 3 根顶柱牢牢锁死。**切勿往开发板底部或 Type-C 口周围涂胶水**，胶水极易渗进接口内部导致接触不良。
4. **喇叭防破音贴装（关键）**：
   - 将方形喇叭放入后盖声腔卡槽，用 `B7000` 胶沿塑料边框四周轻点一圈固定，**严禁沾到黑色振膜**。
   - **切忌把喇叭死命往声栅方向压实**——保持振膜与后盖声栅之间留出约 `0.5 mm` 呼吸间隙，否则高音量播放时振膜拍打外壳会出现明显破音。
5. **外观件粘贴与快递提示**：
   - 屏幕撞色框与底部 4 条短腿用少量 `B7000` 点涂静置几分钟即非常牢固。
   - 如需**寄快递送人**，建议**顶部兔耳天线先不要粘死**，拆下单独包好，对方收到后再直接插进顶部圆孔，防止运输压断。

---

## <img src="docs/icons/rocket.svg" width="20" height="20" align="absmiddle" /> 固件编译、烧录与首次配网

本固件采用**零第三方库**架构（仅依赖官方 `esp32` Arduino Core 自带库 + 内置 `minimp3` 与 `tjpgd`），克隆即可直接编译。

### 方法一：Arduino IDE（推荐新手）
1. 安装 Arduino IDE `2.3.x`，在开发板管理器中安装 **`esp32 by Espressif Systems` 版本 `3.3.12`**。
2. 打开 `firmware/love_mini_tv_web/love_mini_tv_web.ino`。
3. 按下表严格核对 `Tools` 编译菜单：
   - **Board**：`ESP32S3 Dev Module`
   - **Flash Size**：`16MB (128Mb)`
   - **Partition Scheme**：`16M Flash (3MB APP/9.9MB FATFS)`
   - **PSRAM**：`OPI PSRAM`
4. 数据线连接 `YD-ESP32-23` 的 `UART` / `USB` 口，点击 **Upload** 烧录。

### 方法二：`arduino-cli` 一行命令编译
```bash
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi \
  firmware/love_mini_tv_web
```

### 首次上电配网与日常使用
1. 首次通电（或换了新环境找不到已保存 Wi-Fi 时），小电视会自动开启无密码热点 **`LoveTV-Setup`**。
2. 手机或电脑连接 `LoveTV-Setup`，浏览器访问 **`http://192.168.4.1`**。
3. 打开「网络与云 OTA」标签页，填入家里的 **2.4GHz Wi-Fi 名称与密码**（注意：ESP32-S3 不支持 5GHz 频段）并保存重启。
4. 联网成功后，同局域网下浏览器访问 **`http://lovetv.local`**（或开机显示的局域网 IP）即可上传照片、MP3、发送情话卡与待办事项。

### 进阶：配置自己的云端一键 OTA（可选）
开源源码中的 [`ota_config.h`](firmware/love_mini_tv_web/ota_config.h) 默认留空，不硬编码任何个人域名。你可以：
- 直接在网页端「网络与云 OTA」页面手动上传 `.bin` 进行局域网无线升级；
- 或者 Fork 本仓库后，在 GitHub 仓库的 `Settings → Secrets and variables → Actions` 中配置 `CLOUDFLARE_API_TOKEN`、`CLOUDFLARE_ACCOUNT_ID` 和 `OTA_BASE_URL`（可选配 `MUSIC_API_URL`），推送 `firmware/` 改动时 GitHub Actions 会自动运行单测、编译并发布到你的 Cloudflare Pages，实现一键云端升级。

---

## <img src="docs/icons/code.svg" width="20" height="20" align="absmiddle" /> 架构与本地单元测试

固件采用核心逻辑与硬件解耦设计，可在任意桌面环境用 `g++` 直接运行核心状态机、队列与媒体索引单元测试（无需连接开发板）：

```bash
g++ -std=c++17 -Wall -Wextra -Wno-missing-field-initializers -Werror tests/test_core.cpp -o test_core
./test_core
```

```text
ESP32-LoveTV/
├── docs/
│   ├── icons/                   # README 专用 SVG 矢量图标
│   └── web_ui.jpg               # 网页控制台界面截图
├── firmware/love_mini_tv_web/   # 零第三方库 ESP32-S3 完整固件
│   ├── love_mini_tv_web.ino     # 主入口、Web API、Wi-Fi 自愈与云端 OTA
│   ├── tv_controller.h          # 单一状态机（6 频道 / 手势 / 防抖 NVS / 护眼 / 番茄钟）
│   ├── screen_compositor.h      # ST7789 画面合成器与零闪烁局部刷新引擎
│   ├── audio_engine.h           # Core 1 minimp3 解码、DSP 音效与后台预缓冲
│   ├── play_queue.h             # 本地 + 云端 + 电台统一混合播放队列
│   ├── esp32_adapters.h         # IRAM 安全 EC11 编码器防抖中断与硬件适配层
│   └── web_ui.h                 # 内置响应式单页 Web 控制台与完整使用说明书
├── hardware/
│   ├── love_mini_tv.scad        # v3.2 参数化 OpenSCAD 外壳源码
│   ├── preview.jpg              # 成品实拍预览图
│   └── stl/                     # 开箱即打的 v3.2 免支撑 STL 文件
└── tests/
    └── test_core.cpp            # C++17 宿主机核心单元测试
```
