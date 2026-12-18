#pragma once
#include "Music.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace band {
enum class MidiMode : uint8_t { off, layer, external };

struct MidiRoute {
  MidiMode mode = MidiMode::off;
  uint8_t port = 0, channel = 1; // Port A/B, MIDI channel 1–16
  bool enabled() const {
    return mode != MidiMode::off && port < 2 && channel >= 1 && channel <= 16;
  }
};

struct MidiRoutes {
  std::array<MidiRoute, N> player{};
  uint32_t audible = 0;

  uint32_t externalOnly(unsigned availablePorts) const {
    uint32_t mask = 0;
    for (int i = 0; availablePorts && i < N; ++i) {
      const auto &r = player[i];
      if (r.mode == MidiMode::external && r.enabled() &&
          (availablePorts & (1u << r.port)))
        mask |= 1u << i;
    }
    return mask;
  }

  bool assign(int which, MidiRoute route) {
    if (which < 0 || which >= N ||
        (route.mode != MidiMode::off && !route.enabled()))
      return false;
    for (int i = 0; i < N; ++i)
      if (i != which && route.enabled() && player[i].enabled() &&
          player[i].port == route.port && player[i].channel == route.channel)
        return false;
    player[which] = route;
    return true;
  }
};

inline uint32_t midiAudibility(const Song &song, bool muted,
                                uint32_t &present) {
  bool anySolo = false;
  for (auto &v : song.players)
    anySolo |= v.solo;
  present = 0;
  uint32_t audible = 0;
  for (auto &v : song.players)
    if (v.id >= 1 && v.id <= N) {
      const uint32_t bit = 1u << (v.id - 1);
      present |= bit;
      if (!muted && !v.mute && (!anySolo || v.solo))
        audible |= bit;
    }
  return audible;
}

inline MidiRoute nextMidiRoute(const MidiRoutes &routes, int player,
                               MidiRoute route) {
  auto candidate = routes;
  for (int i = 0; i < 32; ++i) {
    route.port = uint8_t(i / 16);
    route.channel = uint8_t(1 + i % 16);
    if (candidate.assign(player, route))
      return route;
  }
  return {};
}

struct MidiEvent {
  enum Kind : uint8_t { hit, release, off };
  double at = 0, end = 0; // milliseconds, monotonically increasing clock
  uint64_t serial = 0;    // ordering and ownership of the note-off
  unsigned epoch = 0;
  uint32_t mask = 0;
  uint8_t player = 0, port = 0, channel = 1, note = 0, velocity = 0;
  Kind kind = hit;
};

template <size_t Capacity> class MidiEventQueue {
  static_assert(std::atomic<unsigned>::is_always_lock_free);
  static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0);
  std::array<MidiEvent, Capacity> data_{};
  std::atomic<unsigned> head_{0}, tail_{0};

public:
  bool push(const MidiEvent &event) {
    const auto h = head_.load(std::memory_order_relaxed);
    if (h - tail_.load(std::memory_order_acquire) >= Capacity)
      return false;
    data_[h & (Capacity - 1)] = event;
    head_.store(h + 1, std::memory_order_release);
    return true;
  }
  bool pop(MidiEvent &event) {
    const auto t = tail_.load(std::memory_order_relaxed);
    if (t == head_.load(std::memory_order_acquire))
      return false;
    event = data_[t & (Capacity - 1)];
    tail_.store(t + 1, std::memory_order_release);
    return true;
  }
};

// One consumer owns the heap and active-note table. No timed note-on is handed
// to the OS in advance, so transport/route changes can cancel it reliably.
template <size_t Capacity = 4096> class MidiSchedule {
  struct Active {
    uint64_t serial = 0;
    uint8_t player = 0;
  };
  std::array<MidiEvent, Capacity> pending_{};
  Active active_[2][16][128]{};
  std::array<uint64_t, N> released_{};
  size_t size_ = 0;
  static bool later(const MidiEvent &a, const MidiEvent &b) {
    return a.at != b.at ? a.at > b.at : a.serial > b.serial;
  }

  template <class Send> void release(uint32_t mask, Send &send) {
    for (int port = 0; port < 2; ++port)
      for (int channel = 1; channel <= 16; ++channel)
        for (int note = 0; note < 128; ++note) {
          auto &a = active_[port][channel - 1][note];
          if (a.serial && (mask & (1u << a.player))) {
            send(port, channel, note, 0);
            a = {};
          }
        }
  }

public:
  bool push(MidiEvent event) {
    if (size_ == Capacity || !std::isfinite(event.at))
      return false;
    pending_[size_++] = event;
    std::push_heap(pending_.begin(), pending_.begin() + size_, later);
    return true;
  }

  template <class Send> void clear(Send &send) {
    release(UINT32_MAX, send);
    size_ = 0;
    released_.fill(0);
  }

  template <class Send> bool sendDue(double time, Send &send) {
    while (size_ && pending_[0].at <= time) {
      std::pop_heap(pending_.begin(), pending_.begin() + size_, later);
      auto e = pending_[--size_];
      if (e.kind == MidiEvent::release) {
        release(e.mask, send);
        for (int p = 0; p < N; ++p)
          if (e.mask & (1u << p))
            released_[p] = std::max(released_[p], e.serial);
        continue;
      }
      if (e.player >= N || e.port >= 2 || e.channel < 1 || e.channel > 16 ||
          e.note >= 128 || !e.serial)
        continue;
      auto &active = active_[e.port][e.channel - 1][e.note];
      if (e.kind == MidiEvent::off) {
        if (active.serial == e.serial) {
          send(e.port, e.channel, e.note, 0);
          active = {};
        }
        continue;
      }
      if (e.serial <= released_[e.player] || e.end <= time || e.velocity == 0)
        continue;
      if (active.serial)
        send(e.port, e.channel, e.note, 0);
      send(e.port, e.channel, e.note, e.velocity);
      active = {e.serial, e.player};
      e.at = e.end;
      e.kind = MidiEvent::off;
      if (!push(e))
        return false;
    }
    return true;
  }
};

inline MidiEvent noteEvent(const Hit &h, const MidiRoute &route, double baseMs,
                           double stepMs, unsigned epoch, uint64_t serial) {
  MidiEvent e;
  e.player = uint8_t(h.player);
  e.port = route.port;
  e.channel = route.channel;
  e.note = uint8_t(h.note);
  e.velocity = uint8_t(
      std::clamp(int(std::lround(127.f * unit(h.velocity))), 1, 127));
  e.at = baseMs + stepMs * std::clamp(double(h.delay), 0., 4.);
  e.end = e.at + std::clamp(stepMs * double(h.length), 1., 60000.);
  e.serial = serial;
  e.epoch = epoch;
  return e;
}
} // namespace band
