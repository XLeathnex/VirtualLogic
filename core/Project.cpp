#include "Sound.h"
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>
namespace band {
namespace {
struct Archive {
  bool reading = false;
  std::stringstream io;
  Archive() {
    io.imbue(std::locale::classic());
    io << std::setprecision(9);
  }
  void check(bool ok) {
    if (!ok)
      throw std::invalid_argument("Projekt beschädigt");
  }
  template <typename T> void field(T &v, double lo = 0, double hi = 1) {
    if (reading)
      io >> v;
    else
      io << v << " ";
    check(io.good() && v >= lo && v <= hi);
  }
  void text(string &s, size_t max = 128) {
    if (reading)
      io >> std::quoted(s);
    else
      io << std::quoted(s) << " ";
    check(io.good() && !s.empty() && s.size() <= max &&
          s.find_first_of("\r\n\0", 0, 3) == string::npos);
  }
  template <class T> void list(std::vector<T> &v, int lo, int hi) {
    int n = int(v.size());
    field(n, lo, hi);
    if (reading)
      v.resize(n);
    else
      io << '\n';
  }
  void serialize(Song &s) {
    int version = 4;
    field(version, 1, 4);
    text(s.title);
    field(s.id, 1, 99999999);
    field(s.bpm, 30, 260);
    field(s.meter, 0, 2);
    field(s.key, 0, 11);
    field(s.seed, 1, 99999999);
    field(s.feel, 0, 6);
    field(s.production, 0, 7);
    field(s.style, 1, (1u << (version >= 4 ? styleCount : legacyStyleCount)) - 1);
    field(s.mood, 0, 65535);
    field(s.loop);
    field(s.live);
    field(s.keySource, 0, 2);
    if (version >= 2)
      field(s.lockChords);
    if (version >= 3)
      field(s.jam);
    if (version >= 4) {
      field(s.lively);
      field(s.soundPalette, 0, int(std::size(soundPalettes)) - 1);
    }
    field(s.morph);
    for (auto &v : s.p)
      field(v);
    for (auto &scene : s.scenes) {
      for (auto &v : scene.p)
        field(v);
      for (auto &v : scene.level)
        field(v);
      for (auto &v : scene.activity)
        field(v);
    }
    list(s.players, 1, N);
    std::set<int> ids;
    for (auto &v : s.players) {
      field(v.id, 1, N);
      check(ids.insert(v.id).second);
      field(v.role, 0, 6);
      if (version == 1)
        field(v.sound, 0, legacySoundCount - 1);
      else {
        check(v.sound >= 0 && v.sound < int(std::size(sounds)));
        string id = sounds[v.sound].id;
        text(id, 24);
        auto it = std::find_if(std::begin(sounds), std::end(sounds),
                               [&](auto &x) { return x.id == id; });
        check(it != std::end(sounds) &&
              (version >= 4 || it - std::begin(sounds) < legacySoundCount));
        v.sound = int(it - std::begin(sounds));
      }
      field(v.character, 0, 7);
      field(v.low, 12, 100);
      field(v.high, v.low + 11, 120);
      field(v.group, 0, 3);
      field(v.activity);
      field(v.dynamics);
      field(v.gate);
      field(v.volume);
      field(v.pan);
      field(v.mute);
      field(v.solo);
      if (version >= 4) {
        field(v.phrasing, 0, int(std::size(phrasingStyles)) - 1);
        field(v.timing);
        field(v.accents);
        field(v.humanGate);
        field(v.keepSound);
      }
    }
    ids.clear();
    list(s.parts, 1, 512);
    int total = 0;
    for (auto &a : s.parts) {
      field(a.id, 1, 9999999);
      check(ids.insert(a.id).second);
      text(a.name);
      field(a.repeats, 1, 128);
      field(a.density);
      field(a.energy);
      list(a.cells, 1, 4096);
      for (auto &c : a.cells) {
        text(c, 16);
        check(c == "." || c == "?" || parse(c).root != -1);
      }
      list(a.motifs, 0, N);
      std::set<int> assigned;
      for (auto &m : a.motifs) {
        field(m.id, 1, 9999999);
        field(m.player, 1, N);
        check(s.slot(m.player) >= 0 && assigned.insert(m.player).second);
        field(m.mode, 0, 2);
        field(m.transpose);
        field(m.length, 1, 16384);
        list(m.notes, 1, 4096);
        total += int(m.notes.size());
        check(total <= 65536);
        for (auto &n : m.notes) {
          field(n.start, 0, m.length - 1);
          field(n.note, 0, 127);
          field(n.duration, 1, 16384);
          field(n.velocity, 1, 127);
        }
      }
    }
    list(s.order, 1, 4096);
    for (auto &v : s.order) {
      field(v, 1, 9999999);
      check(ids.count(v));
    }
    list(s.maps, 0, 512);
    for (auto &m : s.maps) {
      field(m.kind, 9, 12);
      check(m.kind != 10);
      field(m.channel, 1, 16);
      field(m.number, 0, 127);
      field(m.target, 0, actionBase + ActionCount - 1);
      field(m.player, 0, N);
      check(m.target < Count || m.target == morphTarget ||
            m.target >= actionBase ||
            (m.target >= groupBase && m.target < groupBase + 4) ||
            (m.target >= playerBase && m.target < playerBase + 7 &&
             s.slot(m.player) >= 0));
      field(m.min);
      field(m.max);
      field(m.curve, .2, 5);
      field(m.invert);
      field(m.soft);
      field(m.toggle);
      field(m.falling);
      if (!reading && m.port.empty())
        m.port = "*";
      text(m.port, 512);
    }
    if (reading) {
      io >> std::ws;
      check(io.eof());
    }
  }
};
} // namespace
string save(const Song &source) {
  Song tmp = source;
  Archive a;
  a.serialize(tmp);
  auto raw = a.io.str();
  string data = "Virtualogic ";
  data.reserve(raw.size() + 13);
  for (auto c : raw) {
    if (c == '\n' && data.back() == ' ')
      data.pop_back();
    data.push_back(c);
  }
  if (data.back() == ' ')
    data.back() = '\n';
  a.check(data.size() <= 8 * 1024 * 1024);
  return data;
}
bool load(const string &data, Song &out) {
  if (data.size() > 8 * 1024 * 1024 || data.compare(0, 12, "Virtualogic "))
    return false;
  try {
    Archive a;
    a.reading = true;
    a.io.str(data.substr(12));
    Song tmp;
    a.serialize(tmp);
    out = std::move(tmp);
    return true;
  } catch (const std::exception &) {
    return false;
  }
}
} // namespace band
