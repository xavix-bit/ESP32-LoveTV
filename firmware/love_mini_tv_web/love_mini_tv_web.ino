#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>

#include "ota_config.h"
#include "platform_ports.h"
#include "tv_controller.h"
#include "media_library.h"
#include "play_queue.h"
#include "display_driver.h"
#include "screen_compositor.h"
#include "audio_engine.h"
#include "esp32_adapters.h"
#include "web_ui.h"

// ============================================================================
// 复古迷你彩色小电视 ESP32-LoveTV v2.0.0 (模块化深层架构重构版)
//   - TvController     : 单一状态机与事件调度 (EC11 + K0 + Web) + 延迟 NVS 持久化
//   - DisplayDriver    : 12MHz SPI + 越界裁剪安全 + Surface 抽象
//   - ScreenCompositor : 樱花咖啡馆 4 频道 + 2-rect OSD + OTA 进度叠层
//   - AudioEngine      : Core 1 独立互斥命令引擎 + 单一 PCM 管线
//   - MediaLibrary     : 内存媒体索引 (/music, /photos, /music_titles.txt)
// 硬件：YD-ESP32-23 (ESP32-S3-N16R8, 16MB Flash + 8MB OPI PSRAM)
// ============================================================================

const char* FW_VER = "v2.6.2";

// -------------------- 硬件适配器与核心深模块实例化 --------------------
WebServer         server(80);
Esp32KvStore      kvStore;
Esp32StoragePort  storagePort;
Esp32ClockPort    clockPort;
Esp32InputAdapter inputAdapter;
St7789Surface     tftSurface;

TvController      controller;
ScreenCompositor  compositor(tftSurface);
MediaLibrary      mediaLib(storagePort);
PlayQueue         playQueue(storagePort);
AudioEngine       audioEngine;
SemaphoreHandle_t queueMutex = nullptr;

// -------------------- 队列播放与无缝预缓冲辅助 --------------------
void playQueueItem(const QueueItem& it) {
  if (it.kind == QueueKind::Local) {
    audioEngine.playFile(it.ref);
  } else if (it.kind == QueueKind::Cloud) {
    audioEngine.playCloudOrPrefetched(it.ref, it.title);
  } else {
    audioEngine.playRadio(it.ref, it.title);
  }
}

bool playQueueStep(int dir, bool naturalEnd, const std::string& fallbackTrack) {
  QueueItem next;
  bool useQ = false;
  bool hasNext = false;
  const std::string pm = controller.snapshot().playMode;
  if (queueMutex) {
    xSemaphoreTake(queueMutex, portMAX_DELAY);
    if (!playQueue.empty()) {
      useQ = true;
      hasNext = playQueue.advance(pm, dir, esp_random(), naturalEnd, next);
    }
    xSemaphoreGive(queueMutex);
  }
  if (useQ) {
    if (hasNext) { playQueueItem(next); return true; }
    return false;
  }
  if (naturalEnd && pm == "once") return false;
  std::string f = mediaLib.nextTrack(fallbackTrack, pm, naturalEnd ? 0 : dir, esp_random());
  if (!f.empty()) { audioEngine.playFile(f); return true; }
  return false;
}

// -------------------- 运行时辅助状态 --------------------
String      pendingCloudOtaUrl = "";
uint32_t    lastWeatherMs      = 0;
bool        weatherFetchReq    = false;
std::string savedSsid          = "";
std::string savedPass          = "";
bool        wifiServicesReady  = false;
bool        apFallbackActive   = false;
uint32_t    lastWifiRetryMs    = 0;
int         lampMode           = 0; // 0=关 1=暖黄夜灯 2=樱花粉 3=亮白手电

void applyLampMode(int m) {
  lampMode = constrain(m, 0, 3);
  if      (lampMode == 1) rgbLedWrite(48, 255, 150, 50);  // 暖黄小夜灯
  else if (lampMode == 2) rgbLedWrite(48, 255, 60, 130);  // 樱花粉氛围
  else if (lampMode == 3) rgbLedWrite(48, 255, 255, 255); // 亮白手电筒
  else                    rgbLedWrite(48, 0, 0, 0);       // 关闭
}

File     uploadFile;
String   uploadMusicTitle   = "";
String   uploadMusicFile    = "";

uint8_t* memUploadBuf       = nullptr;
size_t   memUploadCap       = 0;
size_t   memUploadLen       = 0;
String   memUploadTitle     = "";

