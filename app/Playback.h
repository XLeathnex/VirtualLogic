#pragma once
#include "Sound.h"
#include <cstdint>
#include <juce_audio_utils/juce_audio_utils.h>
#include <mutex>
#include <thread>
namespace band {
// A reader always owns one slot, a writer one, the mailbox the third.
// The exchange hands off the previous slot only after all accesses finish.
template <class T> struct Mailbox {
  T slots[3]{};
  std::atomic<int> middle{1};
  int writeIndex = 2, readIndex = 0;
  void post(const T &x) {
    slots[writeIndex] = x;
    writeIndex = middle.exchange(writeIndex | 4) & 3;
  }
  const T &read() {
    if (middle.load() & 4)
      readIndex = middle.exchange(readIndex) & 3;
    return slots[readIndex];
  }
};
class Playback final : public juce::AudioIODeviceCallback {
  struct Batch {
    int first = 0, generation = 0, bpm = 100, count = 0;
    Pattern plans[4]{};
    bool done = false;
  };
  Mailbox<Batch> events;
  Mailbox<Mix> mixer;
  Mailbox<Hit> audition;
  // Only the audio thread publishes progress. A late callback from the last
  // song cannot advance the new song or mark it finished.
  static_assert(std::atomic<uint64_t>::is_always_lock_free);
  std::atomic<int> generation{0}, previewSerial{0};
  std::atomic<uint64_t> progress{0};
  static constexpr uint32_t finished = UINT32_MAX;
  static uint64_t stamp(int epoch, uint32_t step) {
    return (uint64_t(uint32_t(epoch)) << 32) | step;
  }
  uint32_t cursorAt(int epoch) const {
    auto snapshot = progress.load();
    return snapshot >> 32 == uint32_t(epoch) ? uint32_t(snapshot) : 0;
  }
  std::atomic<bool> closing{false}, kill{false};
  int serial = 0, active = -1;
  double sampleRate = 48000, remaining = 0;
  std::mutex guard;
  Song song;
  Input input;
  bool dirty = true, respond = false, releaseControls = false;
  std::vector<int> commands;
  int seek = -1;
  std::thread thread;
  void worker() {
    int previous = -1, epoch = -1;
    Planner history[5];
    bool replyAtCursor = false;
    while (!closing) {

      {
        std::lock_guard<std::mutex> lock(guard);
        int next = generation.load();
        const auto played = cursorAt(next);
        int first = played == finished ? previous : int(played);
        if (played != finished &&
            (next != epoch || first != previous || dirty)) {
          if (epoch != next || first < previous || first - previous > 4)
            history[0] = {};
          else
            history[0] = history[first - previous];
          if (seek >= 0) {
            history[0].seek(seek);
            seek = -1;
          }
          if (releaseControls) {
            history[0].director = {};
            releaseControls = false;
          }
          for (int c : commands)
            history[0].director.command(c);
          commands.clear();
          if (first != previous || epoch != next)
            replyAtCursor = false;
          replyAtCursor |= respond;
          input.respond = replyAtCursor;
          respond = false;
          Batch batch;
          batch.first = first;
          batch.generation = next;
          batch.bpm = song.bpm;
          for (int k = 0; k < 4; ++k) {
            history[k + 1] = history[k];
            if (history[k + 1].finished || song.parts.empty()) {
              batch.done = true;
              break;
            }
            batch.plans[k] = history[k + 1].plan(song, input);
            input.respond = false;
            ++batch.count;
          }
          events.post(batch);
          previous = first;
          epoch = next;
          dirty = false;
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
  }

public:
  Synth synth;
  std::atomic<bool> running{false}, online{false};
  std::atomic<int> position{0}, step{0}, root{-1}, bass{-1}, mask{0}, missed{0},
      externalTicks{-1}, clockBpm{0};
  std::atomic<bool> releaseVoices{false};
  std::atomic<double> load{0};
  std::atomic<unsigned> overBudget{0};
  Playback() : thread([this] { worker(); }) {}
  ~Playback() override {
    closing = true;
    thread.join();
  }
  void update(const Song &s, bool muted) {
    mixer.post(mix(s, muted));
    std::lock_guard<std::mutex> lock(guard);
    song = s;
    dirty = true;
  }
  void context(Input in) {
    std::lock_guard<std::mutex> lock(guard);
    input = in;
    respond |= in.respond;
    dirty = true;
  }
  void command(int c) {
    std::lock_guard<std::mutex> lock(guard);
    if (commands.size() < 256)
      commands.push_back(c);
    dirty = true;
  }
  bool consumeEnd() {
    if (!running || cursorAt(generation.load()) != finished)
      return false;
    running = false;
    return true;
  }
  void start(int at = 0, bool external = false) {
    running = false;
    std::lock_guard<std::mutex> lock(guard);
    seek = at;
    externalTicks = external ? 0 : -1;
    ++generation;
    dirty = true;
    running = true;
  }
  void pauseClock() {
    running = false;
    releaseVoices = true;
    std::lock_guard<std::mutex> lock(guard);
    commands.clear();
    releaseControls = dirty = true;
    respond = false;
    input = {};
  }
  void stop(bool panic = false) {
    running = false;
    externalTicks = -1;
    clockBpm = 0;
    if (panic)
      kill = true;
    std::lock_guard<std::mutex> lock(guard);
    commands.clear();
    respond = false;
    input = {};
    ++generation;
  }
  void preview(const Player &v) {
    audition.post({v.id - 1, v.sound, v.role == Kit ? 36 : (v.low + v.high) / 2,
                   .85f, 0, 4});
    ++previewSerial;
  }
  void audioDeviceAboutToStart(juce::AudioIODevice *d) override {
    prepare(d->getCurrentSampleRate());
  }
  void prepare(double rate) {
    sampleRate = rate;
    synth.prepare(sampleRate);
    remaining = 0;
    overBudget = 0;
    online = true;
  }
  void audioDeviceStopped() override {
    online = false;
    running = false;
    load = 0;
    synth.left = synth.right = 0;
    for (auto &level : synth.peak)
      level = 0;
  }
  void audioDeviceIOCallbackWithContext(
      const float *const *, int, float *const *out, int num, int frames,
      const juce::AudioIODeviceCallbackContext &) override {
    juce::ScopedNoDenormals noDenormals;
    double begin = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < num; ++i)
      if (out[i])
        std::fill_n(out[i], frames, 0);
    if (frames <= 0 || num < 2 || !out[0] || !out[1])
      return;
    int epoch = generation.load();
    if (kill.exchange(false)) {
      synth.reset();
      serial = previewSerial.load();
    }
    if (releaseVoices.exchange(false) || epoch != active) {
      active = epoch;
      synth.noteOff(-1);
      remaining = 0;
    }
    synth.target = mixer.read();
    if (int n = previewSerial.load(); n != serial) {
      serial = n;
      synth.noteOn(audition.read(), sampleRate / 8);
    }
    const auto &batch = events.read();
    auto cursor = cursorAt(epoch);
    for (int offset = 0; offset < frames;) {
      int count = frames - offset;
      if (cursor != finished && running && generation == epoch &&
          batch.generation == epoch) {
        int index = int(cursor) - batch.first;
        bool external = externalTicks >= 0;
        if (external ? int(cursor) <= externalTicks.load() / 6
                     : remaining <= 0) {
          if (index >= 0 && index < batch.count) {
            const Pattern &p = batch.plans[index];
            int clock = clockBpm.load();
            double duration =
                sampleRate * 15 / (external && clock ? clock : batch.bpm);
            synth.play(p, duration);
            position = p.position;
            step = p.step;
            root = p.chord.root;
            mask = p.chord.mask;
            bass = p.chord.bass;
            progress = stamp(epoch, ++cursor);
            if (!external)
              remaining += duration;
          } else if (batch.done) {
            cursor = finished;
            progress = stamp(epoch, finished);
            synth.noteOff(-1);
          } else
            ++missed;
        }
        if (!external && remaining > 0) {
          count = std::min(count, int(std::ceil(remaining)));
          remaining -= count;
        }
      }
      synth.render(out[0] + offset, out[1] + offset, count);
      offset += count;
    }
    const double ratio = (juce::Time::getMillisecondCounterHiRes() - begin) *
                         .001 * sampleRate / frames;
    load = ratio;
    if (ratio >= 1)
      ++overBudget;
  }
};
} // namespace band
