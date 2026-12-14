#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

extern "C" const int16_t virtualogicSamples[];
namespace band::studio {
struct Zone {
  int sound, key, layer, take, offset, frames;
  float level, cents;
};
inline constexpr Zone zones[] = {
#include "../assets/studio/zones.inc"
};
static_assert(std::size(zones) == 208);

inline const Zone *select(int patch, int note, float velocity,
                          unsigned serial) {
  if (patch > 4 && patch != 10)
    return nullptr;
  const bool kit = patch == 1;
  const int layer = kit          ? int(velocity >= .62f)
                    : patch == 2 ? int(velocity >= .64f)
                                 : 0;
  const int take = 1 + serial % (kit ? 3 : patch == 2 ? 1 : 2);
  if (kit) {
    switch (note) {
    case 35:
      note = 36;
      break;
    case 40:
      note = 38;
      break;
    case 44:
      note = 42;
      break;
    case 41:
    case 43:
      note = 45;
      break;
    case 47:
    case 50:
      note = 48;
      break;
    case 57:
      note = 49;
      break;
    case 53:
    case 59:
      note = 51;
      break;
    }
  }
  const Zone *best = nullptr;
  int distance = 128;
  for (auto &z : zones) {
    if (patch != z.sound || z.layer != layer || z.take != take)
      continue;
    int d = std::abs(note - z.key);
    if (d < distance) {
      best = &z;
      distance = d;
      if (!d)
        break;
    }
  }
  return best;
}
struct Reader {
  const int16_t *data = nullptr;
  double phase = 0, step = 0;
  int length = 0;
  float tone = 1.f, gain = 1.f;
  void start(const Zone &z, int note, float velocity, double rate) noexcept {
    data = virtualogicSamples + z.offset;
    length = z.frames;
    double shift = z.sound == 1 ? 0. : note - z.key - z.cents * .01;
    step = 32000.0 / rate * std::exp2(shift / 12.);
    phase = 1.;
    gain = z.level;
    // Leave the pick and hammer attacks intact. Softer notes have less edge.
    const float cutoff = z.sound == 1   ? 14500
                         : z.sound == 0 ? 2900 + 2200 * velocity
                                        : 3900 + 8700 * velocity;
    tone = 1.f - std::exp(-6.2831853f * cutoff / float(rate));
  }
  float read() noexcept {
    const auto i = int(phase);
    const auto t = float(phase - i);
    const float a = data[i - 1], b = data[i], c = data[i + 1], d = data[i + 2];
    phase += step;
    // Four-point Hermite interpolation.
    return (b +
            .5f * t *
                (c - a +
                 t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)))) /
           32768.f;
  }
};
} // namespace band::studio
