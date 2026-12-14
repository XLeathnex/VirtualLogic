#include "Control.h"
#include "Sound.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
using namespace band;
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      std::cerr << __LINE__ << " failed: " << #x << '\n';                      \
      std::abort();                                                            \
    }                                                                          \
  } while (false)
uint32_t fingerprint(Song s) {
  Planner a;
  uint32_t hash = 0;
  for (int i = 0; i < 512; ++i) {
    auto b = a.plan(s, {parse("?"), -1, 70, 0, .4f, .7f, i % 48 == 0});
    for (int j = 0; j < b.count; ++j) {
      auto e = b.hits[j];
      hash = hash * 16777619u + unsigned(e.note + e.length * 1000 +
                                         e.velocity * 30000 + e.delay * 100000);
    }
  }
  return hash;
}
int main(int argc, char **argv) {
  Song s = demo(), other;
  CHECK(label(parse("Dm7/A")) == "Dm7/A");
  CHECK(parse("Abmaj7").mask != 0 && parse("X").root == -1);
  CHECK(load(save(s), other) && save(other) == save(s));
  CHECK(!load("Virtualogic 1 ", other) && other.title == s.title);
  string snapshot = save(s);
  for (size_t i = 0; i < snapshot.size() - 2; i += 9)
    CHECK(!load(snapshot.substr(0, i), other));
  auto missing = snapshot;
  missing.replace(missing.find("sub"), 3, "missing");
  CHECK(!load(missing, other) && save(other) == snapshot);
  for (int k = 0; k < styleCount; ++k) {
    auto t = s;
    t.style = 1u << k;
    Song u;
    CHECK(load(save(t), u) && u.style == t.style);
    if (k)
      CHECK(fingerprint(t) != fingerprint(s));
  }
  auto hash = fingerprint(s);
  CHECK(hash == fingerprint(other));
  s.seed++;
  CHECK(hash != fingerprint(s));
  s = demo();
  s.style = 1 << 8;
  CHECK(hash != fingerprint(s));
  s = demo();
  s.mood = 1 << 12;
  CHECK(hash != fingerprint(s));
  s = demo();
  s.live = true;
  for (int k = 0; k < Width; ++k) {
    auto t = s;
    t.p[k] = 0;
    auto z = fingerprint(t);
    t.p[k] = 1;
    CHECK(z != fingerprint(t));
  }
  Planner a;
  Input in;
  in.external = parse("F");
  s.lockChords = true;
  CHECK(Planner().plan(s, in).chord == parse("Am"));
  s.lockChords = false;
  CHECK(a.plan(s, in).chord == parse("F"));
  a.director.hold = true;
  in.external = parse("C");
  CHECK(a.plan(s, in).chord == parse("F"));
  a.director.rest = 4;
  for (int i = 0; i < 4; ++i)
    CHECK(!a.plan(s, in).count);
  s = demo();
  a = {};
  a.seek(4);
  auto motif = a.plan(s, {});
  bool fixed = false;
  for (int i = 0; i < motif.count; ++i)
    if (motif.hits[i].player == 4) {
      CHECK(motif.hits[i].note == 62 && motif.hits[i].length == 3);
      fixed = true;
    }
  CHECK(fixed);
  s.loop = false;
  a = {};
  int length = 0;
  while (!a.finished && length < 1000) {
    a.plan(s, {});
    ++length;
  }
  CHECK(length == 496);
  s.blend(1);
  CHECK(s.p[Density] > .9f);
  s.blend(0);
  CHECK(s.players[3].activity == 0);
  Mapping map;
  map.port = "*";
  s.maps = {map, map};
  s.maps[1].target = Energy;
  control(s, 176, 11, 127, "a", [](int) {});
  CHECK(s.p[Density] == 1 && s.p[Energy] == 1);
  CHECK(load(save(s), other) && other.maps.size() == 2);
  Listener listen;
  listen.midi(0, 144, 63, 80, 0);
  CHECK(listen.read(10, 0).external.root == -1);
  listen.midi(0, 144, 63, 0, 50);
  CHECK(!listen.read(349, 0).respond && listen.read(350, 0).respond);
  for (int n : {60, 64, 67})
    listen.midi(1, 144, n, 127, 360);
  CHECK(listen.read(370, 0).external == parse("C"));
  listen.midi(3, 250, 0, 0, 0);
  listen.midi(3, 248, 0, 0, 20);
  listen.midi(3, 252, 0, 0, 21);
  listen.midi(3, 248, 0, 0, 40);
  listen.midi(3, 251, 0, 0, 60);
  CHECK(listen.resume && listen.pulses == 1 && listen.externalRunning);
  listen.midi(0, 0x92, 64, 100, 61);
  listen.midi(0, 0xe2, 0, 96, 62);
  CHECK(listen.read(62, 0).melody == 65);
  listen.midi(0, 0xb2, 101, 0, 63);
  listen.midi(0, 0xb2, 100, 0, 64);
  listen.midi(0, 0xb2, 6, 48, 65);
  CHECK(listen.read(65, 0).melody == 88);
  listen.read(751, 0);
  CHECK(listen.action == Stop);
  for (int i = 1; i < argc; ++i) {
    std::ifstream input(argv[i], std::ios::binary);
    CHECK(input.good());
    vmp::Decoder decoder({125, 0, 0});
    Listener receiver;
    receiver.decoder.id = {125, 0, 0};
    vmp::Message msg;
    int frames = 0, phrases = 0;
    char b;
    while (input.get(b)) {
      receiver.sysex(uint8_t(b), 10);
      if (decoder.feed(uint8_t(b), msg)) {
        ++frames;
        phrases += msg.type == 5;
      }
    }
    auto live = receiver.read(11, 2);
    CHECK(receiver.context.session == 134 || receiver.context.session == 42);
    Song concert = demo();
    concert.live = true;
    concert.keySource = 2;
    if (receiver.context.session == 134) {
      CHECK(live.key == 5 && live.respond && !live.activity);
      CHECK(Planner().plan(concert, live).chord == parse("Fm"));
    } else {
      CHECK(live.key == 0 && live.external == parse("C"));
      CHECK(Planner().plan(concert, live).chord == parse("C"));
    }
    CHECK(frames >= 8 && phrases >= 2 && !decoder.errors && !decoder.gaps);
  }
  for (int sr : {44100, 48000}) {
    Synth synth;
    synth.prepare(sr);
    s = demo();
    s.players = {player(1, Strings), player(2, Strings)};
    s.p[Room] = 0;
    s.p[Width] = 1;
    s.players[0].pan = 0;
    s.players[1].pan = 1;
    s.players[0].solo = true;
    synth.target = mix(s);
    for (int type = 0; type < int(std::size(sounds)); ++type) {
      synth.reset();
      for (int i = 0; i < 2; ++i)
        synth.noteOn({i, type, type == 1 ? 36 : 60, .86, 0, 2}, sr * .1);
      float l[128], r[128];
      double sum = 0;
      for (int j = 0; j < 800; ++j) {
        synth.render(l, r, 128);
        for (int k = 0; k < 128; ++k) {
          CHECK(std::isfinite(l[k]) && std::abs(l[k]) < 1 && r[k] == 0);
          sum += l[k] * l[k];
        }
      }
      CHECK(sum > .01 && l[127] == 0);
    }
    s.players[0].mute = true;
    CHECK(mix(s).left[0] == 0 && mix(s).right[1] == 0);
  }
  std::cout << "Song, arrangement, MIDI, VMP, mixer and synthesis passed\n";
}
