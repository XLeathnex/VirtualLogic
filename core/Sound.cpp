#include "Sound.h"
namespace band {
Mix mix(const Song &s, bool muted) {
  Mix m;
  m.master = muted ? 0 : s.p[Master];
  m.room = s.p[Room];
  m.width = s.p[Width];
  m.colour = s.production;
  bool solo = false;
  for (auto &v : s.players)
    solo |= v.solo;
  for (auto &v : s.players) {
    if (v.mute || (solo && !v.solo))
      continue;
    float pan =
        unit(.5f + (v.pan - .5f) * m.width * (m.colour == 4 ? 1.7f : 1.25f));
    m.left[v.id - 1] = std::sqrt(1 - pan) * v.volume;
    m.right[v.id - 1] = std::sqrt(pan) * v.volume;
  }
  return m;
}
void Synth::prepare(double sr) {
  rate = float(sr);
  smooth = 1 - std::exp(-1 / (.022f * rate));
  // Fault in the read-only pages before the first audio callback.
  volatile const auto *memory = virtualogicSamples;
  const auto &last = studio::zones[std::size(studio::zones) - 1];
  for (int n = 0; n < last.offset + last.frames; n += 2048)
    (void)memory[n];
  recover = std::exp(-1.f / (.115f * rate));
  room.prepare(sr);
  for (int i = 0; i < 4096; ++i)
    sine[i] = std::sin(i * (6.28318530718f / 4096));
  reset();
}
void Synth::reset() {
  for (auto &v : voices)
    v = {};
  for (int i = 0; i < N; ++i) {
    gainL[i] = gainR[i] = 0;
    peak[i] = 0;
  }
  room.reset();
  for (auto &row : takes)
    std::fill(std::begin(row), std::end(row), 0u);
  fresh = true;
  envelope = master = reverb = 0;
  left = right = 0;
}
void Synth::noteOn(Hit h, double step) {
  if (h.player < 0 || h.player >= N || h.sound < 0 ||
      h.sound >= int(std::size(sounds)) || h.note < 0 || h.note > 127)
    return;
  // Schedule choke at the actual onset, keeping the previous note during swing.
  const int delay = int(step * h.delay);
  for (auto &v : voices)
    if (v.player == h.player && v.sound == h.sound &&
        (isMonoBassPatch(h.sound) ||
         (isDrumPatch(h.sound) && h.note == 42 && v.note == 46) ||
         (!isDrumPatch(h.sound) && h.note == v.note)))
      v.end = std::min(v.end, v.age + std::max(0, delay - v.wait));
  auto slot = voices;
  for (auto &v : voices) {
    if (v.player < 0) {
      slot = &v;
      break;
    }
    if (v.amp * v.gain < slot->amp * slot->gain)
      slot = &v;
  }
  float carry = slot->tail;
  if (slot->player >= 0)
    ++steals;
  *slot = {};
  slot->tail = carry;
  slot->note = h.note;
  slot->player = h.player;
  slot->sound = h.sound;
  slot->wait = delay;
  slot->end = std::max(1, int(step * h.length));
  slot->gain = h.velocity;
  if (auto *zone = studio::select(h.sound == RockGuitar ? 10 : h.sound, h.note,
                                  h.velocity, takes[h.player][h.note]++)) {
    slot->reader.start(*zone, h.note, h.velocity, rate);
    slot->amp = 1;
    slot->gain *= slot->reader.gain * (h.sound == 1 ? 1.24f : 1.96f);
    if (h.sound == 1) {
      // Preserve the tails. The close mics on cymbals and snare have a
      // much higher crest factor than the bass drum.
      if (zone->key == 42 || zone->key == 46 || zone->key == 51)
        slot->gain *= 2.6f;
      if (zone->key == 38)
        slot->gain *= 1.38f;
      if (zone->key == 49)
        slot->gain *= .77f;
      slot->end = int(slot->reader.length / slot->reader.step) + 1;
    }
    return;
  }
  slot->hz = 440 * std::exp2((h.note - 69) / 12.f) / rate;
  if (h.sound >= RockGuitar) {
    slot->noise = 0x9e3779b9u ^ (unsigned(h.player + 1) * 317u +
        unsigned(h.note) * 19831u + takes[h.player][h.note] * 17539u);
    const bool drums = isDrumPatch(h.sound);
    const bool kick = h.note == 36 || h.note == 35;
    const float transient = h.sound == AcousticGuitar ? .053f
                            : h.sound == UprightBass ? .036f
                            : h.sound == FunkBass ? .024f
                            : drums ? (kick ? .013f : .020f)
                                    : .049f;
    const float tail = h.sound == AcousticGuitar ? .27f
                       : h.sound == UprightBass ? .36f
                       : h.sound == LoungeEP ? .38f
                       : h.sound == HardKit && kick ? .23f
                       : h.sound == RapKit && kick ? .17f
                       : drums ? .082f : .29f;
    slot->decay2 = std::exp(-1.f / (rate * transient));
    slot->decay3 = std::exp(-1.f / (rate * tail));
    slot->filterRate = 1 - std::exp(-6.2831853f * 720.f / rate);
    if (drums)
      slot->end = int(rate * (kick ? (h.sound == HardKit ? .39f : .28f)
                                   : (h.note == 46 || h.note == 49 ? .27f : .12f)));
  }
}
void Synth::play(const Pattern &pattern, double duration) {
  if (pattern.silence) {
    noteOff(-1);
    return;
  }
  if (pattern.release)
    for (int player = 0; player < N; ++player)
      if (pattern.release & (1u << player))
        noteOff(player);
  for (int j = 0; j < pattern.count; ++j)
    noteOn(pattern.hits[j], duration);
}
void Synth::noteOff(int player) {
  for (auto &v : voices)
    if (v.player == player || player < 0) {
      if (v.wait)
        v = {};
      else
        v.end = v.age;
    }
}
float Synth::sample(Voice &v) {
  if (v.wait > 0) {
    --v.wait;
    return 0;
  }
  auto &s = sounds[v.sound];
  if (v.age >= v.end) {
    v.amp -= v.amp * (6.f / (s.release * rate));
    if (v.amp < .00008f) {
      v = {};
      return 0;
    }
  } else if (v.reader.data) {
    v.amp = 1;
  } else if (v.age < s.attack * rate)
    v.amp = std::min(1.f, v.amp + 1.f / (s.attack * rate));
  else
    v.amp += (s.sustain - v.amp) * (3.f / (s.decay * rate));
  ++v.age;
  if (v.reader.data) {
    if (int(v.reader.phase) + 2 >= v.reader.length) {
      v = {};
      return 0;
    }
    float signal = v.reader.read();
    const float colour = target.colour == 2   ? .47f
                         : target.colour == 1 ? .75f
                                              : 1.f;
    float coeff = v.reader.tone * colour;
    if (v.sound == 10 || v.sound == RockGuitar) {
      signal = signal * 1.35f / (1.f + .6f * signal * signal);
      coeff *= .64f;
    }
    if (v.sound == RockGuitar) {
      // Original amplifier model driven by the existing licensed dry pickup.
      // Band-limit the preamp, then bias/clip and filter the cabinet response.
      v.body += .020f * (signal - v.body);
      const float drive = (signal - .88f * v.body) * (4.8f + 3.f * v.gain);
      signal = .77f * drive / (1.f + std::abs(drive)) +
               .14f * (drive + .32f) / (1.f + std::abs(drive + .32f)) - .034f;
      coeff *= .56f;
    }
    v.filter += (signal - v.filter) * coeff;
    float y = v.filter;
    if (target.colour == 3)
      y += .22f * (signal - v.filter);
    if (target.colour == 7)
      y = y * 1.38f / (1 + .86f * std::abs(y));
    float sample = y * v.gain;
    if (v.sound == 10 || v.sound == 4 || v.sound == RockGuitar)
      sample /= std::sqrt(1.f + sample * sample * .49f);
    if (v.sound == 1)
      sample = sample * 1.25f / std::sqrt(1.f + sample * sample * .4f);
    return sample * v.amp;
  }
  if (v.sound >= AcousticGuitar)
    return model(v);
  float x = v.phase, y = v.other, f = v.hz, raw = 0;
  float fundamental = sin1(x), h2 = f < .24f ? sin1(x * 2) : 0,
        h3 = f < .16f ? sin1(x * 3) : 0;
  {
    float bright = s.brightness * (.47f + v.gain * .53f);
    raw = .66f * fundamental + .34f * sin1(y) + bright * (h2 + .53f * h3);
    if (v.sound == 7)
      raw += bright * .41f * sin1(5 * y);
    if (v.sound == 6)
      raw = fundamental + .42f * h3;
    if (v.sound == 8)
      raw = .63f * raw + .28f * sin1(3 * y) + .19f * sin1(5 * x);
    if (v.sound == 9)
      raw = sin1(x + .41f * v.impact * h2);
    if (target.colour == 7)
      raw = .65f * raw + .38f * sin1(x + .27f * h3);
    if (target.colour == 3)
      raw += .22f * h3;
    if (target.colour == 1 || target.colour == 2) {
      v.filter += (raw - v.filter) * (target.colour == 1 ? .18f : .09f);
      raw = v.filter;
    }
  }
  v.impact -= v.impact * (24 / rate);
  v.phase += f;
  v.other += f * (1 + s.detune);
  v.phase -= int(v.phase);
  v.other -= int(v.other);
  v.tail += .26f * (raw * v.amp * v.gain - v.tail);
  return v.tail;
}

float Synth::model(Voice &v) {
  // This small real-time instrument bank is original DSP, not recordings.
  // Bounded partials, deterministic noise and precomputed decay, no allocation.
  auto partial = [&](float n) {
    return n * v.hz < .45f ? sin1(v.phase * n) : 0.f;
  };
  v.noise ^= v.noise << 13;
  v.noise ^= v.noise >> 17;
  v.noise ^= v.noise << 5;
  const float white = float(v.noise & 0x00ffffff) / 8388608.f - 1.f;
  v.noiseLow += v.filterRate * (white - v.noiseLow);
  const float high = white - v.noiseLow;
  const float attack = v.envelope2, tail = v.envelope3;
  const float f1 = partial(1), f2 = partial(2), f3 = partial(3), f4 = partial(4),
              f5 = partial(5);
  float sound = 0, pitch = v.hz;
  switch (v.sound) {
  case AcousticGuitar: {
    const float string = .51f*f1 + (.17f+.18f*attack)*f2 +
                         (.10f+.12f*attack)*f3 + .095f*tail*f4 +
                         .073f*attack*f5 + .07f*attack*partial(7);
    v.body += .066f * (string - v.body);
    sound = (.86f*string + .28f*v.body) * (.40f + .60f*tail) +
            .13f * high * attack * attack;
    break;
  }
  case UprightBass: {
    const float string = .69f*f1 + (.14f+.18f*attack)*f2 +
                         .09f*tail*f3 + .10f*attack*f4;
    v.body += .042f * (string-v.body);
    sound = .72f*string + .37f*v.body*tail + .10f*v.noiseLow*attack;
    pitch *= 1.f + .008f * attack;
    break;
  }
  case Cajon:
    if (v.note == 36 || v.note == 35 || v.note == 45) {
      pitch = (v.note == 45 ? 115.f : 87.f) / rate;
      sound = .75f*sin1(v.phase)*tail + .23f*v.noiseLow*attack;
    } else {
      pitch = (v.note == 42 || v.note == 46 ? 255.f : 201.f) / rate;
      sound = .30f*sin1(v.phase)*attack + (.59f*high+.24f*v.noiseLow)*tail;
    }
    break;
  case FunkBass:
    sound = .63f*f1 + .31f*f2 + .26f*f3*tail + .21f*f5*attack +
            .19f*high*attack;
    pitch *= 1.f + .011f*attack;
    break;
  case NewWaveKeys:
    sound = .51f*f1 + .26f*f2 + .20f*f3 + .12f*f4*tail +
            .07f*f5 + .27f*sin1(v.other + .11f*sin1(v.age*1.7f/rate));
    break;
  case LoungeEP:
    sound = .75f*f1 + .23f*sin1(v.phase+.21f*tail*f3) +
            .15f*tail*partial(5) + .075f*attack*partial(8);
    break;
  case HouseKit: case TechnoKit: case HardKit: case RapKit:
    if (v.note == 36 || v.note == 35) {
      const bool hard = v.sound == HardKit, rap = v.sound == RapKit;
      pitch = (rap ? 46.f : hard ? 50.f : v.sound == TechnoKit ? 54.f : 58.f) /
                  rate + (hard ? 460.f : rap ? 157.f : 310.f) / rate * attack;
      const float body = sin1(v.phase) * tail;
      const float driven = body * (hard ? 4.4f : 1.35f);
      v.body += .027f * (body - v.body);
      sound = (hard ? 1.20f : 1.10f) * driven / (1.f + std::abs(driven)) +
              (hard ? .19f*v.body + .13f*tail*sin1(v.other) : .03f*v.body) +
              (rap ? .04f : .083f)*high*attack*attack;
    } else if (v.note == 38 || v.note == 37 || v.note == 39) {
      pitch = (v.sound == RapKit ? 196.f : 176.f) / rate;
      const float clap = tail * (.80f + .20f*sin1(v.age*112.f/rate));
      sound = .30f*sin1(v.phase)*attack + (.84f*high + .15f*v.noiseLow)*clap;
    } else {
      pitch = (v.sound == HardKit ? 316.f : 406.f) / rate;
      const float metal = sin1(v.phase*7.f) * sin1(v.phase*11.f);
      sound = (.76f*high + .12f*metal) *
              (v.note == 46 || v.note == 49 ? .77f * tail : .62f*attack);
    }
    break;
  case AnalogBass:
    sound = .72f*f1 + .30f*f2 + .26f*f3*(.27f+.73f*tail) +
            .16f*f4*attack + .11f*f5*attack;
    break;
  case Sub808:
    pitch *= 1.f + .13f*attack;
    sound = .89f*f1 + .20f*f2*tail + .19f*f3*attack;
    break;
  case ClubLead:
    sound = .54f*f1 + .31f*f2 + .23f*f3 + .13f*f4 +
            .13f*f5*tail + .12f*sin1(v.other+.09f*f3);
    break;
  default:
    sound = f1;
  }
  if (target.colour == 1 || target.colour == 2) {
    v.filter += (sound - v.filter) * (target.colour == 1 ? .17f : .09f);
    sound = v.filter;
  }
  if (!std::isfinite(pitch))
    pitch = 0;
  v.phase += pitch;
  const float other = v.sound == HardKit ? 40.f / rate
                                         : pitch * (1.f + sounds[v.sound].detune);
  v.other += other;
  v.phase -= int(v.phase);
  v.other -= int(v.other);
  v.envelope2 *= v.decay2;
  v.envelope3 *= v.decay3;
  v.tail += .32f * (sound * v.amp * v.gain - v.tail);
  return v.tail;
}
void Synth::render(float *l, float *r, int n) {
  if (fresh) {
    for (int i = 0; i < N; ++i) {
      gainL[i] = target.left[i];
      gainR[i] = target.right[i];
    }
    master = target.master;
    reverb = target.room;
    fresh = false;
  }
  // Voices start only at block boundaries. Group them by player once,
  // preserving slot order and fader smoothing even when a note decays.
  Voice *active[voiceCount];
  int first[N], next[voiceCount], players[N], count = 0, used = 0;
  std::fill_n(first, N, -1);
  for (int slot = voiceCount - 1; slot >= 0; --slot) {
    auto &voice = voices[slot];
    if (voice.player < 0)
      continue;
    active[used] = &voice;
    next[used] = first[voice.player];
    first[voice.player] = used++;
  }
  for (int i = 0; i < N; ++i)
    if (first[i] >= 0 || gainL[i] != target.left[i] ||
        gainR[i] != target.right[i])
      players[count++] = i;
  float peaks[N]{}, pl = 0, pr = 0;
  for (int j = 0; j < n; ++j) {
    float a = 0, b = 0;
    for (int k = 0; k < count; ++k) {
      const int i = players[k];
      float channel = 0;
      for (int voice = first[i]; voice >= 0; voice = next[voice]) {
        auto &v = *active[voice];
        if (v.player >= 0)
          channel += sample(v);
      }
      gainL[i] += (target.left[i] - gainL[i]) * smooth;
      gainR[i] += (target.right[i] - gainR[i]) * smooth;
      float x = .23f * channel;
      peaks[i] = std::max(peaks[i], std::abs(x) * std::max(gainL[i], gainR[i]));
      a += x * gainL[i];
      b += x * gainR[i];
    }
    master += (target.master - master) * smooth;
    reverb +=
        ((target.room + (target.colour == 5 ? .28f : 0)) - reverb) * smooth;
    room.process(a, b, reverb);
    // Stereo linked peak compression before the safety curve.
    const float loudest = std::max(std::abs(a), std::abs(b));
    envelope = std::max(loudest, envelope * recover);
    if (envelope < 1.e-15f)
      envelope = 0;
    float gain = master * (target.colour == 6 ? 2.76f : 2.55f);
    gain /= std::sqrt(1.f + 5.25f * envelope * envelope);
    auto limit = [&](float x) {
      x *= gain;
      if (std::abs(x) > 1)
        ++clips;
      return x / std::sqrt(1.05f + x * x);
    };
    l[j] = limit(a);
    r[j] = limit(b);
    pl = std::max(pl, std::abs(l[j]));
    pr = std::max(pr, std::abs(r[j]));
  }
  for (int i = 0; i < N; ++i)
    peak[i].store(peaks[i], std::memory_order_relaxed);
  left = pl;
  right = pr;
}
} // namespace band