// -------------------- 动作执行胶水 (TvController -> Audio / Backlight / OSD) --------------------
void applyBacklightNow() {
  tftSurface.setBacklightPwm(controller.computeBacklightPwm(clockPort));
}

void executeAction(const TvAction& act) {
  if (act.backlightDirty) applyBacklightNow();

  switch (act.audio) {
    case AudioActionType::SetVolume:
      audioEngine.setVolume(act.audioValue);
      break;
    case AudioActionType::TogglePlayPause: {
      AudioStatus st = audioEngine.status();
      if (st.playing) {
        audioEngine.togglePause();
        bool nowPaused = !st.paused;
        controller.showTransientOsd(nowPaused ? "PAUSED" : "PLAYING", clockPort.nowMs(), 1800);
        if (!controller.snapshot().screenOff) compositor.renderOsd(controller.snapshot().osd);
      } else {
        QueueItem cur;
        bool hasQ = false;
        if (queueMutex) {
          xSemaphoreTake(queueMutex, portMAX_DELAY);
          if (!playQueue.empty()) {
            int idx = playQueue.currentIndex();
            if (idx < 0) idx = 0;
            hasQ = playQueue.selectIndex(idx, cur);
          }
          xSemaphoreGive(queueMutex);
        }
        if (hasQ) {
          playQueueItem(cur);
          controller.showTransientOsd("PLAYING", clockPort.nowMs(), 1800);
          if (!controller.snapshot().screenOff) compositor.renderOsd(controller.snapshot().osd);
        } else {
          std::string first = mediaLib.firstTrack();
          if (!first.empty()) {
            audioEngine.playFile(first);
            controller.showTransientOsd("PLAYING", clockPort.nowMs(), 1800);
            if (!controller.snapshot().screenOff) compositor.renderOsd(controller.snapshot().osd);
          }
        }
      }
      break;
    }
    case AudioActionType::NextTrack:
    case AudioActionType::PrevTrack: {
      AudioStatus st = audioEngine.status();
      int dir = (act.audio == AudioActionType::NextTrack) ? 1 : -1;
      playQueueStep(dir, false, st.track);
      break;
    }
    default:
      break;
  }

  const TvSnapshot& snap = controller.snapshot();
  if (!snap.screenOff) {
    if (act.knobBadgeChanged && snap.channel == 2) compositor.renderClockTopStatus(snap);
    if (act.pomoPartialRedraw && snap.channel == 5) compositor.renderPomodoroChannel(snap, false);
    if (act.osdChanged) compositor.renderOsd(snap.osd);
  }
}

void dispatchEvent(const TvEvent& ev) {
  TvAction act = controller.dispatch(ev, clockPort.nowMs());
  executeAction(act);
}

// -------------------- 免费实时天气同步 (Open-Meteo) --------------------
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  std::string lat  = kvStore.getString("wLat", "31.23");
  std::string lon  = kvStore.getString("wLon", "121.47");
  std::string city = kvStore.getString("wCity", "Shanghai");

  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + lat.c_str() +
               "&longitude=" + lon.c_str() + "&current=temperature_2m,weather_code";
  HTTPClient http;
  http.setTimeout(5000);
  if (http.begin(url)) {
    if (http.GET() == 200) {
      String body = http.getString();
      int ci = body.indexOf("\"current\"");
      if (ci > 0) {
        int ti = body.indexOf("\"temperature_2m\":", ci);
        int wi = body.indexOf("\"weather_code\":", ci);
        TvEvent ev;
        ev.type  = TvEventType::WeatherUpdated;
        ev.fval  = (ti > 0) ? body.substring(ti + 17).toFloat() : controller.snapshot().weatherTemp;
        ev.value = (wi > 0) ? body.substring(wi + 15).toInt()   : controller.snapshot().weatherCode;
        ev.text  = city;
        dispatchEvent(ev);
      }
    }
    http.end();
  }
  lastWeatherMs = millis();
}

