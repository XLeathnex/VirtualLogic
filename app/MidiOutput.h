#pragma once
#include "MidiPerformance.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace band {
class MidiBandOutput {
  MidiEventQueue<4096> queue_;
  std::atomic<unsigned> epoch_{1}, request_{0}, ready_{0}, dropped_{0},
      attempted_{0};
  std::atomic<bool> closing_{false};
  mutable std::mutex deviceInfoLock_;
  juce::StringArray identifiers_;
  std::mutex wakeLock_;
  std::condition_variable wake_;
  uint64_t serial_ = 0; // One audio callback thread, never the UI or MIDI thread.
  std::thread thread_;

  void worker() {
    auto schedule = std::make_unique<MidiSchedule<>>();
    std::array<std::unique_ptr<juce::MidiOutput>, 2> ports;
    auto send = [&](int p, int c, int note, int velocity) {
      if (!ports[p])
        return;
      ports[p]->sendMessageNow(velocity
          ? juce::MidiMessage::noteOn(c, note, juce::uint8(velocity))
          : juce::MidiMessage::noteOff(c, note));
    };
    unsigned seenEpoch = epoch(), seenRequest = 0;
    while (!closing_) {
      unsigned requested = request_.load();
      if (requested != seenRequest) {
        schedule->clear(send);
        ready_ = 0;
        for (auto &p : ports)
          p.reset();
        juce::StringArray ids;
        unsigned mask = 0;
        if (requested & 1u) {
#if JUCE_MAC || JUCE_LINUX
          for (int i = 0; i < 2; ++i) {
            ports[i] = juce::MidiOutput::createNewDevice(name(i));
            if (ports[i]) {
              mask |= 1u << i;
              ids.add(ports[i]->getIdentifier());
            }
          }
#endif
        }
        {
          std::lock_guard<std::mutex> lock(deviceInfoLock_);
          identifiers_ = std::move(ids);
        }
        ready_ = mask;
        attempted_ = seenRequest = requested;
      }

      if (const auto current = epoch(); current != seenEpoch) {
        schedule->clear(send);
        seenEpoch = current;
      }
      bool overflow = false;
      MidiEvent event;
      for (int i = 0; i < 4096 && queue_.pop(event); ++i)
        if (event.epoch == seenEpoch && !schedule->push(event)) {
          overflow = true;
          break;
        }
      // Never send a stale buffered note if a stop/edit happened while draining.
      if (epoch() != seenEpoch || request_.load() != seenRequest)
        continue;
      if (overflow || !schedule->sendDue(now(), send)) {
        ++dropped_;
        flush();
        schedule->clear(send);
      }
      if (seenRequest & 1u)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
      else {
        std::unique_lock<std::mutex> lock(wakeLock_);
        wake_.wait(lock, [&] { return closing_ || request_ != seenRequest; });
      }
    }
    schedule->clear(send);
    for (auto &p : ports)
      p.reset();
  }

  bool enqueue(MidiEvent e) {
    if (e.epoch != epoch())
      return false;
    if (queue_.push(e))
      return true;
    ++dropped_;
    flush();
    return false;
  }

public:
  MidiBandOutput() : thread_([this] { worker(); }) {}
  ~MidiBandOutput() {
    {
      std::lock_guard<std::mutex> lock(wakeLock_);
      closing_ = true;
    }
    wake_.notify_one();
    thread_.join();
  }
  static juce::String name(int port) {
    return port == 0 ? "Virtualogic Band A" : "Virtualogic Band B";
  }
  static bool isOwnSource(const juce::MidiDeviceInfo &d,
                          const juce::StringArray &identifiers = {}) {
    return (d.identifier.isNotEmpty() && identifiers.contains(d.identifier)) ||
           d.name == name(0) || d.name == name(1);
  }
  juce::StringArray identifiers() const {
    std::lock_guard<std::mutex> lock(deviceInfoLock_);
    return identifiers_;
  }
  static double now() { return juce::Time::getMillisecondCounterHiRes(); }
  static_assert(std::atomic<unsigned>::is_always_lock_free);
  unsigned epoch() const { return epoch_.load(); }
  unsigned ready() const {
    const auto requested = request_.load();
    return (requested & 1u) && requested == attempted_.load() ? ready_.load()
                                                              : 0;
  }
  unsigned dropped() const { return dropped_.load(); }
  bool enabled() const { return request_.load() & 1u; }
  bool opening() const { return request_.load() != attempted_.load(); }
  void setEnabled(bool enable, bool retry = false) {
    const auto current = request_.load();
    if (retry || bool(current & 1u) != enable) {
      {
        std::lock_guard<std::mutex> lock(wakeLock_);
        ready_ = 0;
        flush();
        request_ = ((current & ~1u) + 2u) | unsigned(enable);
      }
      wake_.notify_one();
    }
  }
  void flush() { ++epoch_; }

  void releaseAt(uint32_t mask, double at, unsigned generation) {
    if (!mask || !ready())
      return;
    MidiEvent e;
    e.at = at;
    e.epoch = generation;
    e.kind = MidiEvent::release;
    e.mask = mask;
    e.serial = ++serial_;
    enqueue(e);
  }
  void sendPreview(const Hit &h, const MidiRoutes &routes, double baseMs,
                   unsigned generation, unsigned ports) {
    if (h.player < 0 || h.player >= N ||
        !(routes.audible & (1u << h.player)))
      return;
    const auto &r = routes.player[h.player];
    if (r.enabled() && (ports & (1u << r.port)))
      enqueue(noteEvent(h, r, baseMs, 125., generation, ++serial_));
  }
  void play(const Pattern &p, const MidiRoutes &routes, double baseMs,
            double stepMs, unsigned generation, unsigned ports) {
    if (!ports)
      return;
    if (p.release || p.silence)
      releaseAt(p.silence ? UINT32_MAX : p.release, baseMs, generation);
    if (p.silence)
      return;
    for (int i = 0; i < p.count; ++i) {
      const auto &h = p.hits[i];
      if (h.player < 0 || h.player >= N || h.note < 0 || h.note > 127 ||
          !std::isfinite(h.delay) || !std::isfinite(h.length) ||
          !std::isfinite(h.velocity) || h.velocity <= 0 ||
          !(routes.audible & (1u << h.player)))
        continue;
      const auto &r = routes.player[h.player];
      if (r.enabled() && (ports & (1u << r.port)) &&
          !enqueue(noteEvent(h, r, baseMs, stepMs, generation, ++serial_)))
        return;
    }
  }
};
} // namespace band
