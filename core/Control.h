#pragma once
#include "Music.h"
namespace band {
// Separate note and sustain state by channel even when the input accepts all.
struct KeysDown {
  uint16_t pressed[128]{}, sustained[128]{}, pedal = 0;
  bool active(int key) const { return (pressed[key] | sustained[key]) != 0; }
  bool any() const {
    for (int i = 0; i < 128; ++i)
      if (active(i))
        return true;
    return false;
  }
  void set(int ch, int key, bool down) {
    auto mask = uint16_t(1u << ch);
    if (down) {
      pressed[key] |= mask;
      sustained[key] &= ~mask;
    } else {
      sustained[key] |= pressed[key] & pedal & mask;
      pressed[key] &= ~mask;
    }
  }
  void controller(int ch, int cc, int value) {
    auto mask = uint16_t(1u << ch);
    if (cc == 64 && value >= 64) {
      pedal |= mask;
      return;
    }
    if (cc != 64 && cc != 120 && cc != 121 && cc != 123)
      return;
    pedal &= ~mask;
    for (int i = 0; i < 128; ++i) {
      sustained[i] &= ~mask;
      if (cc == 120 || cc == 123)
        pressed[i] &= ~mask;
    }
  }
};
struct Listener {
  vmp::Decoder decoder;
  vmp::Context context;
  KeysDown notes, chords;
  int64_t lastOff = -1, lastPulse = -1;
  float interval = 0;
  int melody = -1, melodyChannel = 0;
  int bend[16]{}, rpnMSB[16]{}, rpnLSB[16]{};
  float range[16]{}, defaultRange = 2;
  int64_t accentUntil = -1;
  bool sessionChanged = false, phrasePaused = false;
  void bendRange(float semitones) {
    defaultRange = std::clamp(semitones, .1f, 96.f);
    std::fill_n(range, 16, defaultRange);
  }
  bool resume = false;
  Listener() {
    std::fill_n(rpnMSB, 16, 127);
    std::fill_n(rpnLSB, 16, 127);
    std::fill_n(range, 16, 2);
  }
  float strength = .5f;
  bool response = false, externalRunning = false;
  int pulses = 0;
  int action = -1;
  void reset() {
    float saved = defaultRange;
    auto id = decoder.id;
    *this = Listener();
    bendRange(saved);
    decoder.id = id;
  }
  void sysex(uint8_t b, int64_t now) {
    vmp::Message m;
    if (decoder.feed(b, m)) {
      if (m.type != vmp::Hello && !context.fresh(vmp::Hello, now))
        return;
      if (m.type == vmp::Hello && context.session != m.value(2)) {
        if (context.session >= 0)
          sessionChanged = true;
        response = false;
        lastOff = -1;
        accentUntil = -1;
        phrasePaused = false;
      }
      context.accept(m, now);
      if (m.type == vmp::Phrase) {
        if (m.data[0] == 3 || m.data[0] == 2) {
          response |= !phrasePaused;
          phrasePaused = true;
        } else {
          phrasePaused = false;
          response = false;
        }
        lastOff = -1;
      }
      if (m.type == vmp::Gesture)
        accentUntil = now + 240;
    }
  }
  void midi(int route, int status, int key, int value, int64_t now) {
    if (route == 3) {
      if (status == 0xfa || status == 0xfb) {
        externalRunning = true;
        lastPulse = now;
        resume = status == 0xfb;
        if (!resume)
          pulses = 0;
        action = Play;
      }
      if (status == 0xfc) {
        externalRunning = false;
        action = Stop;
      }
      if (status == 0xf8) {
        if (lastPulse >= 0 && now > lastPulse && now - lastPulse < 100) {
          float dt = float(now - lastPulse);
          interval = interval == 0 ? dt : interval * .88f + dt * .12f;
        }
        lastPulse = now;
        if (externalRunning)
          ++pulses;
      }
      return;
    }
    if (key < 0 || key >= 128 || value < 0 || value > 127)
      return;
    int type = status >> 4;
    int ch = status & 15;
    if (route == 0) {
      if (type == 14)
        bend[ch] = (key + 128 * value) - 8192;
      if (type == 11) {
        if (key == 101)
          rpnMSB[ch] = value;
        if (key == 100)
          rpnLSB[ch] = value;
        if (key == 6 && !rpnMSB[ch] && !rpnLSB[ch])
          range[ch] = value;
      }
    }
    if (type == 11 && (key == 64 || key >= 120)) {
      auto &state = route == 1 ? chords : notes;
      bool wasPlaying = state.any();
      state.controller(ch, key, value);
      if (key == 121 && route == 0) {
        bend[ch] = 0;
        rpnMSB[ch] = rpnLSB[ch] = 127;
      }
      if (route == 0 && wasPlaying && !state.any())
        lastOff = key == 64 ? now : -1;
      return;
    }
    if (route == 0 && type == 11 && (key == 11 || key == 1 || key == 2))
      strength = value / 127.f;
    if (type != 9 && type != 8)
      return;
    bool down = type == 9 && value > 0;
    if (route == 1) {
      chords.set(ch, key, down);
      return;
    }
    if (!down && !(notes.pressed[key] & (1u << ch)))
      return;
    notes.set(ch, key, down);
    if (down) {
      phrasePaused = false;
      melody = key;
      melodyChannel = ch;
      strength = value / 127.f;
      lastOff = -1;
      response = false;
    } else if (!notes.any())
      lastOff = now;
  }
  Input read(int64_t now, int source) {
    Input in;
    if (externalRunning && now - lastPulse > 650) {
      action = Stop;
      externalRunning = false;
      interval = 0;
    }
    in.activity = notes.any() ? 1 : 0;
    in.intensity = strength;
    // Bend affects the space left for the solo and the reply, never harmony.
    if (melody >= 0)
      in.melody =
          std::clamp(melody + int(std::round(bend[melodyChannel] *
                                             range[melodyChannel] / 8192.f)),
                     0, 127);
    if (lastOff >= 0 && now - lastOff >= 300) {
      response = !phrasePaused;
      phrasePaused = true;
      lastOff = -1;
    }
    in.respond = response;
    response = false;
    using namespace vmp;
    if (context.fresh(Performance, now)) {
      auto &d = context.fields[Performance].data;
      if (d[0] != U)
        in.activity = d[0] ? 1 : 0;
      if (d[4] != U)
        in.intensity = d[4] * .01f;
    }
    if (now < accentUntil)
      in.intensity = 1;
    if (context.fresh(Key, now)) {
      in.keepKey = !sessionChanged;
      auto &m = context.fields[Key];
      auto &d = m.data;
      if (d[0] < 12 && m.value(1) &&
          ((source == 1 && d[4] == 3 && d[3] >= 68 && d[3] <= 100) ||
           (source == 2 && (d[4] == 1 || d[4] == 2)))) {
        in.key = d[0];
        in.mask = m.value(1);
      }
    }
    if (context.fresh(vmp::Chord, now)) {
      auto &m = context.fields[vmp::Chord];
      auto &d = m.data;
      if (d[4] == 100 && d[5] == 1 && !m.value(1) && d[0] == 127 && d[3] == 127)
        in.external = {-2, 0, -1};
      else if (d[0] < 12 && m.value(1) &&
               (d[5] == 1 || d[5] == 2 ||
                (d[5] == 3 && d[4] >= 70 && d[4] <= 100)))
        in.external = {d[0], m.value(1), d[3] == 127 ? d[0] : d[3]};
    }
    int mask = 0, bass = -1;
    for (int k = 0; k < 128; ++k)
      if (chords.active(k)) {
        if (bass < 0)
          bass = k % 12;
        mask |= 1 << (k % 12);
      }
    if (bass >= 0)
      for (int j = 0; j < 12; ++j) {
        int r = (bass + j) % 12;
        auto has = [&](int p) { return (mask & (1 << ((r + p) % 12))) != 0; };
        if (has(0) && (has(3) || has(4)) && has(7)) {
          in.external = {r, mask, bass};
          break;
        }
      }
    return in;
  }
};
inline float current(const Song &s, const Mapping &m) {
  if (m.target < Count)
    return s.p[m.target];
  if (m.target == morphTarget)
    return s.morph;
  for (auto &v : s.players)
    if (m.target >= groupBase ? v.group == m.target - groupBase
                              : v.id == m.player) {
      switch (m.target - playerBase) {
      case 1:
        return v.pan;
      case 2:
        return v.activity;
      case 3:
        return v.dynamics;
      case 4:
        return v.gate;
      case 5:
        return v.mute;
      case 6:
        return v.solo;
      default:
        return v.volume;
      }
    }
  return 0;
}
inline void assign(Song &s, const Mapping &m, float x) {
  if (m.target < Count) {
    s.p[m.target] = x;
    return;
  }
  if (m.target == morphTarget) {
    s.blend(x);
    return;
  }
  for (auto &v : s.players)
    if (m.target >= groupBase ? v.group == m.target - groupBase
                              : v.id == m.player) {
      switch (m.target - playerBase) {
      case 1:
        v.pan = x;
        break;
      case 2:
        v.activity = x;
        break;
      case 3:
        v.dynamics = x;
        break;
      case 4:
        v.gate = x;
        break;
      case 5:
        v.mute = x >= .5f;
        break;
      case 6:
        v.solo = x >= .5f;
        break;
      default:
        v.volume = x;
      }
    }
}
template <class F>
void control(Song &s, int status, int number, int value, const string &port,
             F act) {
  int kind = status >> 4;
  if (kind == 8) {
    kind = 9;
    value = 0;
  }
  for (auto &m : s.maps) {
    if (m.channel != (status & 15) + 1 || kind != m.kind ||
        number != m.number || (m.port != "*" && m.port != port))
      continue;
    float raw = kind == 12 ? 1.f : value / 127.f;
    bool high = raw >= .5f,
         edge = kind == 12 || (high != (m.last >= .5f) && high != m.falling);
    float x =
        m.min + (m.max - m.min) * std::pow(m.invert ? 1 - raw : raw, m.curve);
    float prev = m.last;
    m.last = raw;
    if (m.target >= actionBase) {
      int a = m.target - actionBase;
      if (edge)
        act(a);
      else if (!m.toggle && kind != 12 &&
               (a == Hold || a == Mute || a == Answer) && high != (prev >= .5f))
        act(a);
      continue;
    }
    if (m.toggle) {
      if (edge)
        assign(s, m, current(s, m) > .5f ? m.min : m.max);
      continue;
    }
    if (m.soft && !m.caught) {
      float old =
          m.min +
          (m.max - m.min) *
              std::pow(m.invert ? 1 - prev : std::max(0.f, prev), m.curve);
      float goal = current(s, m);
      m.caught = std::abs(goal - x) < .025f ||
                 (prev >= 0 && (old - goal) * (x - goal) <= 0);
      if (!m.caught)
        continue;
    }
    assign(s, m, x);
  }
}
} // namespace band
