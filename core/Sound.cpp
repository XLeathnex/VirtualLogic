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
  echoL.resize(size_t(.179 * sr));
  echoR.resize(size_t(.239 * sr));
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
  std::fill(echoL.begin(), echoL.end(), 0);
  std::fill(echoR.begin(), echoR.end(), 0);
  master = reverb = 0;
  el = er = 0;
  left = right = 0;
}
void Synth::noteOn(Hit h, double step) {
  if (h.player < 0 || h.player >= N || h.sound < 0 ||
      h.sound >= int(std::size(sounds)) || h.note < 0 || h.note > 127)
    return;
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
  slot->wait = int(step * h.delay);
  slot->end = std::max(1, int(step * h.length));
  slot->gain = h.velocity;
  slot->hz = 440 * std::exp2((h.note - 69) / 12.f) / rate;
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
  } else if (v.age < s.attack * rate)
    v.amp = std::min(1.f, v.amp + 1.f / (s.attack * rate));
  else
    v.amp += (s.sustain - v.amp) * (3.f / (s.decay * rate));
  ++v.age;
  float x = v.phase, y = v.other, f = v.hz, raw = 0;
  float fundamental = sin1(x), h2 = f < .24f ? sin1(x * 2) : 0,
        h3 = f < .16f ? sin1(x * 3) : 0;
  if (v.sound == 1) {
    v.noise = v.noise * 1664525u + 1013904223u;
    float noise = float(v.noise >> 8) / 8388608 - 1;
    if (v.note < 38) {
      f = (49 + 109 * v.impact * v.impact) / rate;
      raw = 2.3f * fundamental + .18f * noise * v.impact * v.impact;
    } else if (v.note < 42) {
      f = 186 / rate;
      raw = noise + .63f * fundamental;
    } else {
      raw = .53f * (noise - v.filter) * v.impact;
      v.filter = noise;
    }
  } else {
    float bright = s.brightness * (.47f + v.gain * .53f);
    raw = .66f * fundamental + .34f * sin1(y) + bright * (h2 + .53f * h3);
    if (v.sound == 2 || v.sound == 4)
      raw += (v.sound == 2 ? .29f : .49f) * v.impact * sin1(x * 4.01f);
    if (v.sound == 3 || v.sound == 7)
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
  float peaks[N]{}, pl = 0, pr = 0;
  for (int j = 0; j < n; ++j) {
    float channels[N]{};
    for (auto &v : voices)
      if (v.player >= 0) {
        int i = v.player;
        channels[i] += sample(v);
      }
    float a = 0, b = 0;
    for (int i = 0; i < N; ++i) {
      gainL[i] += (target.left[i] - gainL[i]) * smooth;
      gainR[i] += (target.right[i] - gainR[i]) * smooth;
      float x = .23f * channels[i];
      peaks[i] = std::max(peaks[i], std::abs(x) * std::max(gainL[i], gainR[i]));
      a += x * gainL[i];
      b += x * gainR[i];
    }
    master += (target.master - master) * smooth;
    reverb +=
        ((target.room + (target.colour == 5 ? .28f : 0)) - reverb) * smooth;
    float dl = echoL[el], dr = echoR[er];
    echoL[el] = a + .41f * dr;
    echoR[er] = b + .43f * dl;
    if (++el == int(echoL.size()))
      el = 0;
    if (++er == int(echoR.size()))
      er = 0;
    float gain = master * (target.colour == 6 ? 2.45f : 1.47f);
    auto limit = [&](float x) {
      x *= gain;
      if (std::abs(x) > 1)
        ++clips;
      return x / std::sqrt(1.05f + x * x);
    };
    l[j] = limit(a + reverb * dr);
    r[j] = limit(b + reverb * dl);
    pl = std::max(pl, std::abs(l[j]));
    pr = std::max(pr, std::abs(r[j]));
  }
  for (int i = 0; i < N; ++i)
    peak[i].store(peaks[i], std::memory_order_relaxed);
  left = pl;
  right = pr;
}
} // namespace band
