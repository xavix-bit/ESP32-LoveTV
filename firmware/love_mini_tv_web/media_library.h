#pragma once
#include "platform_ports.h"
#include <map>
#include <cstdio>
#include <sstream>

// ============================================================================
// MediaLibrary (Deep Module — Candidate 4)
// Indexes /music, /photos, and /music_titles.txt once in RAM over StoragePort.
// Eliminates per-frame /photos walks and N-times /music_titles.txt opens.
// ============================================================================

class MediaLibrary {
public:
  explicit MediaLibrary(StoragePort& storage) : storage_(storage) {}

  static std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
      if (c == '\\') out += "\\\\";
      else if (c == '"') out += "\\\"";
      else if (c == '\n' || c == '\r' || c == '\t') out += ' ';
      else out += c;
    }
    return out;
  }

  void refresh() {
    loadTitleMap();
    totalBytes_ = storage_.totalBytes();
    usedBytes_  = storage_.usedBytes();

    musicFiles_.clear();
    photoFiles_.clear();

    std::vector<DirEntry> entries;
    storage_.listDir("/music", entries);
    musicJson_ = "[";
    bool first = true;
    for (const auto& e : entries) {
      if (e.isDir) continue;
      std::string name = baseName(e.name);
      musicFiles_.push_back(name);
      if (!first) musicJson_ += ",";
      first = false;
      size_t kb = (e.sizeBytes + 1023) / 1024;
      musicJson_ += "{\"name\":\"" + jsonEscape(name) + "\",\"kb\":" + std::to_string(kb) +
                    ",\"title\":\"" + jsonEscape(titleOf(name)) + "\"}";
    }
    musicJson_ += "]";

    entries.clear();
    storage_.listDir("/photos", entries);
    photosJson_ = "[";
    first = true;
    for (const auto& e : entries) {
      if (e.isDir) continue;
      std::string name = baseName(e.name);
      photoFiles_.push_back(name);
      if (!first) photosJson_ += ",";
      first = false;
      size_t kb = (e.sizeBytes + 1023) / 1024;
      photosJson_ += "{\"name\":\"" + jsonEscape(name) + "\",\"kb\":" + std::to_string(kb) + "}";
    }
    photosJson_ += "]";
  }

  std::string photoPathAt(int idx) const {
    if (photoFiles_.empty()) return "";
    int n = (int)photoFiles_.size();
    int target = ((idx % n) + n) % n;
    return "/photos/" + photoFiles_[target];
  }

  size_t trackCount() const { return musicFiles_.size(); }
  size_t photoCount() const { return photoFiles_.size(); }

  std::string firstTrack() const {
    return musicFiles_.empty() ? "" : musicFiles_[0];
  }

  std::string nextTrack(const std::string& current, const std::string& playMode, int dir, uint32_t randVal) const {
    if (musicFiles_.empty()) return "";
    int n = (int)musicFiles_.size();
    int idx = -1;
    for (int i = 0; i < n; i++) {
      if (musicFiles_[i] == current) { idx = i; break; }
    }
    int nextIdx = 0;
    if (playMode == "rand" && n > 1) {
      nextIdx = (int)(randVal % (uint32_t)n);
      if (nextIdx == idx) nextIdx = (idx + 1) % n;
    } else if (playMode == "one" && idx >= 0 && dir == 0) {
      nextIdx = idx;
    } else {
      int step = (dir == 0) ? 1 : dir;
      nextIdx = (idx < 0) ? 0 : (idx + step + n) % n;
    }
    return musicFiles_[nextIdx];
  }

  std::string titleOf(const std::string& fname) const {
    auto it = titles_.find(fname);
    return (it != titles_.end() && !it->second.empty()) ? it->second : fname;
  }

  void renameTrack(const std::string& fname, const std::string& title) {
    if (fname.empty()) return;
    std::string clean;
    for (char c : title) {
      if (c == '\t') clean += ' ';
      else if (c != '\r' && c != '\n') clean += c;
    }
    if (clean.empty()) titles_.erase(fname);
    else titles_[fname] = clean;
    saveTitleMap();
    refresh();
  }

  bool remove(const std::string& path) {
    if (path.rfind("/music/", 0) != 0 && path.rfind("/photos/", 0) != 0) return false;
    bool ok = storage_.remove(path.c_str());
    refresh();
    return ok;
  }

  const std::string& musicJson()  const { return musicJson_; }
  const std::string& photosJson() const { return photosJson_; }
  size_t totalBytes() const { return totalBytes_; }
  size_t usedBytes()  const { return usedBytes_; }

private:
  static std::string baseName(const std::string& p) {
    size_t sl = p.find_last_of('/');
    return (sl == std::string::npos) ? p : p.substr(sl + 1);
  }

  void loadTitleMap() {
    titles_.clear();
    std::string raw;
    if (!storage_.readFile("/music_titles.txt", raw)) return;
    std::istringstream iss(raw);
    std::string line;
    while (std::getline(iss, line)) {
      while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
      size_t tab = line.find('\t');
      if (tab != std::string::npos && tab > 0) {
        titles_[line.substr(0, tab)] = line.substr(tab + 1);
      }
    }
  }

  void saveTitleMap() {
    std::string out;
    for (const auto& kv : titles_) {
      if (!kv.second.empty()) out += kv.first + "\t" + kv.second + "\n";
    }
    storage_.writeFile("/music_titles.txt", out);
  }

  StoragePort& storage_;
  std::vector<std::string> musicFiles_;
  std::vector<std::string> photoFiles_;
  std::map<std::string, std::string> titles_;
  std::string musicJson_  = "[]";
  std::string photosJson_ = "[]";
  size_t totalBytes_ = 0;
  size_t usedBytes_  = 0;
};
