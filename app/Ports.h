#pragma once
#include "Control.h"
#include <juce_audio_utils/juce_audio_utils.h>
namespace band {
struct Port final : private juce::MidiInputCallback {
  struct Event {
    uint8_t data[80]{};
    int size = 0;
    int64_t time = 0;
  };
  std::array<Event, 512> queue{};
  std::atomic<unsigned> head{0}, tail{0}, drops{0};
  juce::String id, name;
  int channel = 0;
  std::unique_ptr<juce::MidiInput> device;
  void handleIncomingMidiMessage(juce::MidiInput *,
                                 const juce::MidiMessage &m) override {
    auto h = head.load();
    if (m.getRawDataSize() > 80 || h - tail.load() >= queue.size()) {
      ++drops;
      return;
    }
    auto &e = queue[h % queue.size()];
    e.size = m.getRawDataSize();
    e.time = int64_t(juce::Time::getMillisecondCounterHiRes());
    std::copy_n(m.getRawData(), e.size, e.data);
    head = h + 1;
  }
  bool pop(Event &e) {
    unsigned t = tail.load();
    if (head == t)
      return false;
    e = queue[t % queue.size()];
    tail = t + 1;
    return true;
  }
  void close() {
    if (device)
      device->stop();
    device.reset();
    tail = head.load();
  }
  bool reconcile(const juce::Array<juce::MidiDeviceInfo> &list) {
    bool before = bool(device);
    for (auto &d : list)
      if (d.identifier == id) {
        if (!device) {
          device = juce::MidiInput::openDevice(id, this);
          if (device) {
            name = d.name;
            device->start();
          }
        }
        return before != bool(device);
      }
    close();
    return before;
  }
  ~Port() override { close(); }
};
inline bool importMotif(juce::File file, Motif &m) {
  if (file.getSize() < 14 || file.getSize() > 2 * 1024 * 1024)
    return false;
  juce::FileInputStream stream(file);
  juce::MidiFile midi;
  if (!midi.readFrom(stream) || midi.getTimeFormat() <= 0)
    return false;
  double tick = midi.getTimeFormat() / 4.;
  auto copy = m;
  copy.notes.clear();
  copy.length = 1;
  for (int k = 0; k < midi.getNumTracks(); ++k) {
    auto *track = midi.getTrack(k);
    for (int j = 0; j < track->getNumEvents(); ++j) {
      auto *e = track->getEventPointer(j);
      if (!e->message.isNoteOn() || !e->noteOffObject)
        continue;
      double a = e->message.getTimeStamp() / tick,
             b = e->noteOffObject->message.getTimeStamp() / tick;
      if (a < 0 || b < a || b > 16384 || a >= 16383.5 ||
          copy.notes.size() >= 4096)
        return false;
      int start = int(std::round(a)),
          len = std::max(1, int(std::round(b)) - start);
      copy.notes.push_back(
          {start, e->message.getNoteNumber(), len, e->message.getVelocity()});
      copy.length = std::max(copy.length, start + len);
    }
  }
  if (copy.notes.empty())
    return false;
  copy.length = (copy.length + 3) / 4 * 4;
  m = std::move(copy);
  return true;
}
} // namespace band