// -------------------- HTTP API 路由 (WebAdapter -> TvController / MediaLibrary / AudioEngine) --------------------
void setupWebRoutes() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });

  // 实时同屏预览：零额外内存直出 320x240 16-bit RGB565 BMP (BI_BITFIELDS, top-down)
  server.on("/api/screen.bmp", HTTP_GET, []() {
    const uint16_t* fb = tftSurface.mirrorBuffer();
    if (!fb) { server.send(503, "text/plain", "NO_PSRAM"); return; }
    static const uint8_t HDR[66] = {
      'B','M', 0x42,0x58,0x02,0x00, 0,0,0,0, 0x42,0,0,0,
      40,0,0,0, 0x40,0x01,0,0, 0x10,0xFF,0xFF,0xFF, 1,0, 16,0,
      3,0,0,0, 0x00,0x58,0x02,0x00, 0x13,0x0B,0,0, 0x13,0x0B,0,0, 0,0,0,0, 0,0,0,0,
      0x00,0xF8,0x00,0x00, 0xE0,0x07,0x00,0x00, 0x1F,0x00,0x00,0x00
    };
    WiFiClient c = server.client();
    c.print("HTTP/1.1 200 OK\r\nContent-Type: image/bmp\r\nContent-Length: 153666\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
    c.write(HDR, sizeof(HDR));
    const uint8_t* ptr = (const uint8_t*)fb;
    size_t rem = TFT_W * TFT_H * 2;
    while (rem > 0 && c.connected()) {
      size_t n = rem > 4096 ? 4096 : rem;
      c.write(ptr, n);
      ptr += n;
      rem -= n;
      yield();
    }
  });

  server.on("/api/status", HTTP_GET, []() {
    const TvSnapshot& s = controller.snapshot();
    AudioStatus au = audioEngine.status();
    String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    int flashPct = (mediaLib.totalBytes() > 0) ? (int)((mediaLib.usedBytes() * 100ULL) / mediaLib.totalBytes()) : 0;
    uint32_t heapTot = ESP.getHeapSize(), heapFree = ESP.getFreeHeap();
    int heapPct = (heapTot > 0) ? (int)(((heapTot - heapFree) * 100ULL) / heapTot) : 0;
    std::string tTitle = (au.track == "RADIO") ? au.radioTitle : (au.track.empty() ? "" : mediaLib.titleOf(au.track));

    String json = "{";
    json += "\"ver\":\"" + String(FW_VER) + "\",";
    json += "\"fsType\":\"" + String(storagePort.isFFat() ? "FFat" : "LittleFS") + "\",";
    json += "\"totalMB\":\"" + String(mediaLib.totalBytes() / 1048576.0f, 2) + "\",";
    json += "\"usedMB\":\"" + String(mediaLib.usedBytes() / 1048576.0f, 2) + "\",";
    json += "\"flashPct\":" + String(flashPct) + ",";
    json += "\"heapPct\":" + String(heapPct) + ",";
    json += "\"uptimeSec\":" + String(millis() / 1000) + ",";
    json += "\"rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + ",";
    json += "\"ip\":\"" + ip + "\",";
    json += "\"playing\":" + String(au.playing ? "true" : "false") + ",";
    json += "\"paused\":" + String(au.paused ? "true" : "false") + ",";
    json += "\"track\":\"" + String(MediaLibrary::jsonEscape(au.track).c_str()) + "\",";
    json += "\"trackTitle\":\"" + String(MediaLibrary::jsonEscape(tTitle).c_str()) + "\",";
    json += "\"vol\":" + String(s.volPercent) + ",";
    json += "\"eqMode\":" + String(audioEngine.eqMode()) + ",";
    json += "\"lampMode\":" + String(lampMode) + ",";
    json += "\"pomoRun\":" + String(s.pomoRunning ? "true" : "false") + ",";
    json += "\"pomoBreak\":" + String(s.pomoBreak ? "true" : "false") + ",";
    json += "\"pomoRemain\":" + String(s.pomoRemainSec) + ",";
    json += "\"pomoTotal\":" + String(s.pomoTotalSec) + ",";
    json += "\"pomoDone\":" + String(s.pomoCompleted) + ",";
    json += "\"playMode\":\"" + String(s.playMode.c_str()) + "\",";
    json += "\"channel\":" + String(s.channel) + ",";
    json += "\"knobMode\":" + String(s.knobMode) + ",";
    json += "\"brightness\":" + String(s.brightness) + ",";
    json += "\"nightMode\":" + String(s.nightMode ? "true" : "false") + ",";
    json += "\"screenOff\":" + String(s.screenOff ? "true" : "false") + ",";
    json += "\"slideSec\":" + String(s.slideSec) + ",";
    json += "\"trans\":" + String(s.transStyle) + ",";
    json += "\"weatherTemp\":" + String(s.weatherTemp, 1) + ",";
    json += "\"weatherCode\":" + String(s.weatherCode) + ",";
    json += "\"weatherCity\":\"" + String(MediaLibrary::jsonEscape(s.weatherCity).c_str()) + "\",";
    json += "\"loveDate\":\"" + String(MediaLibrary::jsonEscape(s.loveDate).c_str()) + "\",";
    json += "\"loveNote\":\"" + String(MediaLibrary::jsonEscape(kvStore.getString("loveNote", "你是我最特别的人")).c_str()) + "\",";
    json += "\"otaUrl\":\"" + String(MediaLibrary::jsonEscape(kvStore.getString("otaUrl", DEFAULT_OTA_URL)).c_str()) + "\",";
    json += "\"musicApi\":\"" + String(MediaLibrary::jsonEscape(kvStore.getString("musicApi", DEFAULT_MUSIC_API)).c_str()) + "\",";
    json += "\"music\":" + String(mediaLib.musicJson().c_str()) + ",";
    json += "\"photos\":" + String(mediaLib.photosJson().c_str());
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/api/play", HTTP_GET, []() {
    audioEngine.playFile(server.arg("f").c_str());
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/radio", HTTP_GET, []() {
    String u = server.arg("url"), n = server.arg("name");
    if (u.length() < 8) { server.send(400, "text/plain", "BAD_URL"); return; }
    kvStore.putString("lastRadio", u.c_str());
    audioEngine.playRadio(u.c_str(), n.c_str());
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/musicapi", HTTP_GET, []() {
    kvStore.putString("musicApi", server.arg("url").c_str());
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/playmem", HTTP_POST,
    []() { server.send(200, "text/plain", "OK"); },
    []() {
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        audioEngine.stop();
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
          audioEngine.playMemoryBuffer(memUploadBuf, memUploadLen, memUploadTitle.c_str());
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
      TvEvent ev; ev.type = TvEventType::K0Click; dispatchEvent(ev);
    } else if (a == "stop") {
      audioEngine.stop();
    } else if (a == "next" || a == "prev") {
      AudioStatus st = audioEngine.status();
      playQueueStep(a == "next" ? 1 : -1, false, st.track);
    } else if (a == "beep") {
      audioEngine.beep();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/vol", HTTP_GET, []() {
    TvEvent ev; ev.type = TvEventType::WebSetVolume; ev.value = server.arg("v").toInt();
    dispatchEvent(ev);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/mode", HTTP_GET, []() {
    TvEvent ev; ev.type = TvEventType::WebSetPlayMode; ev.text = server.arg("m").c_str();
    dispatchEvent(ev);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/eq", HTTP_GET, []() {
    int m = constrain(server.arg("m").toInt(), 0, 3);
    audioEngine.setEqMode(m);
    kvStore.putInt("eqMode", m);
    static const char* EQL[4] = {"EQ: FLAT", "EQ: VOCAL", "EQ: RETRO", "EQ: BASS"};
    controller.showTransientOsd(EQL[m], clockPort.nowMs(), 1800);
    if (!controller.snapshot().screenOff) compositor.renderOsd(controller.snapshot().osd);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/lamp", HTTP_GET, []() {
    int m = constrain(server.arg("m").toInt(), 0, 3);
    applyLampMode(m);
    static const char* LL[4] = {"LAMP: OFF", "LAMP: WARM", "LAMP: PINK", "LAMP: WHITE"};
    controller.showTransientOsd(LL[m], clockPort.nowMs(), 1600);
    if (!controller.snapshot().screenOff) compositor.renderOsd(controller.snapshot().osd);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/todos", HTTP_GET, []() {
    std::string body;
    if (!storagePort.readFile("/todos.json", body) || body.empty()) body = "[]";
    server.send(200, "application/json", body.c_str());
  });

  server.on("/api/todos", HTTP_POST, []() {
    String body = server.arg("plain");
    if (body.length() == 0) body = "[]";
    storagePort.writeFile("/todos.json", body.c_str());
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/queue", HTTP_GET, []() {
    AudioStatus au = audioEngine.status();
    int idx = -1;
    std::string itemsJson = "[]";
    if (queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      idx = playQueue.currentIndex();
      itemsJson = playQueue.itemsToJson();
      xSemaphoreGive(queueMutex);
    }
    String j = "{";
    j += "\"idx\":" + String(idx) + ",";
    j += "\"pfReady\":" + String(au.prefetchReady ? "true" : "false") + ",";
    j += "\"pfBusy\":" + String(au.prefetching ? "true" : "false") + ",";
    j += "\"pfTitle\":\"" + String(PlayQueue::escJson(au.prefetchTitle).c_str()) + "\",";
    j += "\"items\":" + String(itemsJson.c_str()) + "}";
    server.send(200, "application/json", j);
  });

  server.on("/api/queue/add", HTTP_POST, []() {
    String k = server.arg("k"), r = server.arg("r"), t = server.arg("t");
    bool autoPlay = (server.arg("play") == "1");
    QueueItem toPlay;
    bool shouldPlay = false;
    bool ok = false;
    if (r.length() > 0 && queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      ok = playQueue.add(PlayQueue::kindFromStr(k.c_str()), r.c_str(), t.c_str());
      if (ok && autoPlay) {
        shouldPlay = playQueue.selectIndex((int)playQueue.size() - 1, toPlay);
      }
      xSemaphoreGive(queueMutex);
    }
    if (shouldPlay) playQueueItem(toPlay);
    server.send(ok ? 200 : 400, "text/plain", ok ? "OK" : "FULL");
  });

  server.on("/api/queue/batch", HTTP_POST, []() {
    String body = server.arg("plain");
    bool autoPlay = (server.arg("play") == "1");
    int added = 0;
    QueueItem firstNew;
    bool shouldPlay = false;
    if (body.length() > 0 && queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      int startIdx = (int)playQueue.size();
      int pos = 0;
      while (pos < (int)body.length()) {
        int nl = body.indexOf('\n', pos);
        if (nl < 0) nl = body.length();
        String line = body.substring(pos, nl);
        line.trim();
        int t1 = line.indexOf('\t');
        int t2 = (t1 >= 0) ? line.indexOf('\t', t1 + 1) : -1;
        if (t1 > 0 && t2 > t1) {
          String ks = line.substring(0, t1);
          String ref = line.substring(t1 + 1, t2);
          String tit = line.substring(t2 + 1);
          if (playQueue.add(PlayQueue::kindFromStr(ks.c_str()), ref.c_str(), tit.c_str())) added++;
        }
        pos = nl + 1;
      }
      if (added > 0 && autoPlay && !audioEngine.status().playing) {
        shouldPlay = playQueue.selectIndex(startIdx, firstNew);
      }
      xSemaphoreGive(queueMutex);
    }
    if (shouldPlay) playQueueItem(firstNew);
    server.send(200, "text/plain", String(added));
  });

  server.on("/api/queue/act", HTTP_GET, []() {
    String a = server.arg("a");
    int idx = server.arg("i").toInt();
    if (a == "play" && queueMutex) {
      QueueItem it;
      bool ok = false;
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      ok = playQueue.selectIndex(idx, it);
      xSemaphoreGive(queueMutex);
      if (ok) playQueueItem(it);
    } else if (a == "del" && queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      playQueue.removeAt(idx);
      xSemaphoreGive(queueMutex);
      audioEngine.clearPrefetch();
    } else if (a == "clear" && queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      playQueue.clear();
      xSemaphoreGive(queueMutex);
      audioEngine.clearPrefetch();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/pomo", HTTP_GET, []() {
    String a = server.arg("a");
    if (a == "toggle")     dispatchEvent(TvEvent{TvEventType::PomoToggle});
    else if (a == "reset") dispatchEvent(TvEvent{TvEventType::PomoReset});
    else if (a == "25")    dispatchEvent(TvEvent{TvEventType::PomoPreset, 25, false});
    else if (a == "50")    dispatchEvent(TvEvent{TvEventType::PomoPreset, 50, false});
    else if (a == "5")     dispatchEvent(TvEvent{TvEventType::PomoPreset, 5, true});
    else if (a == "set") {
      int m = server.hasArg("m") ? server.arg("m").toInt() : 25;
      bool brk = server.hasArg("b") && server.arg("b").toInt() == 1;
      dispatchEvent(TvEvent{TvEventType::PomoPreset, m, brk});
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/tv", HTTP_GET, []() {
    if (server.hasArg("ch")) {
      TvEvent ev; ev.type = TvEventType::WebSetChannel; ev.value = server.arg("ch").toInt();
      dispatchEvent(ev);
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/display", HTTP_GET, []() {
    if (server.hasArg("bri"))   dispatchEvent(TvEvent{TvEventType::WebSetBrightness, server.arg("bri").toInt()});
    if (server.hasArg("night")) dispatchEvent(TvEvent{TvEventType::WebSetNightMode,  server.arg("night").toInt()});
    if (server.hasArg("off"))   dispatchEvent(TvEvent{TvEventType::WebSetScreenOff,  server.arg("off").toInt()});
    if (server.hasArg("knob"))  dispatchEvent(TvEvent{TvEventType::WebSetKnobMode,   server.arg("knob").toInt()});
    if (server.hasArg("slide")) dispatchEvent(TvEvent{TvEventType::WebSetSlideSec,   server.arg("slide").toInt()});
    if (server.hasArg("trans")) dispatchEvent(TvEvent{TvEventType::WebSetTransStyle, server.arg("trans").toInt()});
    if (server.hasArg("reinit")) {
      tftSurface.init();
      dispatchEvent(TvEvent{TvEventType::ForceRedraw});
    }
    applyBacklightNow();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/weather", HTTP_GET, []() {
    if (server.hasArg("city")) kvStore.putString("wCity", server.arg("city").c_str());
    if (server.hasArg("lat"))  kvStore.putString("wLat",  server.arg("lat").c_str());
    if (server.hasArg("lon"))  kvStore.putString("wLon",  server.arg("lon").c_str());
    weatherFetchReq = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/rename", HTTP_GET, []() {
    String f = server.arg("f"), t = server.arg("t");
    if (f.length() > 0 && t.length() > 0) mediaLib.renameTrack(f.c_str(), t.c_str());
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/del", HTTP_GET, []() {
    String p = server.arg("p");
    AudioStatus st = audioEngine.status();
    if (st.playing && p == String("/music/") + st.track.c_str()) {
      audioEngine.stop();
      delay(80);
    }
    if (mediaLib.remove(p.c_str())) dispatchEvent(TvEvent{TvEventType::ForceRedraw});
    server.send(200, "text/plain", "OK");
  });

  server.on("/file", HTTP_GET, []() {
    String p = server.arg("p");
    fs::FS* fs = storagePort.rawFs();
    if (!fs || !fs->exists(p)) { server.send(404, "text/plain", "Not Found"); return; }
    File f = fs->open(p, "r");
    server.streamFile(f, p.endsWith(".jpg") ? "image/jpeg" : "application/octet-stream");
    f.close();
  });

  server.on("/api/upload", HTTP_POST,
    []() { server.send(200, "text/plain", "OK"); },
    []() {
      HTTPUpload& up = server.upload();
      fs::FS* fs = storagePort.rawFs();
      if (!fs) return;
      if (up.status == UPLOAD_FILE_START) {
        String dir = server.arg("dir");
        if (dir == "/todo") {
          uploadMusicFile = "";
          uploadMusicTitle = "";
          uploadFile = fs->open("/todo_card.jpg", "w");
        } else {
          if (dir != "/music" && dir != "/photos") dir = "/music";
          uploadMusicFile  = (dir == "/music") ? up.filename : "";
          uploadMusicTitle = server.arg("title");
          uploadFile = fs->open(dir + "/" + up.filename, "w");
        }
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (uploadFile) uploadFile.write(up.buf, up.currentSize);
      } else if (up.status == UPLOAD_FILE_END) {
        if (uploadFile) uploadFile.close();
        if (server.arg("dir") != "/todo") {
          if (uploadMusicFile.length() > 0 && uploadMusicTitle.length() > 0) {
            mediaLib.renameTrack(uploadMusicFile.c_str(), uploadMusicTitle.c_str());
          } else {
            mediaLib.refresh();
          }
        }
        dispatchEvent(TvEvent{TvEventType::ForceRedraw});
      }
    }
  );

  server.on("/api/love", HTTP_GET, []() {
    kvStore.putString("loveNote", server.arg("n").c_str());
    TvEvent ev; ev.type = TvEventType::WebSetLoveDate; ev.text = server.arg("d").c_str();
    dispatchEvent(ev);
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
      out += "{\"ssid\":\"" + String(MediaLibrary::jsonEscape(s.c_str()).c_str()) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
             ",\"lock\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true") + "}";
    }
    WiFi.scanDelete();
    out += "]";
    server.send(200, "application/json", out);
  });

  server.on("/api/wifi", HTTP_GET, []() {
    kvStore.putString("ssid", server.arg("s").c_str());
    kvStore.putString("pass", server.arg("p").c_str());
    server.send(200, "text/plain", "OK");
    delay(400);
    ESP.restart();
  });

  server.on("/api/ota/check", HTTP_GET, []() {
    String url = server.arg("url");
    if (url.length() > 0) kvStore.putString("otaUrl", url.c_str());
    else url = kvStore.getString("otaUrl", DEFAULT_OTA_URL).c_str();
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
      ",\"binUrl\":\"" + bUrl + "\",\"notes\":\"" + String(MediaLibrary::jsonEscape(notes.c_str()).c_str()) + "\"}");
  });

  server.on("/api/ota/cloud", HTTP_POST, []() {
    String binUrl = server.arg("url");
    if (binUrl.length() < 8) { server.send(400, "text/plain", "NO_URL"); return; }
    pendingCloudOtaUrl = binUrl;
    audioEngine.stop();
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
      if (up.status == UPLOAD_FILE_START) { audioEngine.stop(); Update.begin(UPDATE_SIZE_UNKNOWN); }
      else if (up.status == UPLOAD_FILE_WRITE) Update.write(up.buf, up.currentSize);
      else if (up.status == UPLOAD_FILE_END) Update.end(true);
    }
  );
}

// -------------------- 主渲染与事件循环 --------------------
static void sleepMsCb(uint32_t ms) { delay(ms); }

void tvLoopTick() {
  static uint32_t lastBlkMs   = 0;
  static uint32_t lastClockMs = 0;
  static uint32_t lastVisMs   = 0;
  static uint32_t lastAnimMs  = 0;

  uint32_t now = clockPort.nowMs();

  if (now - lastBlkMs > 5000) {
    lastBlkMs = now;
    applyBacklightNow();
  }

  // 1) 轮询 EC11 + K0 硬件输入，转为类型化事件派发给 TvController
  std::vector<TvEvent> events;
  inputAdapter.poll(controller.snapshot().knobMode, now, events);
  for (const auto& ev : events) dispatchEvent(ev);

  // 2) 状态机定时推进 (NVS 防抖写入 / 进度条节流 / OSD 过期 / 相册轮播)
  auto tick = controller.tick(now, kvStore);
  AudioStatus au = audioEngine.status();
  bool playingNow = (au.playing && !au.paused);
  controller.updateRuntime(WiFi.status() == WL_CONNECTED, playingNow, au.level, clockPort);

  // 智能后台预缓冲：当前歌稳播 4 秒后，静默把队列下一首云端歌提前拉进 PSRAM / Flash
  static uint32_t lastPfCheckMs = 0;
  if (playingNow && au.playStartMs > 0 && (now - au.playStartMs >= 4000) && (now - lastPfCheckMs >= 1200)) {
    lastPfCheckMs = now;
    QueueItem nextIt;
    bool hasNext = false;
    if (queueMutex) {
      xSemaphoreTake(queueMutex, portMAX_DELAY);
      hasNext = playQueue.peekNextForPrefetch(controller.snapshot().playMode, nextIt);
      xSemaphoreGive(queueMutex);
    }
    if (hasNext && nextIt.kind == QueueKind::Cloud) {
      audioEngine.requestPrefetch(nextIt.ref, nextIt.title);
    }
  }

  const TvSnapshot& snap = controller.snapshot();
  if (snap.screenOff) return;

  if (tick.osdBarDraw) {
    compositor.renderOsd(snap.osd);
  }
  if (tick.pomoFinishedChime) {
    audioEngine.beep();
    compositor.renderOsd(snap.osd);
  }
  if (tick.osdExpired) {
    compositor.resetOsdCache();
    if      (snap.channel == 2) compositor.renderClockChannel(snap, false, true);
    else if (snap.channel == 3) compositor.restoreCafeBottom();
    else if (snap.channel == 5) compositor.restorePomoBottom(snap);
  }

  auto drawJpeg = [](const std::string& p) -> bool {
    return tftSurface.drawJpeg(storagePort.rawFs(), p.c_str());
  };

  // 3) 整页渲染或局部刷新 (切台后不再弹冗余 CH 0X 遮挡底部，频谱/黑胶 0 延迟立刻动起来！)
  bool needTrans = false;
  if (controller.consumeDirty(needTrans)) {
    if (needTrans) compositor.renderTransition(snap.transStyle, esp_random(), sleepMsCb);
    compositor.renderChannel(snap, mediaLib.photoPathAt(snap.photoIdx), drawJpeg);
    if (snap.channel == 0) controller.markSlideShown(now);
    if (snap.channel == 2) lastClockMs = now;
    if (snap.channel == 3) lastAnimMs  = now;
  } else if (tick.slideAdvance) {
    compositor.renderChannel(snap, mediaLib.photoPathAt(snap.photoIdx), drawJpeg);
  } else if (snap.channel == 2) {
    if (now - lastClockMs > 1000) {
      compositor.renderClockChannel(snap, false, false);
      lastClockMs = now;
    } else if (playingNow && !snap.osd.active && now - lastVisMs > 85) {
      compositor.renderVisualizer(true, au.level, esp_random());
      lastVisMs = now;
    }
  } else if (snap.channel == 3 && !snap.osd.active && now - lastAnimMs > 140) {
    compositor.renderCafeChannel(snap, false);
    lastAnimMs = now;
  } else if (snap.channel == 5 && tick.pomoTick && !snap.osd.active) {
    compositor.renderPomodoroChannel(snap, false);
  }
}

void setup() {
  Serial0.begin(115200);
  applyLampMode(0); // 开机默认关闭 GPIO48 RGB 彩灯，告别随机刺眼白光
  delay(350);

  kvStore.begin("lovetv");
  controller.hydrate(kvStore);

  storagePort.begin();
  mediaLib.refresh();
  queueMutex = xSemaphoreCreateMutex();
  playQueue.load();

  tftSurface.init();
  inputAdapter.begin();
  applyBacklightNow();
  compositor.renderBootSplash(FW_VER);

  audioEngine.setEqMode(kvStore.getInt("eqMode", 1));
  audioEngine.begin(storagePort.rawFs(), controller.snapshot().volPercent,
    [](const std::string& curTrack) {
      playQueueStep(1, true, curTrack);
    });

  savedSsid = kvStore.getString("ssid", "");
  savedPass = kvStore.getString("pass", "");
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  bool connected = false;
  if (!savedSsid.empty()) {
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_15dBm);
    WiFi.begin(savedSsid.c_str(), savedPass.c_str());
    for (int i = 0; i < 28 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    connected = (WiFi.status() == WL_CONNECTED);
  }

  if (connected) {
    MDNS.begin("lovetv");
    configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
    fetchWeather();
    wifiServicesReady = true;
  } else {
    WiFi.mode(WIFI_AP_STA);
    WiFi.setTxPower(WIFI_POWER_15dBm);
    WiFi.softAP("LoveTV-Setup");
    apFallbackActive = true;
    lastWifiRetryMs = millis();
  }

  setupWebRoutes();
  server.begin();
}

void loop() {
  server.handleClient();
  tvLoopTick();

  // Wi-Fi 后台自愈：路由器重启/慢启动后自动重连，连上自动关闭热点并恢复 mDNS / 时间 / 天气
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiServicesReady) {
      if (apFallbackActive) {
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        apFallbackActive = false;
      }
      MDNS.end();
      MDNS.begin("lovetv");
      configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
      fetchWeather();
      wifiServicesReady = true;
    }
  } else {
    wifiServicesReady = false;
    if (!savedSsid.empty() && WiFi.softAPgetStationNum() == 0 && (millis() - lastWifiRetryMs > 30000UL)) {
      lastWifiRetryMs = millis();
      WiFi.begin(savedSsid.c_str(), savedPass.c_str());
    }
  }

  if (weatherFetchReq || (WiFi.status() == WL_CONNECTED && millis() - lastWeatherMs > 1800000UL)) {
    weatherFetchReq = false;
    fetchWeather();
  }

  if (pendingCloudOtaUrl.length() > 0) {
    String url = pendingCloudOtaUrl;
    pendingCloudOtaUrl = "";
    delay(300);

    dispatchEvent(TvEvent{TvEventType::WebSetScreenOff, 0});
    compositor.renderOtaBegin();
    httpUpdate.onProgress([](int cur, int total) {
      if (total > 0) compositor.renderOtaProgress((cur * 100) / total);
    });

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(30);
    httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (httpUpdate.update(client, url) == HTTP_UPDATE_FAILED) {
      compositor.renderOtaFailed();
      delay(2200);
      dispatchEvent(TvEvent{TvEventType::ForceRedraw});
    }
  }
  delay(2);
}
