#include "VmpPort.h"
#include <cmath>
#include <iostream>
#include <memory>
namespace {
struct Sender {
  vm::Settings settings;
  vm::Engine engine;
  vm::MidiEventList events;
  VmpPort output;
  Sender() {
    settings.keyRoot = 5;
    engine.prepare(48000);
    events.reserve(engine.maxEventsFor(480));
    output.enable(true, true, false);
  }
  void play(int tick) {
    float pcm[480]{};
    if (tick >= 20 && tick < 110)
      for (int i = 0; i < 480; ++i)
        pcm[i] =
            .28f * std::sin((tick * 480 + i) * 220 * 6.28318530718 / 48000);
    events.clear();
    engine.process(pcm, 480, settings, events);
    if (tick == 231) {
      vm::MidiEvent sustain;
      sustain.bytes[0] = 176;
      sustain.bytes[1] = 64;
      sustain.bytes[2] = 127;
      events.push_back(sustain);
    }
    output.capture(engine, settings, events, .01);
  }
};
std::unique_ptr<Sender> instance;
} // namespace
void openOutput() { instance = std::make_unique<Sender>(); }
void playBlock(int tick) { instance->play(tick); }
void releaseNotes() { instance->output.reset(); }
bool closeOutput() {
  bool ok = instance->output.status == 1 && instance->output.packets > 0 &&
            !instance->output.drops;
  std::cout << "Sent " << instance->output.packets.load() << ", dropped "
            << instance->output.drops.load() << std::endl;
  instance.reset();
  return ok;
}
