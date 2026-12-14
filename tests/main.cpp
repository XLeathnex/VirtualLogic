#include "Control.h"
#include "Sound.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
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
  std::mt19937 damage(71);
  for (int i = 0; i < 500; ++i) {
    auto damaged = snapshot;
    damaged[damage() % damaged.size()] = char(damage() % 128);
    Song candidate = s;
    if (load(damaged, candidate)) {
      Song verify;
      CHECK(load(save(candidate), verify) && save(verify) == save(candidate));
      Planner planner;
      planner.plan(verify, {});
    } else
      CHECK(save(candidate) == snapshot);
  }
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
    if (t.style != s.style)
      CHECK(fingerprint(t) != fingerprint(s));
  }
  {
    auto band = s, reduced = s;
    reduced.players.resize(2);
    CHECK(!applyEnsemble(band, reduced));
    CHECK(save(band) == snapshot);
    auto playerId = band.players[4].id;
    applyPlayer(band.players[4], reduced.players[0]);
    CHECK(band.players[4].id == playerId && band.players[4].sound == 0);
    CHECK(applyEnsemble(band, s) && save(band) == snapshot);
  }
  // Verify that no sample zone is orphaned, mistuned by an octave, or
  // truncated.
  int offset = 0;
  for (auto &zone : studio::zones) {
    CHECK(zone.offset == offset && zone.frames > 4000);
    CHECK(std::abs(zone.cents) < 50 && zone.level > 0);
    auto *choice = studio::select(zone.sound, zone.key, zone.layer ? .8f : .4f,
                                  zone.take - 1);
    CHECK(choice == &zone);
    studio::Reader reader;
    reader.start(zone, zone.key, .8f, 48000);
    CHECK(reader.step > .63 && reader.step < .70);
    float peak = 0;
    while (int(reader.phase) + 2 < reader.length)
      peak = std::max(peak, std::abs(reader.read()));
    CHECK(peak > .25f && peak < 1.4f);
    offset += zone.frames;
  }
  CHECK(offset == 19626061);
  for (int index : {0, 1}) {
    Song score = demo(index), stored;
    CHECK(load(save(score), stored) && save(stored) == save(score));
    auto original = save(score);
    score.live = score.jam = true;
    CHECK(load(save(score), stored) && stored.jam && stored.live);
    Planner freePlay;
    for (int tick = 0; tick < 48; ++tick) {
      auto bar =
          freePlay.plan(stored, {parse("Eb7/G"), 3, 72, 0, .8f, .6f, false});
      CHECK(bar.chord == parse("Eb7/G"));
      for (int k = 0; k < bar.count; ++k) {
        auto h = bar.hits[k];
        if (h.player == 0 && tick % 16 == 0)
          CHECK(h.note % 12 == 7);
        if (h.player == 6)
          CHECK(false);
      }
    }
    score.live = score.jam = false;
    CHECK(save(score) == original);
  }
  {
    auto t = demo();
    t.keySource = 2;
    t.live = true;
    Planner changes;
    Input state;
    state.key = 5;
    CHECK(changes.plan(t, state).chord == parse("Fm"));
    state.key = -1;
    state.keepKey = true;
    CHECK(changes.plan(t, state).chord == parse("Fm"));
    state.keepKey = false;
    const auto fallback = changes.plan(t, state);
    CHECK(fallback.chord == parse("Am"));
    CHECK(fallback.release & 1);
    CHECK(!(fallback.release & ((1u << 1) | (1u << 6))));
    t.jam = true;
    state.activity = 1;
    state.respond = true;
    auto entering = changes.plan(t, state);
    CHECK(entering.release & (1u << 6));
    for (int j = 0; j < entering.count; ++j)
      CHECK(entering.hits[j].player != 6);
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
  {
    Listener l;
    l.bendRange(48);
    l.midi(0, 0x90, 60, 95, 0);
    l.midi(0, 0x91, 60, 95, 5);
    l.midi(0, 0x80, 60, 0, 10);
    CHECK(l.read(11, 0).activity == 1);
    l.midi(0, 0xb1, 64, 127, 12);
    l.midi(0, 0x81, 60, 0, 13);
    CHECK(l.read(350, 0).activity == 1);
    l.midi(0, 0xb1, 64, 0, 351);
    CHECK(l.read(352, 0).activity == 0 && l.read(651, 0).respond);
    l.reset();
    CHECK(l.range[1] == 48 && !l.read(999, 0).respond);
    l.decoder.id = {125, 0, 0};
    int seq = 0;
    auto feed = [&](vmp::Message m, int now) {
      m.seq = seq++;
      auto packet = vmp::encode(l.decoder.id, m);
      CHECK(packet.size);
      for (int b = 0; b < packet.size; ++b)
        l.sysex(packet.bytes[b], now);
    };
    feed(vmp::make(vmp::Hello, {15, 0, 1, 1}), 1000);
    feed(vmp::make(vmp::Key, {0, 53, 21, 20, 3}), 1001);
    CHECK(l.read(1002, 1).key == -1);
    feed(vmp::make(vmp::Key, {0, 53, 21, 99, 3}), 1003);
    CHECK(l.read(1004, 1).key == 0);
    feed(vmp::make(vmp::Phrase, {3, 94}), 1010);
    CHECK(l.read(1011, 1).respond);
    feed(vmp::make(vmp::Phrase, {2, 94}), 1200);
    CHECK(!l.read(1201, 1).respond);
    CHECK(l.read(3000, 1).key == -1);
    feed(vmp::make(vmp::Hello, {15, 0, 2, 1}), 3010);
    CHECK(l.sessionChanged && l.read(3011, 1).key == -1);
  }
  {
    Song t = demo();
    Mapping m;
    m.port = "pedal";
    m.soft = true;
    t.maps = {m};
    auto send = [&](int value, auto action) {
      control(t, 0xb0, 11, value, "pedal", action);
    };
    float start = t.p[Density];
    send(0, [](int) {});
    CHECK(t.p[Density] == start && !t.maps[0].caught);
    send(127, [](int) {});
    CHECK(t.p[Density] == 1 && t.maps[0].caught);
    m.target = actionBase + Hold;
    t.maps = {m};
    int events = 0;
    for (int val : {0, 127, 127, 0, 0})
      send(val, [&](int a) {
        CHECK(a == Hold);
        ++events;
      });
    CHECK(events == 2);
    t.maps[0].toggle = true;
    t.maps[0].falling = true;
    send(127, [&](int) { ++events; });
    CHECK(events == 2);
    send(0, [&](int) { ++events; });
    CHECK(events == 3);
  }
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
  // Identical sample positions, different callback partitions. Exercise
  // silent-channel fader changes, slot reuse, delayed attacks and tails.
  for (int sr : {44100, 48000}) {
    Synth whole, split;
    whole.prepare(sr);
    split.prepare(sr);
    Song tune = demo(1);
    Planner planner;
    for (int block = 0; block < 320; ++block) {
      if (block % 16 == 0) {
        tune.blend(float(block % 128) / 128);
        tune.players[1].mute = block % 64 < 32;
        whole.target = split.target = mix(tune);
        const auto pattern = planner.plan(tune, {});
        whole.play(pattern, 4096);
        split.play(pattern, 4096);
      }
      float wl[256], wr[256], sl[256], srout[256];
      whole.render(wl, wr, 256);
      for (int offset = 0; offset < 256; offset += 64)
        split.render(sl + offset, srout + offset, 64);
      for (int i = 0; i < 256; ++i)
        CHECK(wl[i] == sl[i] && wr[i] == srout[i]);
    }
    CHECK(whole.clips == 0 && whole.steals == 0);
  }
  // Stress voice replacement, section changes and hard reset at maximum band
  // size.
  Song dense = demo();
  for (int id = 8; id <= N; ++id)
    dense.players.push_back(player(id, Strings));
  dense.p[Density] = dense.p[Energy] = dense.p[Complexity] = 1;
  dense.p[Master] = .6f;
  Planner concert;
  Synth orchestra;
  orchestra.prepare(48000);
  orchestra.target = mix(dense);
  float l[128], r[128];
  for (int i = 0; i < 128; ++i) {
    if (i % 7 == 1)
      concert.director.command(Next);
    if (i % 11 == 1)
      concert.director.command(Fill);
    auto step = concert.plan(dense, {});
    for (int k = 0; k < step.count; ++k)
      orchestra.noteOn(step.hits[k], 6000);
    orchestra.render(l, r, 128);
    for (int j = 0; j < 128; ++j)
      CHECK(std::isfinite(l[j]) && std::isfinite(r[j]) && std::abs(l[j]) < 1 &&
            std::abs(r[j]) < 1);
  }
  CHECK(orchestra.steals > 0);
  orchestra.reset();
  orchestra.render(l, r, 128);
  for (int j = 0; j < 128; ++j)
    CHECK(l[j] == 0 && r[j] == 0);
  std::cout << "Song, arrangement, MIDI, VMP, mixer and synthesis passed\n";
}
