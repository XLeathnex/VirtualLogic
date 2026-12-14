#include "Music.h"
#include <cctype>
namespace band {
const Style styles[] = {{"Pop", 0x1111, 0x1010, 0x4141, .6, 0},
                        {"Acoustic Pop", 0x0141, 0x1010, 0x5555, .38, .04},
                        {"Rock", 0x0541, 0x1010, 0x5151, .87, 0},
                        {"Classic Rock", 0x0505, 0x1010, 0x4545, .8, .02},
                        {"Progressive Rock", 0x4921, 0x1040, 0x4925, .85, 0},
                        {"Blues", 0x0101, 0x1010, 0x4545, .53, .31},
                        {"Folk / Celtic", 0x1041, 0x0410, 0x5545, .55, .09},
                        {"Country", 0x0101, 0x1010, 0x5050, .69, .08},
                        {"Jazz", 0x0401, 0x1080, 0x4221, .44, .32},
                        {"Soul / Gospel", 0x0241, 0x1010, 0x4241, .53, .15},
                        {"Funk", 0x2491, 0x1010, 0x9292, .8, .12},
                        {"R&B", 0x4209, 0x1010, 0x4281, .45, .16},
                        {"Indie", 0x4101, 0x1010, 0x4541, .62, .03},
                        {"Ambient", 1, 0, 1, .1, 0},
                        {"Cinematic", 0x0411, 0x400, 0x101, .51, 0},
                        {"Neoklassik", 1, 0, 0x1111, .26, .02},
                        {"World", 0x1249, 0x2420, 0x9249, .71, .12},
                        {"Synthwave", 0x1111, 0x1010, 0x4444, .91, 0},
                        {"Post-Rock", 0x101, 0x1000, 0x1101, .25, .04},
                        {"New Age", 1, 0, 0x4445, .15, .06}};
namespace {
struct Quality {
  const char *name;
  int mask;
};
constexpr Quality qualities[] = {
    {"", 145},     {"m", 137},     {"dim", 73},   {"aug", 273},   {"sus", 161},
    {"sus4", 161}, {"sus2", 133},  {"7", 1169},   {"maj7", 2193}, {"m7", 1161},
    {"add9", 149}, {"madd9", 141}, {"6", 657},    {"m6", 649},    {"9", 1173},
    {"m9", 1165},  {"maj9", 2197}, {"dim7", 585}, {"m7b5", 1097}};
int pc(string &s) {
  if (s.empty())
    return -1;
  auto n =
      string("CDEFGABH").find(char(std::toupper((unsigned char)s.front())));
  if (n == string::npos)
    return -1;
  constexpr int notes[] = {0, 2, 4, 5, 7, 9, 11, 11};
  int k = notes[n];
  s.erase(0, 1);
  if (!s.empty() && (s[0] == '#' || s[0] == 'b')) {
    k += s[0] == '#' ? 1 : -1;
    s.erase(0, 1);
  }
  return (k + 12) % 12;
}
int rotate(int mask, int shift) {
  shift = (shift % 12 + 12) % 12;
  return ((mask << shift) | (mask >> (12 - shift))) & 4095;
}
int nearest(int target, int mask, int lo, int hi) {
  target = std::clamp(target, lo, hi);
  for (int i = 0; i < 12; ++i)
    for (int n : {target + i, target - i})
      if (n <= hi && n >= lo && (mask & (1 << (n % 12))))
        return n;
  return target;
}
} // namespace
Chord parse(string s) {
  if (s == "N.C." || s == "-")
    return {-2, 0, -1};
  int r = pc(s);
  if (r < 0)
    return {};
  int bass = r;
  auto pos = s.find('/');
  if (pos != string::npos) {
    auto sub = s.substr(pos + 1);
    bass = pc(sub);
    if (bass < 0 || sub.size())
      return {};
    s.resize(pos);
  }
  for (auto q : qualities)
    if (s == q.name)
      return {r, rotate(q.mask, r), bass};
  return {};
}
string label(Chord c) {
  if (c.root < 0)
    return c.root == -2 ? "N.C." : "?";
  string s = keys[c.root];
  for (auto q : qualities)
    if (c.mask == rotate(q.mask, c.root)) {
      s += q.name;
      break;
    }
  if (c.bass >= 0 && c.bass != c.root)
    s += string("/") + keys[c.bass];
  return s;
}
int Song::find(int value) const {
  for (size_t i = 0; i < parts.size(); ++i)
    if (parts[i].id == value)
      return int(i);
  return -1;
}
int Song::slot(int value) const {
  for (size_t i = 0; i < players.size(); ++i)
    if (players[i].id == value)
      return int(i);
  return -1;
}
void Song::store(int index) {
  auto &s = scenes[index];
  s.p = p;
  for (auto &v : players) {
    s.level[v.id - 1] = v.volume;
    s.activity[v.id - 1] = v.activity;
  }
}
void Song::blend(float x) {
  morph = unit(x);
  auto mix = [&](float a, float b) { return a + (b - a) * morph; };
  auto &a = scenes[0];
  auto &b = scenes[1];
  for (int i = 0; i < Count; ++i)
    p[i] = mix(a.p[i], b.p[i]);
  for (auto &v : players) {
    int i = v.id - 1;
    v.volume = mix(a.level[i], b.level[i]);
    v.activity = mix(a.activity[i], b.activity[i]);
  }
}
Player player(int id, int role) {
  constexpr int low[] = {28, 35, 48, 43, 45, 48, 60},
                high[] = {55, 81, 80, 74, 78, 83, 86};
  Player p{id, role, role, role, low[role], high[role], role / 2};
  p.pan = role < 2 ? .5f : role % 2 ? .72f : .28f;
  return p;
}
void applyPlayer(Player &target, const Player &preset) {
  const int id = target.id;
  target = preset;
  target.id = id;
}
bool applyEnsemble(Song &target, const Song &preset) {
  for (auto &part : target.parts)
    for (auto &m : part.motifs)
      if (preset.slot(m.player) < 0)
        return false;
  for (auto &m : target.maps)
    if (m.player && preset.slot(m.player) < 0)
      return false;
  target.players = preset.players;
  for (int i = 0; i < 2; ++i) {
    target.scenes[i].activity = preset.scenes[i].activity;
    target.scenes[i].level = preset.scenes[i].level;
  }
  return true;
}
Song demo(int index) {
  Song s;
  if (index) {
    s.title = "Nachtfahrt";
    s.style = 1 << 10;
    s.bpm = 118;
    s.feel = 2;
    s.seed = 71;
    s.mood = 1 << 15;
  }
  int id = 0;
  for (auto name : {"Strophe", "Refrain", "Brücke", "Solo", "Outro"}) {
    Part a;
    a.id = ++id;
    a.name = name;
    a.density = id == 2 ? .67f : id == 1 ? .35f : .5f;
    a.energy = id == 2 ? .68f : .49f;
    const char *chords[][4] = {{"Am", "F", "C", "G"},
                               {"C", "G", "Am", "F"},
                               {"Dm", "Am", "E", "E"},
                               {"Am", "F", "C", "G"},
                               {"F", "G", "Am", nullptr}};
    for (auto c : chords[id - 1])
      if (c) {
        a.cells.push_back(c);
        a.cells.insert(a.cells.end(), 3, ".");
      }
    s.parts.push_back(a);
  }
  s.order = {1, 2, 1, 2, 3, 4, 2, 5};
  for (int i = 0; i < 7; ++i)
    s.players.push_back(player(i + 1, i));
  s.parts[2].motifs.push_back(
      {1,
       5,
       0,
       0,
       16,
       {{0, 62, 3, 80}, {4, 65, 2, 69}, {8, 69, 4, 85}, {14, 65, 2, 60}}});
  s.store(0);
  s.store(1);
  s.scenes[0].p[Density] = .32;
  s.scenes[1].p[Density] = .96;
  s.scenes[1].p[Energy] = .9;
  s.scenes[1].p[Creative] = .84;
  s.scenes[1].p[Emotion] = .87;
  for (int i = 3; i < 7; ++i)
    s.scenes[0].activity[i] = s.scenes[0].level[i] = 0;
  return s;
}
void Director::command(int a) {
  switch (a) {
  case Fill:
    fill = 4;
    break;
  case Break:
    rest = 4;
    break;
  case Build:
    build = 16;
    break;
  case Answer:
    answer = !answer;
    break;
  case Next:
    move = 1;
    break;
  case Prev:
    move = -1;
    break;
  case Hold:
    hold = !hold;
    break;
  }
}
Pattern Planner::plan(const Song &s, Input in) {
  Pattern out;
  if (finished || s.order.empty())
    return out;
  const int size = int(s.order.size()), bar = s.bar(), units = s.units();
  position = std::clamp(position, 0, size - 1);
  auto &d = director;
  if (d.move && step % units == 0) {
    seek((position + d.move + size) % size);
    d.move = 0;
  }
  int idx = s.find(s.order[position]);
  if (idx < 0)
    return out;
  auto &a = s.parts[idx];
  int length = int(a.cells.size()) * units;
  if (!length)
    return out;
  step %= length;
  out.part = idx;
  out.position = position;
  out.step = step;
  auto &p = s.p;
  if (in.respond && s.live && p[Phrasing] > 0)
    reply = 4 + int(12 * p[Phrasing]);
  if (!s.live)
    in = {};
  if (!d.hold || harmony.root == -1) {
    if (!s.live || s.keySource == 0 || tonic < 0)
      tonic = s.key;
    if (s.live && s.keySource != 0 && in.key >= 0)
      tonic = in.key;
    int at = step / units;
    while (at > 0 && a.cells[at] == ".")
      --at;
    auto c = parse(a.cells[at]);
    if (s.live && (!s.lockChords || c.root == -1) && in.external.root != -1)
      c = in.external;
    else if (!s.lockChords && c.root >= 0 && tonic != s.key) {
      int shift = (tonic - s.key + 12) % 12;
      c.root = (c.root + shift) % 12;
      c.bass = (c.bass + shift) % 12;
      c.mask = rotate(c.mask, shift);
    }
    if (c.root != -1)
      harmony = c;
    if (harmony.root == -1)
      harmony = {tonic, rotate(145, tonic), tonic};
  }
  out.chord = harmony;
  out.silence = d.rest > 0 || harmony.root == -2;
  const bool final = !s.loop && position == size - 1 &&
                     repeat + 1 == a.repeats && step >= length - bar;
  unsigned seed =
      unsigned(s.seed) + unsigned(step) * 7411 + unsigned(a.id) * 237;
  auto random = [&]() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (seed % 65536) / 65536.f;
  };
  if (random() < p[Variation])
    seed += unsigned(cycle) * 13691;
  int styleIds[styleCount], num = 0;
  float swing = 0, drive = 0;
  for (int i = 0; i < styleCount; ++i)
    if (s.style & (1u << i)) {
      styleIds[num++] = i;
      drive += styles[i].drive;
      swing += styles[i].swing;
    }
  if (!num) {
    num = 1;
    styleIds[0] = 0;
  }
  const auto &style = styles[styleIds[(step / bar + cycle) % num]];
  drive /= num;
  swing /= num;
  if (s.feel == 1 || s.feel == 2)
    swing = s.feel == 1 ? .28f : .43f;
  float mood = 0, colour = 0, weight = 0;
  for (int i = 0; i < 16; ++i)
    if (s.mood & (1u << i)) {
      mood += (i - 7.5f) * .04f;
      colour += ((i * 5) % 9 - 4) * .04f;
      weight++;
    }
  mood /= std::max(1.f, weight);
  colour /= std::max(1.f, weight);
  float react = p[Interaction], crowd = react * in.activity * p[Activity];
  float density = unit(p[Density] + a.density - .5f + (drive - .5f) * .24f +
                       mood * .29f - .3f * crowd * p[Space]);
  float energy = unit(p[Energy] + a.energy - .5f + mood * .32f +
                      (in.intensity - .5f) * react * p[Dynamics] +
                      (d.build ? (.5f - d.build / 32.f) : 0.f));
  bool start = step % bar == 0;
  int tick = step % bar;
  if (s.feel == 5)
    tick = tick % 2 == 0 ? tick / 2 : 15;
  else if (s.feel == 6)
    tick = (tick * 2) % 16;
  auto bit = (s.feel == 5 && step % 2) ? 0u : (1u << tick);
  bool kick = start || (bit & style.kicks), snare = bit & style.snare;
  bool fill = d.fill || (step + 4 >= length && !final && energy > .55);
  int scale = s.keySource != 0 && in.mask ? in.mask : rotate(0xab5, tonic);
  int harmonyMask = harmony.mask;
  if (harmony.root >= 0 && p[Complexity] > .55f &&
      ((step / units) % 2 || start)) {
    int seventh = 1 << ((harmony.root + 10) % 12);
    harmonyMask |=
        (scale & seventh) ? seventh : 1 << ((harmony.root + 11) % 12);
  }
  if (harmony.root >= 0 && p[Odd] * (1 - p[Loyalty]) > .22f && tick >= bar / 2)
    harmonyMask |= 1 << ((harmony.root + 2) % 12);
  for (auto &v : s.players) {
    int r = v.role, i = v.id - 1;
    if (d.rest || harmony.root < 0 || v.activity <= 0)
      continue;
    bool motif = false;
    for (auto &m : a.motifs)
      if (m.player == v.id) {
        motif = true;
        for (auto &n : m.notes)
          if (n.start == step % m.length && out.count < int(out.hits.size())) {
            int note = n.note;
            if (m.transpose)
              note += ((harmony.root - s.key + 18) % 12) - 6;
            if (m.mode && random() < p[Freedom] * m.mode * .5f)
              note = nearest(note + (random() < .5f ? -3 : 3), harmonyMask,
                             v.low, v.high);
            out.hits[out.count++] = {i,
                                     v.sound,
                                     std::clamp(note, 0, 127),
                                     n.velocity / 127.f,
                                     0,
                                     float(n.duration)};
          }
      }
    if (motif)
      continue;
    float personality[] = {-.19f, .03f, .23f, .12f, -.05f, .15f, -.06f, .18f};
    auto chance = unit(density * v.activity + personality[v.character] +
                       (s.feel == 4 ? .15f : 0));
    if (s.players.size() > 1 && r >= Keys && density < .12f + .079f * (r - 2) &&
        !(r == Lead && reply))
      continue;
    float velocity =
        unit((.32f + energy * .46f + (start ? .15f : 0) +
              p[Emotion] * .12f * std::sin(6.283f * step / length) +
              (random() - .5f) * .17f * p[Human]) *
             v.dynamics);
    float delay = (step % 4 == 2 ? swing : 0) + (s.feel == 3 ? .17f : 0) +
                  p[Human] * random() * .12f;
    float gate = .25f + v.gate + colour;
    auto hit = [&](int note, float len, float gain = 1.f, float offset = 0.f) {
      if (out.count >= int(out.hits.size()))
        return;
      if (r != Kit)
        note = std::clamp(note, v.low, v.high);
      out.hits[out.count++] = {i,
                               v.sound,
                               note,
                               unit(velocity * gain),
                               delay + offset,
                               std::max(.12f, len * gate)};
    };
    int root = harmony.root;
    if (final) {
      if (start) {
        if (r == Kit)
          hit(36, 1);
        else
          hit(nearest((v.low + v.high) / 2,
                      r == Bass ? 1 << root : harmony.mask, v.low, v.high),
              bar);
      }
      continue;
    }
    bool extra = random() < chance * energy *
                                (.16f + .53f * p[Motion] + .21f * p[Creative]);
    if (r == Kit) {
      if (kick)
        hit(36, 1.8f);
      if (snare)
        hit(38, 1.3f);
      if (fill || d.build ||
          ((step % 2 == 0 || extra) && random() < chance + .25f))
        hit(fill ? 38 : 42, .7f, fill ? .78f : .5f);
      continue;
    }
    if (r == Bass) {
      // Walk from a chord tone towards the next downbeat in jazz.
      if (&style == &styles[8] && step % units == 0 && !start) {
        const int beat = step / units;
        int target = root;
        if (beat % s.beats() == s.beats() - 1) {
          auto next = parse(a.cells[(beat + 1) % a.cells.size()]);
          target = ((next.root >= 0 ? next.root : root) + 11) % 12;
        } else {
          target =
              nearest(36 + root + (beat % 2 ? 4 : 7), harmony.mask, 24, 60) %
              12;
        }
        last[i] = nearest(last[i] ? last[i] : 40, 1 << target, v.low, v.high);
        hit(last[i], units * .94f);
        continue;
      }
      if (kick || step % units == 0 || extra) {
        int b = harmony.bass >= 0 ? harmony.bass : root;
        int tone = kick ? b : (random() < p[Motion] ? ((root + 7) % 12) : root);
        if (!kick && extra && random() < p[Freedom])
          tone = nearest(36 + root - 2, scale, 28, 53) % 12;
        int n = nearest(last[i] ? last[i] : 40, 1 << tone, v.low, v.high);
        hit(n, extra ? 1.4f : 3.1f);
        last[i] = n;
      }
      continue;
    }
    bool answer =
        r == Lead && reply && (d.answer || random() < react * p[Phrasing]);
    if (s.players.size() > 1 && r == Lead && !answer &&
        (!extra || in.activity > .35f || random() > p[Freedom]))
      continue;
    if (r == Strings || r == Pad) {
      if (!start && step % units != 0)
        continue;
      if (!start && !extra && a.cells[step / units] == ".")
        continue;
    } else if (!answer && !start && !(bit & style.comp) && !extra)
      continue;
    if (!answer && !start && random() > chance)
      continue;
    int aim = last[i] ? last[i] : (v.low + v.high) / 2;
    if (answer && in.melody >= 0)
      aim = in.melody - 5;
    int shift = int((random() - .5f) * (3 + 12 * p[Creative] + 6 * p[Motion]));
    if (r == Lead && p[Odd] > p[Loyalty])
      shift += 5;
    if (v.character == 6)
      shift /= 2;
    if (v.character == 3)
      gate *= .68f;
    if (v.character == 4)
      gate *= 1.15f;
    if (v.character == 5 && random() < p[Odd])
      shift += 7;
    // Keep an altered passing colour short and lead it back to a chord tone.
    int note = nearest(aim + shift, harmonyMask, v.low, v.high);
    if (last[i] && !(harmony.mask & (1 << (last[i] % 12))) &&
        !(harmony.mask & (1 << (note % 12))))
      note = nearest(last[i], harmony.mask, v.low, v.high);
    last[i] = note;
    if (in.activity > .3f && std::abs(note - in.melody) < 4 && p[Space] > .3f)
      note = nearest(note - 9, harmonyMask, v.low, v.high);
    float len =
        (r == Strings || r == Pad)
            ? float(units) *
                  (a.cells[(step / units + 1) % a.cells.size()] == "." ? 2 : 1)
        : r == Lead ? 1.7f
                    : 2.6f;
    hit(note, len);
    if (r != Lead && (r != Guitar || !extra)) {
      int prev = note;
      for (int j = 1; j < 2 + int(p[Complexity] * 2); ++j) {
        int next = nearest(prev + 4, harmonyMask, v.low, v.high);
        if (next <= prev)
          break;
        hit(next, len, .73f, j * (r == Guitar ? .095f : .017f));
        prev = next;
      }
    }
  }
  auto dec = [](int &v) {
    if (v > 0)
      --v;
  };
  dec(reply);
  dec(d.rest);
  dec(d.fill);
  dec(d.build);
  if (++step == length) {
    step = 0;
    ++cycle;
    if (++repeat >= a.repeats) {
      repeat = 0;
      if (++position >= size) {
        position = 0;
        if (!s.loop)
          finished = true;
      }
    }
  }
  return out;
}
} // namespace band
