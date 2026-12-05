#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <vector>

// ============================================================================
// Platform Ports & Core Value Types (Zero Arduino / ESP32 SDK dependencies)
// Shared by ESP32 hardware adapters and native host unit-test adapters.
// ============================================================================

struct LocalTime {
  int year  = 0;
  int month = 0;
  int day   = 0;
  int hour  = 0;
  int min   = 0;
  int sec   = 0;
  int wday  = 0; // 0=SUN .. 6=SAT
  bool valid = false;
};

struct DirEntry {
  std::string name;
  size_t sizeBytes = 0;
  bool isDir = false;
};

// Port 1: DisplaySurface (ST7789 SPI on ESP32, RGB565 framebuffer on host)
class DisplaySurface {
public:
  virtual ~DisplaySurface() = default;
  virtual int width() const = 0;
  virtual int height() const = 0;
  virtual void fillRect(int x, int y, int w, int h, uint16_t color) = 0;
  virtual void blitRgb565(int x, int y, int w, int h, const uint16_t* pixelsSwapped) = 0;
  virtual void yieldNow() {}
};

// Port 2: KvStore (Preferences/NVS on ESP32, std::map on host)
class KvStore {
public:
  virtual ~KvStore() = default;
  virtual int  getInt(const char* key, int defVal) = 0;
  virtual void putInt(const char* key, int val) = 0;
  virtual bool getBool(const char* key, bool defVal) = 0;
  virtual void putBool(const char* key, bool val) = 0;
  virtual std::string getString(const char* key, const char* defVal) = 0;
  virtual void putString(const char* key, const std::string& val) = 0;
};

// Port 3: ClockPort (millis/NTP on ESP32, controllable fake clock on host)
class ClockPort {
public:
  virtual ~ClockPort() = default;
  virtual uint32_t nowMs() const = 0;
  virtual bool localTime(LocalTime& out) const = 0;
  virtual int64_t epochSec() const = 0;
};

// Port 4: StoragePort (FFat/LittleFS on ESP32, in-memory FS on host)
class StoragePort {
public:
  virtual ~StoragePort() = default;
  virtual bool listDir(const char* dirPath, std::vector<DirEntry>& out) = 0;
  virtual bool readFile(const char* path, std::string& out) = 0;
  virtual bool writeFile(const char* path, const std::string& content) = 0;
  virtual bool remove(const char* path) = 0;
  virtual bool exists(const char* path) = 0;
  virtual size_t totalBytes() const = 0;
  virtual size_t usedBytes() const = 0;
};

// -------------------- Domain Value Types --------------------

enum class TvEventType : uint8_t {
  KnobRotate,       // delta = raw detent steps, held = EC11 push held
  KnobClick,        // single click -> cycle knobMode
  KnobDoubleClick,  // double click -> cycle loop (in SONG) or next photo (in CH 0)
  K0Click,          // toggle play/pause or start first track
  K0DoubleClick,    // next song
  K0LongPress,      // toggle screenOff
  WebSetChannel,    // value = 0..3
  WebSetKnobMode,   // value = 0..4
  WebSetVolume,     // value = 0..100
  WebSetBrightness, // value = 10..100
  WebSetNightMode,  // value = 0|1
  WebSetScreenOff,  // value = 0|1
  WebSetSlideSec,   // value = 0..300
  WebSetTransStyle, // value = 0..6
  WebSetPlayMode,   // text = seq|one|rand|once
  WebSetLoveDate,   // text = YYYY-MM-DD
  WeatherUpdated,   // temp, code, city
  PomoToggle,       // start/pause pomodoro
  PomoReset,        // reset current session
  PomoPreset,       // value = minutes (25, 50, 5), flag = isBreak
  ForceRedraw
};

struct TvEvent {
  TvEventType type = TvEventType::ForceRedraw;
  int value = 0;
  bool flag = false;
  float fval = 0.0f;
  std::string text;
};

enum class AudioActionType : uint8_t {
  None,
  TogglePlayPause,
  NextTrack,
  PrevTrack,
  SetVolume
};

struct TvAction {
  AudioActionType audio = AudioActionType::None;
  int audioValue = 0;
  bool backlightDirty = false;
  bool osdChanged = false;
  bool knobBadgeChanged = false;
  bool pomoPartialRedraw = false;
};

struct OsdState {
  bool active = false;
  std::string label;
  int barPct = -1; // >=0 progress bar, <0 text pill
  uint32_t untilMs = 0;
};

struct TvSnapshot {
  int channel = 0;         // 0=Photo, 1=Calendar, 2=Clock, 3=Cafe
  int photoIdx = 0;
  int knobMode = 0;        // 0=CH, 1=PIC, 2=VOL, 3=BRI, 4=SONG
  int volPercent = 45;
  int brightness = 85;
  bool nightMode = false;
  bool nightOverride = false;
  bool screenOff = false;
  int slideSec = 10;
  int transStyle = 5;      // 0..4 fixed, 5=random, 6=off
  std::string playMode = "seq";
  std::string loveDate = "2024-05-20";
  float weatherTemp = -99.0f;
  int weatherCode = -1;
  std::string weatherCity = "Shanghai";
  bool wifiConnected = false;
  bool playing = false;
  int audioLevel = 0;
  LocalTime time;
  int64_t epochSec = 0;
  OsdState osd;
  bool pomoRunning = false;
  bool pomoBreak = false;
  int pomoTotalSec = 25 * 60;
  int pomoRemainSec = 25 * 60;
  int pomoCompleted = 0;
};
