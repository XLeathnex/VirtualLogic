#include "MidiPerformance.h"
#include <iostream>
#include <tuple>
#include <vector>

using namespace band;
using Message = std::tuple<int, int, int, int>;

#define REQUIRE(condition)                                                      \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << __LINE__ << ": " #condition << '\n';                         \
      return 1;                                                                \
    }                                                                          \
  } while (false)

int main() {
  MidiRoutes r;
  REQUIRE(r.assign(0, {MidiMode::layer, 0, 1}));
  REQUIRE(!r.assign(1, {MidiMode::external, 0, 1}));
  REQUIRE(r.assign(1, {MidiMode::external, 1, 1}));
  REQUIRE(r.externalOnly(0) == 0); // Default and disconnected: keep internal.
  REQUIRE(r.externalOnly(1) == 0); // Only wrong port available.
  REQUIRE(r.externalOnly(2) == 2 && r.externalOnly(3) == 2);
  Song song;
  song.players.resize(3);
  song.players[1].id = 4;
  song.players[2].id = 8;
  uint32_t present = 0;
  REQUIRE(midiAudibility(song, false, present) == 137 && present == 137);
  song.players[0].mute = true;
  REQUIRE(midiAudibility(song, false, present) == 136);
  song.players[2].solo = true;
  REQUIRE(midiAudibility(song, false, present) == 128);
  song.players[2].mute = true;
  REQUIRE(midiAudibility(song, false, present) == 0);
  REQUIRE(midiAudibility(song, true, present) == 0);
  REQUIRE(!r.assign(N, {MidiMode::external, 0, 1}));
  REQUIRE(!r.assign(2, {MidiMode::external, 1, 0}));
  REQUIRE(!r.assign(2, {MidiMode::external, 2, 1}));
  auto automatic = nextMidiRoute(r, 2, {MidiMode::layer, 0, 1});
  REQUIRE(automatic.enabled() && automatic.port == 0 && automatic.channel == 2);
  REQUIRE(r.assign(0, {}));
  REQUIRE(r.assign(2, {MidiMode::layer, 0, 1}));

  MidiEventQueue<4> queue;
  MidiEvent e;
  REQUIRE(!queue.pop(e));
  for (uint64_t i = 1; i <= 4; ++i) {
    e.serial = i;
    REQUIRE(queue.push(e));
  }
  REQUIRE(!queue.push(e));
  for (uint64_t i = 1; i <= 4; ++i)
    REQUIRE(queue.pop(e) && e.serial == i);
  e.serial = 5;
  REQUIRE(queue.push(e));
  REQUIRE(queue.pop(e) && e.serial == 5);
  REQUIRE(!queue.pop(e));

  MidiSchedule<12> scheduler;
  std::vector<Message> messages;
  auto send = [&](int p, int c, int n, int v) { messages.emplace_back(p, c, n, v); };
  const MidiRoute a{MidiMode::layer, 0, 2}, b{MidiMode::external, 1, 2};
  REQUIRE(scheduler.push(noteEvent({0, 0, 60, .8f, .25f, 1}, a, 100, 40, 1, 1)));
  REQUIRE(scheduler.sendDue(109.9, send));
  REQUIRE(messages.empty());
  REQUIRE(scheduler.sendDue(110, send));
  REQUIRE((messages == std::vector<Message>{{0, 2, 60, 102}}));
  REQUIRE(scheduler.push(noteEvent({1, 0, 60, .5f, 0, 1}, b, 115, 80, 1, 2)));
  REQUIRE(scheduler.push(noteEvent({0, 0, 60, .7f, 0, 2}, a, 130, 40, 1, 3)));
  REQUIRE(scheduler.sendDue(130, send));
  REQUIRE((messages == std::vector<Message>{{0, 2, 60, 102}, {1, 2, 60, 64},
                                             {0, 2, 60, 0}, {0, 2, 60, 89}}));
  REQUIRE(scheduler.sendDue(150, send) && messages.size() == 4); // Stale off.

  REQUIRE(scheduler.push(noteEvent({0, 0, 61, .8f, 1, 1}, a, 130, 40, 1, 4)));
  MidiEvent cut;
  cut.at = 160;
  cut.serial = 5;
  cut.kind = MidiEvent::release;
  cut.mask = 1u;
  REQUIRE(scheduler.push(cut));
  REQUIRE(scheduler.push(noteEvent({0, 0, 62, .8f, .5f, 1}, a, 160, 40, 1, 6)));
  REQUIRE(scheduler.sendDue(160, send));
  REQUIRE((messages.back() == Message{0, 2, 60, 0}));
  REQUIRE(scheduler.sendDue(180, send));
  REQUIRE(messages.size() == 6);
  REQUIRE((messages.back() == Message{0, 2, 62, 102})); // No stale delayed 61.
  scheduler.clear(send);
  REQUIRE(messages.size() == 8); // Releases both routes and cancels future work.
  REQUIRE((messages[6] == Message{0, 2, 62, 0}));
  REQUIRE((messages[7] == Message{1, 2, 60, 0}));
  REQUIRE(scheduler.sendDue(1000, send) && messages.size() == 8);
  REQUIRE(scheduler.push(noteEvent({0, 0, 62, .8f, 0, 1}, a, 200, 8, 2, 7)));
  REQUIRE(scheduler.sendDue(209, send) && messages.size() == 8); // Worker late.
  REQUIRE(scheduler.push(noteEvent({0, 0, 63, .8f, 0, 1}, a, 300, 10, 2, 8)));
  REQUIRE(scheduler.sendDue(300, send));
  REQUIRE(scheduler.sendDue(310, send));
  REQUIRE((messages[8] == Message{0, 2, 63, 102}));
  REQUIRE((messages[9] == Message{0, 2, 63, 0}));
  MidiSchedule<1> full;
  REQUIRE(full.push(noteEvent({0, 0, 65, .8f, 0, 1}, a, 400, 10, 2, 9)));
  REQUIRE(!full.push(noteEvent({0, 0, 66, .8f, 0, 1}, a, 400, 10, 2, 10)));
  REQUIRE(full.sendDue(400, send));
  full.clear(send);
  REQUIRE((messages.back() == Message{0, 2, 65, 0}));
  return 0;
}
