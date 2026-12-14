#include "Ports.h"
#include <cstring>
#if JUCE_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif
#include <iostream>
void openOutput();
void playBlock(int tick);
void releaseNotes();
bool closeOutput();
using namespace band;
namespace {
void dispatch(int ms) {
#if JUCE_MAC
  CFRunLoopRunInMode(kCFRunLoopDefaultMode, ms * .001, false);
#else
  juce::Thread::sleep(ms);
#endif
}

int64_t now() { return int64_t(juce::Time::getMillisecondCounterHiRes()); }
struct Monitoring {
  Listener listener;
  Port melody, context;
  bool key = false, active = false, response = false, chord = false,
       pedal = false, cleared = false;
  int on = 0, off = 0, frames = 0;
  void receive() {
    Port::Event e;
    while (melody.pop(e)) {
      const auto *b = e.data;
      if (b[0] >= 240 || e.size != 3)
        continue;
      if (b[1] == 57) {
        on += (b[0] & 240) == 144 && b[2] != 0;
        off += (b[0] & 240) == 128 || ((b[0] & 240) == 144 && !b[2]);
      }
      if (b[0] == 176 && b[1] == 64) {
        pedal |= b[2] >= 64;
        cleared |= pedal && b[2] < 64;
      }
      listener.midi(0, b[0], b[1], b[2], e.time);
    }
    while (context.pop(e)) {
      if (e.data[0] != 240)
        continue;
      ++frames;
      for (int i = 0; i < e.size; ++i)
        listener.sysex(e.data[i], e.time);
    }
    const auto state = listener.read(now(), 2);
    active |= state.activity > 0 && state.melody == 57;
    response |= state.respond;
    if (state.key == 5 && !key) {
      key = true;
      auto song = demo();
      song.live = song.jam = true;
      song.keySource = 2;
      chord = Planner().plan(song, state).chord == parse("Fm");
    }
  }
  bool valid() const {
    std::cout << "A3 on/off " << on << "/" << off << ", SysEx " << frames
              << ", key F " << key << ", planned Fm " << chord << ", active "
              << active << ", phrase response " << response
              << ", pedal release " << cleared << ", decode errors "
              << listener.decoder.errors << ", gaps " << listener.decoder.gaps
              << std::endl;
    return on == 1 && off == 1 && frames >= 8 && key && chord && active &&
           response && pedal && cleared && !listener.notes.any() &&
           !listener.notes.pedal && !listener.decoder.errors &&
           !listener.decoder.gaps && !melody.drops && !context.drops;
  }
};
bool packetTest() {
  Monitoring m;
  int i = 0;
  auto send = [&](juce::MidiMessage msg) {
    m.melody.handleIncomingMidiMessage(nullptr, msg);
    m.context.handleIncomingMidiMessage(nullptr, msg);
    m.receive();
  };
  auto wire = [&](vmp::Message msg) {
    msg.seq = i++;
    auto packet = vmp::encode(vmp::configured(), msg);
    send(juce::MidiMessage(packet.bytes, packet.size));
  };
  wire(vmp::make(vmp::Hello, {15, 0, 1, 1}));
  wire(vmp::make(vmp::Key, {5, 53, 21, 100, 1}));
  send(juce::MidiMessage::noteOn(1, 57, juce::uint8(99)));
  for (int j = 0; j < 5; ++j)
    wire(vmp::make(vmp::Hello, {15, 0, 1, 1}));
  send(juce::MidiMessage::noteOff(1, 57));
  wire(vmp::make(vmp::Phrase, {3, 94}));
  send(juce::MidiMessage::controllerEvent(1, 64, 127));
  send(juce::MidiMessage::controllerEvent(1, 64, 0));
  return m.valid();
}
} // namespace
int main(int argc, char **argv) {
  if (argc == 2 && !std::strcmp(argv[1], "--packets"))
    return packetTest() ? 0 : 1;
  juce::ScopedJuceInitialiser_GUI init;
  for (const auto &device : juce::MidiInput::getAvailableDevices())
    if (device.name.contains("VioLogic VMP")) {
      std::cerr << "Close the existing VioLogic VMP session before testing.\n";
      return 2;
    }
  Monitoring m;
  openOutput();
  for (int i = 0; i < 250 && (!m.melody.device || !m.context.device); ++i) {
    const auto devices = juce::MidiInput::getAvailableDevices();
    for (const auto &d : devices)
      if (d.name.contains("VioLogic VMP")) {
        m.melody.id = m.context.id = d.identifier;
        m.melody.reconcile(devices);
        m.context.reconcile(devices);
      }
    dispatch(20);
  }
  if (!m.melody.device || !m.context.device) {
    closeOutput();
    std::cerr << "Virtual MIDI connection unavailable.\n";
    return 3;
  }
  for (int i = 0; i < 285; ++i) {
    if (i < 250)
      playBlock(i);
    if (i == 250)
      releaseNotes();
    dispatch(10);
    m.receive();
  }
  bool ok = closeOutput();
  m.receive();
  return m.valid() && ok ? 0 : 1;
}
