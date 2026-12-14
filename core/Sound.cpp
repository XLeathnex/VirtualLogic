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
        (h.sound == 0 || (h.sound == 1 && h.note == 42 && v.note == 46) ||
         (h.sound != 1 && h.note == v.note)))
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
  if (auto *zone = studio::select(h.sound, h.note, h.velocity,
                                  takes[h.player][h.note]++)) {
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
    if (v.sound == 10) {
      signal = signal * 1.35f / (1.f + .6f * signal * signal);
      coeff *= .64f;
    }
    v.filter += (signal - v.filter) * coeff;
    float y = v.filter;
    if (target.colour == 3)
      y += .22f * (signal - v.filter);
    if (target.colour == 7)
      y = y * 1.38f / (1 + .86f * std::abs(y));
    float sample = y * v.gain;
    if (v.sound == 10 || v.sound == 4)
      sample /= std::sqrt(1.f + sample * sample * .49f);
    if (v.sound == 1)
      sample = sample * 1.25f / std::sqrt(1.f + sample * sample * .4f);
    return sample * v.amp;
  }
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
