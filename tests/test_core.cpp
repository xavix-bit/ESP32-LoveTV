#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "../firmware/love_mini_tv_web/platform_ports.h"
#include "../firmware/love_mini_tv_web/tv_controller.h"
#include "../firmware/love_mini_tv_web/media_library.h"
#include "../firmware/love_mini_tv_web/play_queue.h"
#include "../firmware/love_mini_tv_web/display_driver.h"
#include "../firmware/love_mini_tv_web/screen_compositor.h"

// -------------------- Host In-Memory Test Adapters --------------------

class MemKvStore : public KvStore {
public:
  int getInt(const char* k, int d) override { return ints.count(k) ? ints[k] : d; }
  void putInt(const char* k, int v) override { ints[k] = v; writeCount++; }
  bool getBool(const char* k, bool d) override { return bools.count(k) ? bools[k] : d; }
  void putBool(const char* k, bool v) override { bools[k] = v; writeCount++; }
  std::string getString(const char* k, const char* d) override { return strs.count(k) ? strs[k] : d; }
  void putString(const char* k, const std::string& v) override { strs[k] = v; writeCount++; }
  std::map<std::string, int> ints;
  std::map<std::string, bool> bools;
  std::map<std::string, std::string> strs;
  int writeCount = 0;
};

class FakeClock : public ClockPort {
public:
  uint32_t nowMs() const override { return ms; }
  bool localTime(LocalTime& out) const override { out = lt; return lt.valid; }
  int64_t epochSec() const override { return epoch; }
  uint32_t ms = 1000;
  LocalTime lt{2026, 12, 5, 1, 30, 0, 6, true};
  int64_t epoch = 1796400000LL;
};

class MemStorage : public StoragePort {
public:
  bool listDir(const char* dirPath, std::vector<DirEntry>& out) override {
    std::string prefix = std::string(dirPath) + "/";
    for (const auto& kv : files) {
      if (kv.first.rfind(prefix, 0) == 0) {
        out.push_back({kv.first.substr(prefix.size()), kv.second.size(), false});
      }
    }
    return true;
  }
  bool readFile(const char* p, std::string& out) override {
    auto it = files.find(p);
    if (it == files.end()) return false;
    out = it->second;
    return true;
  }
  bool writeFile(const char* p, const std::string& c) override { files[p] = c; return true; }
  bool remove(const char* p) override { return files.erase(p) > 0; }
  bool exists(const char* p) override { return files.count(p) > 0; }
  size_t totalBytes() const override { return 9 * 1024 * 1024; }
  size_t usedBytes()  const override {
    size_t sum = 0;
    for (const auto& kv : files) sum += kv.second.size();
    return sum;
  }
  std::map<std::string, std::string> files;
};

class MemSurface : public DisplaySurface {
public:
  int width()  const override { return TFT_W; }
  int height() const override { return TFT_H; }

  void fillRect(int x, int y, int w, int h, uint16_t color) override {
    if (x >= TFT_W || y >= TFT_H || w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > TFT_W) w = TFT_W - x;
    if (y + h > TFT_H) h = TFT_H - y;
    if (w <= 0 || h <= 0) return;
    for (int r = y; r < y + h; r++) {
      for (int c = x; c < x + w; c++) {
        assert(r >= 0 && r < TFT_H && c >= 0 && c < TFT_W);
        fb[r * TFT_W + c] = color;
      }
    }
    rectOps++;
  }

  void blitRgb565(int x, int y, int w, int h, const uint16_t* px) override {
    assert(px != nullptr);
    assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= TFT_W && y + h <= TFT_H);
    for (int r = 0; r < h; r++) {
      for (int c = 0; c < w; c++) {
        fb[(y + r) * TFT_W + (x + c)] = px[r * w + c];
      }
    }
    blitOps++;
  }

  uint16_t fb[TFT_W * TFT_H] = {0};
  int rectOps = 0;
  int blitOps = 0;
};

// -------------------- Unit Tests --------------------

static void testTvController() {
  MemKvStore kv;
  FakeClock clk;
  TvController ctrl;
  ctrl.hydrate(kv);

  assert(ctrl.snapshot().channel == 0);
  assert(ctrl.snapshot().knobMode == 0);
  assert(ctrl.snapshot().volPercent == 45);
  assert(ctrl.snapshot().brightness == 85);

  // Switch to channel 2, then click knob -> must NOT jump back to album (regression a92c134)
  TvEvent ch2{TvEventType::WebSetChannel, 2};
  ctrl.dispatch(ch2, 1000);
  assert(ctrl.snapshot().channel == 2);

  TvEvent click{TvEventType::KnobClick};
  auto act = ctrl.dispatch(click, 1200);
  assert(ctrl.snapshot().knobMode == 1);
  assert(ctrl.snapshot().channel == 2); // stays on CH 2!
  assert(act.osdChanged && ctrl.snapshot().osd.label == "MODE: PIC");
  assert(kv.writeCount == 0); // debounced!

  // Debounced NVS write flushes after >1200ms
  ctrl.tick(2500, kv);
  assert(kv.getInt("knobMode", -1) == 1);

  // Night mode clamp (35% -> PWM ~31) + manual brightness override persisted across reboot
  ctrl.dispatch(TvEvent{TvEventType::WebSetNightMode, 1}, 2600);
  int nightPwm = ctrl.computeBacklightPwm(clk); // 01:30 AM -> clamped to 35%
  assert(nightPwm > 20 && nightPwm < 45);
  ctrl.dispatch(TvEvent{TvEventType::WebSetBrightness, 90}, 2700);
  int overridePwm = ctrl.computeBacklightPwm(clk);
  assert(overridePwm > 180);
  ctrl.tick(3800, kv);
  assert(kv.getBool("nightOvr", false) == true);

  // OSD expiry
  auto tr = ctrl.tick(6000, kv);
  assert(tr.osdExpired);
  assert(!ctrl.snapshot().osd.active);

  // Pomodoro countdown & completion chime
  ctrl.dispatch(TvEvent{TvEventType::PomoPreset, 1, false}, 7000);
  assert(ctrl.snapshot().channel == 5 && ctrl.snapshot().pomoRemainSec == 60);
  ctrl.dispatch(TvEvent{TvEventType::PomoToggle}, 7100);
  assert(ctrl.snapshot().pomoRunning);
  auto pt = ctrl.tick(8200, kv);
  assert(pt.pomoTick && ctrl.snapshot().pomoRemainSec == 59);

  std::cout << "[PASS] testTvController\n";
}

