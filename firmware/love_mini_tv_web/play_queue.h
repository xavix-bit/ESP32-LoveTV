#pragma once
#include "platform_ports.h"
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

// ============================================================================
// PlayQueue (Pure C++17 Deep Module)
// Unified playback queue mixing Local MP3/WAV, Cloud MP3 URLs, and Live Radio.
// Persists cleanly to /queue.txt and supports seq / one / rand / once modes.
// ============================================================================

enum class QueueKind : uint8_t {
  Local = 0,
  Cloud = 1,
  Radio = 2
};

struct QueueItem {
  QueueKind kind = QueueKind::Local;
  std::string ref;   // Local filename (e.g. "01.mp3") or http(s) URL
  std::string title; // Display title
};

class PlayQueue {
public:
  static constexpr size_t MAX_ITEMS = 30;
  static constexpr const char* QUEUE_PATH = "/queue.txt";

  explicit PlayQueue(StoragePort& storage) : storage_(storage) {}

  void load() {
    items_.clear();
    curIdx_ = -1;
    std::string raw;
    if (!storage_.readFile(QUEUE_PATH, raw) || raw.empty()) return;
    std::istringstream iss(raw);
    std::string line;
    while (std::getline(iss, line)) {
      while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
      size_t t1 = line.find('\t');
      if (t1 == std::string::npos) continue;
      size_t t2 = line.find('\t', t1 + 1);
      if (t2 == std::string::npos) continue;
      std::string ks = line.substr(0, t1);
      std::string ref = line.substr(t1 + 1, t2 - t1 - 1);
      std::string title = line.substr(t2 + 1);
      if (ref.empty()) continue;
      QueueItem it;
      it.kind = kindFromStr(ks);
      it.ref = ref;
      it.title = title.empty() ? ref : title;
      if (items_.size() < MAX_ITEMS) items_.push_back(it);
    }
  }

  void save() const {
    std::string out;
    for (const auto& it : items_) {
      out += kindToStr(it.kind);
      out += '\t';
      out += sanitizeField(it.ref);
      out += '\t';
      out += sanitizeField(it.title);
      out += '\n';
    }
    storage_.writeFile(QUEUE_PATH, out);
  }

  bool empty() const { return items_.empty(); }
  size_t size() const { return items_.size(); }
  int currentIndex() const { return curIdx_; }
  const std::vector<QueueItem>& items() const { return items_; }

  bool add(QueueKind kind, const std::string& ref, const std::string& title) {
    if (ref.empty() || items_.size() >= MAX_ITEMS) return false;
    QueueItem it;
    it.kind = kind;
    it.ref = sanitizeField(ref);
    it.title = sanitizeField(title.empty() ? ref : title);
    items_.push_back(it);
    save();
    return true;
  }

  bool removeAt(int idx) {
    if (idx < 0 || (size_t)idx >= items_.size()) return false;
    items_.erase(items_.begin() + idx);
    if (items_.empty()) {
      curIdx_ = -1;
    } else if (curIdx_ == idx) {
      if (curIdx_ >= (int)items_.size()) curIdx_ = (int)items_.size() - 1;
    } else if (curIdx_ > idx) {
      curIdx_--;
    }
    save();
    return true;
  }

  void clear() {
    items_.clear();
    curIdx_ = -1;
    save();
  }

  bool selectIndex(int idx, QueueItem& out) {
    if (idx < 0 || (size_t)idx >= items_.size()) return false;
    curIdx_ = idx;
    out = items_[curIdx_];
    return true;
  }

  bool current(QueueItem& out) const {
    if (curIdx_ < 0 || (size_t)curIdx_ >= items_.size()) return false;
    out = items_[curIdx_];
    return true;
  }

  // Compute next index without mutating state (for background prefetch)
  // naturalEnd=true respects "one" (repeat current) and "once" (stop).
  int computeNextIndex(const std::string& playMode, int dir, uint32_t randSeed, bool naturalEnd) const {
    if (items_.empty()) return -1;
    int n = (int)items_.size();
    if (curIdx_ < 0 || curIdx_ >= n) return 0;

    if (naturalEnd) {
      if (playMode == "once") return -1;
      if (playMode == "one")  return curIdx_;
    }

    if (playMode == "rand" && n > 1) {
      int pick = (int)(randSeed % (uint32_t)n);
      if (pick == curIdx_) pick = (pick + 1) % n;
      return pick;
    }

    int step = (dir < 0) ? -1 : 1;
    return (curIdx_ + step + n) % n;
  }

  // Peek the next track for prefetch (for rand mode, uses deterministic next index so
  // prefetch and actual advance agree on the exact same song!)
  bool peekNextForPrefetch(const std::string& playMode, QueueItem& out) const {
    if (items_.empty() || curIdx_ < 0) return false;
    int nextIdx = (playMode == "rand" && items_.size() > 1)
      ? ((curIdx_ + 1) % (int)items_.size())
      : computeNextIndex(playMode, 1, 0, true);
    if (nextIdx < 0 || (size_t)nextIdx >= items_.size()) return false;
    if (nextIdx == curIdx_ && playMode == "one") return false; // already in memory
    out = items_[nextIdx];
    return true;
  }

  bool advance(const std::string& playMode, int dir, uint32_t randSeed, bool naturalEnd, QueueItem& out) {
    int nextIdx = computeNextIndex(playMode, dir, randSeed, naturalEnd);
    if (nextIdx < 0 || (size_t)nextIdx >= items_.size()) return false;
    curIdx_ = nextIdx;
    out = items_[curIdx_];
    return true;
  }

  static const char* kindToStr(QueueKind k) {
    if (k == QueueKind::Cloud) return "cloud";
    if (k == QueueKind::Radio) return "radio";
    return "local";
  }

  static QueueKind kindFromStr(const std::string& s) {
    if (s == "cloud") return QueueKind::Cloud;
    if (s == "radio") return QueueKind::Radio;
    return QueueKind::Local;
  }

  std::string itemsToJson() const {
    std::string j = "[";
    for (size_t i = 0; i < items_.size(); i++) {
      if (i > 0) j += ',';
      j += "{\"k\":\"";
      j += kindToStr(items_[i].kind);
      j += "\",\"r\":\"";
      j += escJson(items_[i].ref);
      j += "\",\"t\":\"";
      j += escJson(items_[i].title);
      j += "\"}";
    }
    j += ']';
    return j;
  }

  static std::string escJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
      if (c == '\\') out += "\\\\";
      else if (c == '"') out += "\\\"";
      else if ((unsigned char)c < 0x20) out += ' ';
      else out += c;
    }
    return out;
  }

private:
  static std::string sanitizeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
      if (c == '\t' || c == '\r' || c == '\n') out += ' ';
      else out += c;
    }
    return out;
  }

  StoragePort& storage_;
  std::vector<QueueItem> items_;
  int curIdx_ = -1;
};
