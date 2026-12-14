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
                        {"Funk", 0x0241, 0x1010, 0x4888, .8, .12},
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
  if (!s.live || in.activity > .5f)
    reply = 0;
  else if (in.respond && p[Phrasing] > 0)
    reply = 4 + int(12 * p[Phrasing]);
  if (!s.live)
    in = {};
  const auto previous = harmony;
  if (!d.hold || harmony.root == -1) {
    if (!s.live || s.keySource == 0 || tonic < 0 || !in.keepKey)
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
  const bool chordChanged = !(previous == harmony);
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
  if (s.meter == 2) {
    kick = start || tick == 10;
    snare = tick == 6;
  }
  if (s.meter == 1) {
    kick = start;
    snare = tick == 4 || tick == 8;
  }
  bool fill = d.fill || (step + 4 >= length && !final && energy > .55);
  int scale = s.keySource != 0 && in.mask ? in.mask : rotate(0xab5, tonic);
  int harmonyMask = harmony.mask;
  if (harmony.root >= 0 && p[Complexity] > .55f &&
      !(harmony.mask & rotate(3072, harmony.root)) &&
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
      if (m.player == v.id && !(s.live && s.jam)) {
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
    // Stop only generated pitched parts at a live harmony change. A player's
    // written phrase, including a suspension crossing a bar line, is protected.
    if (s.live && r != Kit &&
        ((chordChanged && previous.root >= 0) ||
         (r == Lead && in.activity > .5f)))
      out.release |= 1u << i;
    if (s.live && r == Lead && in.activity > .5f)
      continue;
    // Keep an audible pulse, leaving space around a soloist.
    constexpr float personality[] = {-.19f, .03f, .23f,  .12f,
                                     -.05f, .15f, -.06f, .18f};
    const bool solo = s.players.size() == 1;
    const bool funk = &style == &styles[10] || &style == &styles[11];
    const bool acoustic =
        &style == &styles[1] || &style == &styles[6] || &style == &styles[7];
    const bool jazz = &style == &styles[8];
    const int subdivision = step % bar, measure = step / bar;
    const bool change = start ||
                        (step % units == 0 && a.cells[step / units] != ".") ||
                        chordChanged;
    auto chance = unit(density * v.activity + personality[v.character] +
                       (s.feel == 4 ? .15f : 0));
    if (!solo && r >= Keys && density < .10f + .058f * (r - 2) &&
        !(r == Lead && reply))
      continue;
    if (!solo && !change && v.activity < .6f && random() > v.activity * 1.6f)
      continue;
    const float push = p[Human] * (random() * .048f + (r == Keys     ? .028f
                                                       : r == Guitar ? .042f
                                                                     : 0));
    const float delay = (step % 4 == 2 ? swing : 0) +
                        (s.feel == 3 && r != Bass ? .10f : 0) + push;
    const float intensity =
        .39f + energy * .47f + (start ? .067f : 0) +
        p[Emotion] * .066f * std::sin(6.283f * step / length) +
        (random() - .5f) * .11f * p[Human];
    const float velocity = unit(intensity * (.28f + .9f * v.dynamics));
    float gate = std::clamp(.24f + v.gate + .4f * colour, .14f, 1.14f);
    if (v.character == 3)
      gate *= .91f;
    if (v.character == 4)
      gate *= 1.08f;
    const int root = harmony.root;
    int remain = units - step % units;
    for (int cell = step / units + 1;
         cell < int(a.cells.size()) && a.cells[cell] == "." && remain < bar;
         ++cell)
      remain += units;
    auto hit = [&](int note, float len, float gain = 1.f, float offset = 0.f) {
      if (out.count >= int(out.hits.size()))
        return;
      if (r != Kit)
        note = std::clamp(note, v.low, v.high);
      out.hits[out.count++] = {
          i,
          v.sound,
          note,
          unit(velocity * gain),
          delay + offset,
          r == Kit ? len : std::max(.12f, std::min(float(remain), len * gate))};
    };
    const bool extra =
        random() <
        chance * energy * (.15f + .48f * p[Motion] + .30f * p[Creative]);
    const bool ornament = random() < p[Variation] * (.26f + .52f * p[Freedom]);
    if (final && !change)
      continue;
    if (r == Kit) {
      if (final) {
        if (density > .35f)
          hit(36, 1, .95f);
        if (energy > .6f)
          hit(49, 2, .77f);
        continue;
      }
      if (!solo && density < .26f && !d.fill && !d.build)
        continue;
      if (kick && (!snare || start))
        hit(36, 1, start ? 1.18f : 1.04f);
      if (funk && subdivision == 15 && measure % 2 == 0 && !fill)
        hit(36, 1, .88f);
      if (snare)
        hit(energy < .49f ? 37 : 38, 1, 1.11f, .095f * p[Human]);
      if (!snare && (fill || d.build) &&
          (step % 2 == 0 || (energy > .68f && step + 1 == length)))
        hit(step + 2 >= length ? 45
            : step % 4 == 2    ? 48
                               : 38,
            1, .77f + .08f * (step % 4));
      else if (!snare && !kick && (subdivision == 7 || subdivision == 11) &&
               extra)
        hit(38, 1, .32f, .065f);
      bool crash = start && step == 0 && energy > .7f;
      if (crash)
        hit(49, 2, .78f);
      else if (!fill && ((step % 2 == 0 && (density > .36f || step % 4 == 0)) ||
                         (funk && extra && !kick && step % 4 == 3))) {
        bool open = step % bar == bar - 2 && (measure % 2 || ornament) &&
                    density > .51f;
        hit(jazz   ? 51
            : open ? 46
                   : 42,
            1,
            step % 4 == 0   ? .96f
            : step % 2 == 0 ? .68f
                            : .42f);
      }
      continue;
    }
    if (r == Bass) {
      const int bass = harmony.bass >= 0 ? harmony.bass : root;
      int base = nearest(36, 1 << bass, v.low, v.high);
      int fifth = nearest(base + 7, harmony.mask, v.low, v.high);
      if (change)
        hit(base,
            final            ? bar
            : funk           ? 4.7f
            : density < .45f ? bar
                             : 6.4f,
            1.07f);
      else if (jazz && step % units == 0) {
        auto next = parse(a.cells[(step / units + 1) % a.cells.size()]);
        int tone = next.root >= 0 ? nearest(base, 1 << ((next.root + 11) % 12),
                                            v.low, v.high)
                                  : nearest(base + (step / units % 2 ? 4 : 7),
                                            harmony.mask, v.low, v.high);
        hit(tone, units * .97f);
      } else if (kick && density > .38f)
        hit(subdivision == 6 || (ornament && !funk) ? fifth : base,
            funk ? 2.3f : 4.7f, .92f);
      else if (funk && subdivision == 12)
        hit(nearest(base + 10, harmony.mask, v.low, v.high), 1.85f, .88f);
      else if (subdivision == bar - 4 && density > .43f && !funk && !kick &&
               (!acoustic || measure % 2))
        hit(fifth, ornament ? 1.8f : 3.3f, .81f);
      else if (subdivision == bar - 2 && !fill && (extra || funk)) {
        auto next = parse(a.cells[(step / units + 1) % a.cells.size()]);
        if (next.root >= 0)
          hit(nearest(base, 1 << ((next.root + 11) % 12), v.low, v.high), 1.46f,
              .72f);
      }
      continue;
    }
    int aim = last[i] ? last[i]
                      : std::clamp(54 + (r == Lead     ? 17
                                         : r == Guitar ? 6
                                                       : 0),
                                   v.low, v.high);
    if (r == Lead) {
      const bool answer = reply && (d.answer || random() < react * p[Phrasing]);
      if (!solo && !answer &&
          (in.activity > .3f || !extra || random() > p[Freedom] ||
           measure % 2 == 0 || subdivision < bar / 2))
        continue;
      if (step % 2 && !ornament)
        continue;
      if (answer && in.melody >= 0)
        aim = in.melody - 5;
      int move = int((random() - .5f) * (4 + 10 * p[Creative] + 6 * p[Motion]));
      if (p[Odd] > p[Loyalty] || (v.character == 5 && ornament))
        move += 5;
      if (v.character == 6)
        move /= 2;
      if (last[i] && !(harmony.mask & (1 << (last[i] % 12))))
        move = 0;
      last[i] =
          nearest(aim + move, move ? harmonyMask : harmony.mask, v.low, v.high);
      hit(last[i], ornament ? 1.57f : 3.61f, answer ? 1.1f : .86f);
      continue;
    }
    if (r == Strings) {
      if (!change && !(subdivision == bar / 2 && extra))
        continue;
      if (!solo && !final && density < .37f)
        continue;
      const int direction = aim < 50 ? 3 : aim > 59 ? -3 : measure % 2 ? -1 : 2;
      last[i] = nearest(aim + direction, harmony.mask, v.low, v.high);
      hit(last[i], v.character == 3 ? 3.f : float(remain), .86f);
      continue;
    }
    if (r == Pad && (!change || (!solo && density < .64f)))
      continue;
    // Pick a compact inversion. Keep the third and seventh in shell voicings.
    const int anchor = r == Keys     ? (solo   ? 53
                                        : funk ? 56
                                               : 51)
                       : r == Guitar ? (funk ? 62 : 55)
                                     : 60;
    const int centre = std::clamp(
        anchor + (v.character == 5 && ornament ? 5 : 0), v.low, v.high);
    int tones[5]{}, count = 0;
    for (int n = std::max(v.low, centre - 3); n <= v.high && count < 5; ++n) {
      const int relative = (n + 12 - root) % 12;
      if ((harmonyMask & (1 << (n % 12))) &&
          !(funk && relative == 7 && (harmonyMask & (1 << ((root + 10) % 12)))))
        tones[count++] = n;
    }
    if (!count)
      tones[count++] = nearest(centre, harmonyMask, v.low, v.high);
    if (r == Guitar && acoustic && !final) {
      if (!change && (subdivision % 2 || (subdivision == 12 && !extra)))
        continue;
      constexpr int pick[] = {0, 2, 1, 3, 2, 1, 0, 2, 0, 1, 3, 2, 1, 3, 2, 1};
      const int finger = pick[(step / 2) % 16];
      const int n = tones[std::min(count - 1, finger)];
      hit(n, change ? 6.2f : 3.4f,
          change            ? 1.f
          : subdivision % 4 ? .69f
                            : .86f);
      if (change && density > .55f)
        hit(tones[count - 1], 3.7f, .70f, .10f);
      continue;
    }
    if (!change && r != Pad && !final) {
      if (funk) {
        if (r == Keys
                ? !(subdivision == 6 || (subdivision == 12 && measure % 2))
                : !(bit & style.comp))
          continue;
      } else if (acoustic) {
        if (subdivision != 10 || (!extra && measure % 2 == 0))
          continue;
      } else if (!(bit & style.comp) || random() > chance)
        continue;
    }
    if (funk && r == Guitar && start && !final)
      continue;
    const int voices = std::min(count, (r == Guitar && funk ? 2 : 3) +
                                           int(p[Complexity] > .7f));
    const float duration = final || r == Pad ? bar
                           : funk   ? (r == Keys ? (start ? 3.5f : 1.7f) : .83f)
                           : change ? (acoustic ? 9.f : 5.8f)
                                    : 3.2f;
    for (int j = 0; j < voices; ++j) {
      const bool up = r == Guitar && subdivision % 4;
      int note = tones[up ? voices - 1 - j : j];
      if (in.activity > .3f && std::abs(note - in.melody) < 4 && p[Space] > .3f)
        continue;
      hit(note, duration, (j == 0 ? .93f : .74f) * (change ? 1.f : .83f),
          j * (r == Guitar ? .064f : .022f) * p[Human]);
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