static void testMediaLibrary() {
  MemStorage st;
  st.files["/music/a.mp3"] = "1234";
  st.files["/music/b.mp3"] = "5678";
  st.files["/photos/p1.jpg"] = "jpg1";
  st.files["/photos/p2.jpg"] = "jpg2";

  MediaLibrary lib(st);
  lib.refresh();
  assert(lib.trackCount() == 2);
  assert(lib.photoCount() == 2);
  assert(lib.photoPathAt(0) == "/photos/p1.jpg");
  assert(lib.photoPathAt(-1) == "/photos/p2.jpg");
  assert(lib.nextTrack("a.mp3", "seq", 1, 0) == "b.mp3");
  assert(lib.nextTrack("a.mp3", "one", 0, 0) == "a.mp3");

  lib.renameTrack("a.mp3", "周杰伦 - 晴天");
  assert(lib.titleOf("a.mp3") == "周杰伦 - 晴天");
  assert(lib.musicJson().find("晴天") != std::string::npos);

  assert(lib.remove("/photos/p1.jpg"));
  assert(lib.photoCount() == 1);

  std::cout << "[PASS] testMediaLibrary\n";
}

static void testDisplayAndCompositor() {
  MemSurface surf;
  ScreenCompositor comp(surf);
  FakeClock clk;
  TvSnapshot snap;
  snap.wifiConnected = true;
  snap.weatherTemp = 23.0f;
  snap.weatherCode = 0;
  snap.epochSec = clk.epochSec();
  clk.localTime(snap.time);

  // Negative/off-screen clipping safety (regression 7c0fe33)
  surf.fillRect(-50, -50, 20, 20, C_ROSE);
  surf.fillRect(310, 230, 50, 50, C_PINK);

  // All 5 transitions + all 4 channels + OSD + OTA overlays must stay strictly in-bounds
  for (int t = 0; t < 5; t++) {
    comp.renderTransition(t, (uint32_t)t);
  }
  for (int ch = 0; ch < 6; ch++) {
    snap.channel = ch;
    comp.renderChannel(snap, "", nullptr);
  }
  snap.osd = {true, "MODE: SONG", -1, 5000};
  comp.renderOsd(snap.osd);
  snap.osd = {true, "VOL  72%", 72, 5000};
  comp.renderOsd(snap.osd);
  comp.renderOtaBegin();
  comp.renderOtaProgress(51);
  comp.renderOtaProgress(100);

  assert(surf.rectOps > 100);
  assert(surf.blitOps > 20);
  std::cout << "[PASS] testDisplayAndCompositor\n";
}

static void testPlayQueue() {
  MemStorage st;
  PlayQueue q(st);
  assert(q.empty());
  assert(q.add(QueueKind::Local, "a.mp3", "晴天"));
  assert(q.add(QueueKind::Cloud, "https://example.com/b.mp3", "七里香"));
  assert(q.add(QueueKind::Radio, "https://example.com/live", "Lo-Fi 电台"));
  assert(q.size() == 3);

  // Persistence round-trip
  PlayQueue q2(st);
  q2.load();
  assert(q2.size() == 3);
  QueueItem cur;
  assert(q2.selectIndex(0, cur) && cur.kind == QueueKind::Local && cur.title == "晴天");

  // Peek next for prefetch (seq -> cloud track at index 1)
  QueueItem next;
  assert(q2.peekNextForPrefetch("seq", next) && next.kind == QueueKind::Cloud && next.ref == "https://example.com/b.mp3");
  assert(!q2.peekNextForPrefetch("one", next));
  assert(!q2.peekNextForPrefetch("once", next));

  // Advance seq
  assert(q2.advance("seq", 1, 0, true, cur) && cur.kind == QueueKind::Cloud);
  assert(q2.currentIndex() == 1);

  // Remove item before current shifts currentIndex cleanly
  assert(q2.removeAt(0));
  assert(q2.currentIndex() == 0);
  assert(q2.size() == 2);
  assert(q2.itemsToJson().find("Lo-Fi") != std::string::npos);

  q2.clear();
  assert(q2.empty() && q2.currentIndex() == -1);
  std::cout << "[PASS] testPlayQueue\n";
}

int main() {
  testTvController();
  testMediaLibrary();
  testPlayQueue();
  testDisplayAndCompositor();
  std::cout << "ALL HOST ARCHITECTURE TESTS PASSED!\n";
  return 0;
}
