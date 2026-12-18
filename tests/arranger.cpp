#include "Sound.h"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
using namespace band;

#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      std::cerr << __LINE__ << " arranger failed: " << #x << '\n';              \
      std::abort();                                                            \
    }                                                                          \
  } while (false)

namespace {
Song audition() {
  Song s = demo();
  s.title = "Arranger A/B";
  s.bpm = 112;
  s.seed = 3187;
  s.meter = 0;
  s.p[Master] = .68f;
  s.p[Density] = .76f;
  s.p[Energy] = .64f;
  s.p[Variation] = .11f;
  s.p[Room] = .13f;
  s.lively = true;
  s.live = true;
  s.jam = true;
  s.loop = false;
  s.key = 9;
  for (auto &v : s.players) {
    v.activity = .88f;
    v.volume = v.role == Bass || v.role == Kit ? .76f : .45f;
  }
  s.parts = {{1, "A/B", 2, .5f, .5f,
              {"Am7",".",".",".","Fmaj7",".",".",".",
               "Cadd9",".",".",".","Gsus4",".","G","."}, {}}};
  s.order = {1};
  return s;
}
using Detail = std::array<unsigned, 4>;
Detail record(const Song &s) {
  Planner p;
  Detail h{};
  for (int i = 0; i < 128; ++i) {
    const auto out = p.plan(s, {});
    for (int j = 0; j < out.count; ++j) {
      auto x = out.hits[j];
      const unsigned n = unsigned(i * 301 + x.player * 11 + x.note);
      h[0] = h[0] * 16777619u + n; // independent of sound set
      h[1] = h[1] * 16777619u + unsigned(x.delay * 99991);
      h[2] = h[2] * 16777619u + unsigned(x.velocity * 99991 + x.length * 31313);
      ++h[3];
      CHECK(x.delay >= 0 && x.delay < 1.f && x.velocity > 0 &&
            x.velocity <= 1.f && x.length > 0);
    }
  }
  return h;
}
string legacyFixture(const string &in, int version) {
  auto split = [](const string &line) {
    std::istringstream read(line);
    std::vector<string> tokens;
    for (string field; read >> std::quoted(field);)
      tokens.push_back(field);
    return tokens;
  };
  auto append = [](std::ostringstream &o, const std::vector<string> &tokens,
                   const auto &quoted) {
    for (size_t j = 0; j < tokens.size(); ++j) {
      if (j) o << ' ';
      if (quoted(j)) o << std::quoted(tokens[j]);
      else o << tokens[j];
    }
    o << '\n';
  };
  const auto nl = in.find('\n'), nl2 = in.find('\n', nl + 1);
  auto head = split(in.substr(0, nl)), players = split(in.substr(nl + 1, nl2 - nl - 1));
  CHECK(head.at(1) == "4");
  head[1] = std::to_string(version);
  head.erase(head.begin() + (version == 1 ? 15 : version == 2 ? 16 : 17),
             head.begin() + 19);
  CHECK(players.size() % 19 == 1);
  std::vector<string> reduced;
  for (size_t j = 0; j + 1 < players.size(); ++j) {
    if (j % 19 >= 14) continue;
    if (version == 1 && j % 19 == 2) {
      auto it = std::find_if(std::begin(sounds), std::end(sounds),
                             [&](const auto &s) { return s.id == players[j]; });
      reduced.push_back(std::to_string(it - std::begin(sounds)));
    } else reduced.push_back(players[j]);
  }
  reduced.push_back(players.back());
  std::ostringstream o;
  append(o, head, [](size_t j) { return j == 2; });
  append(o, reduced, [&](size_t j) { return version >= 2 && j % 14 == 2; });
  return o.str() + in.substr(nl2 + 1);
}
} // namespace

int main(int argc, char **argv) {
  {
    auto legacy = demo();
    legacy.jam = false;
    legacy.lockChords = false;
    for (int i = 1; i <= 3; ++i) {
      Song parsed;
      CHECK(load(legacyFixture(save(legacy), i), parsed));
      CHECK(save(parsed) == save(legacy));
      CHECK(!parsed.lively && parsed.soundPalette == ExistingPalette);
      CHECK(record(parsed) == record(legacy));
    }
  }
  {
    auto s = audition(), baseline = s;
    s.players[0].volume = .312f;
    s.players[0].pan = .73f;
    s.players[0].timing = .78f;
    s.players[0].phrasing = FunkPhrasing;
    setPlayerSound(s.players[0], FunkBass);
    setPlayerSound(s.players[2], NewWaveKeys);
    applySounds(s, BalladPalette);
    CHECK(s.players[0].sound == FunkBass && s.players[0].keepSound);
    CHECK(s.players[2].sound == NewWaveKeys && s.players[2].keepSound);
    CHECK(s.players[4].sound == AcousticGuitar && !s.players[4].keepSound);
    CHECK(s.players[0].volume == .312f && s.players[0].pan == .73f &&
          s.players[0].phrasing == FunkPhrasing &&
          s.players[0].timing == .78f && s.bpm == baseline.bpm &&
          s.parts[0].cells == baseline.parts[0].cells &&
          s.style == baseline.style && s.mood == baseline.mood);
    Song read;
    CHECK(load(save(s), read) && save(read) == save(s));
    CHECK(read.soundPalette == BalladPalette && read.players[0].keepSound);
    read.players[0].keepSound = false;
    applySound(read.players[0], read.soundPalette);
    CHECK(read.players[0].sound == UprightBass);
  }
  {
    auto s = audition(), original = s;
    s.players[0].timing = 1;
    s.players[0].accents = 1;
    s.players[0].humanGate = 1;
    const auto base = record(original), changed = record(s);
    CHECK(base[0] == changed[0] && base[3] == changed[3]);
    CHECK(base[1] != changed[1] && base[2] != changed[2]);
    CHECK(changed == record(s));
    // The full fixed motif data survives regardless of these settings.
    s.jam = original.jam = false;
    Motif motif;
    motif.player = s.players[0].id;
    motif.notes = {{0, 40, 4, 97}};
    s.parts[0].motifs = original.parts[0].motifs = {motif};
    CHECK(record(s) == record(original));
    auto jazz = original;
    jazz.jam = true;
    original.jam = true;
    jazz.players[0].phrasing = JazzPhrasing;
    CHECK(record(jazz)[0] != record(original)[0]);
  }
  {
    std::set<unsigned> shapes;
    const char *names[] = {"chill-lounge", "electro-house", "techno",
                           "hard-techno", "rap"};
    for (int i = 0; i < 5; ++i) {
      auto s = audition();
      s.style = 1u << (ChillLounge + i);
      const auto x = record(s);
      CHECK(x == record(s) && x[3] > 45);
      CHECK(shapes.insert(x[0]).second);
      if (argc > 1) {
        const string prefix = string(argv[1]) + "/" + names[i];
        std::ofstream(prefix + "-matched.vlg") << save(s);
        applySounds(s, LoungePalette + i);
        std::ofstream(prefix + "-palette.vlg") << save(s);
      }
    }
    auto s = audition();
    s.mood = 1u << 12;
    CHECK(record(s)[2] != record(audition())[2]);
    s.style = (1u << ChillLounge) | (1u << ElectroHouse);
    CHECK(shapes.count(record(s)[0]) == 0);
  }
  {
    auto synth = std::make_unique<Synth>();
    for (double rate : {44100., 48000.}) {
      synth->prepare(rate);
      std::set<unsigned> acoustic;
      for (int i = RockGuitar; i <= ClubLead; ++i) {
        synth->reset();
        synth->target.left[0] = synth->target.right[0] = .72f;
        synth->target.room = 0;
        synth->noteOn({0, i, isDrumPatch(i) ? 36 : 52, .78f, 0, 2}, rate / 8);
        float peak = 0, l[256], r[256];
        unsigned h = 0;
        for (int j = 0; j < 80; ++j) {
          synth->render(l, r, 256);
          for (int k = 0; k < 256; ++k) {
            CHECK(std::isfinite(l[k]) && std::isfinite(r[k]));
            peak = std::max(peak, std::abs(l[k]));
            h = h * 16777619u + uint32_t(int(l[k] * 400000.f));
          }
        }
        CHECK(peak > .016f && peak < .99f && synth->clips == 0);
        CHECK(acoustic.insert(h).second);
      }
    }
  }
  std::cout << "Legacy v1-3, sound overrides, fixed motives, five unique grooves "
               "and fourteen audible DSP patches passed\n";
}
