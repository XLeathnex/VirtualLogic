#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace band {
// Eight damped lines, orthogonal feedback. All storage is allocated in prepare.
class StudioRoom {
  struct Line {
    std::vector<float> memory;
    unsigned cursor = 0;
    float low = 0;
  } lines[8];
  float highPass[2]{}, damping = .4f, bass = .01f;

public:
  void prepare(double rate) {
    constexpr double ms[] = {23.31, 29.67, 33.13, 38.93,
                             42.71, 47.87, 53.27, 61.07};
    for (int i = 0; i < 8; ++i)
      lines[i].memory.resize(1 + unsigned(ms[i] * .001 * rate));
    damping = 1 - std::exp(-24500 / rate);
    bass = 1 - std::exp(-930 / rate);
    reset();
  }
  void reset() {
    highPass[0] = highPass[1] = 0;
    for (auto &line : lines) {
      line.cursor = 0;
      line.low = 0;
      std::fill(line.memory.begin(), line.memory.end(), 0);
    }
  }
  void process(float &left, float &right, float mix) noexcept {
    highPass[0] += bass * (left - highPass[0]);
    highPass[1] += bass * (right - highPass[1]);
    float l = left - highPass[0], r = right - highPass[1], sum = 0;
    for (auto &line : lines) {
      line.low += damping * (line.memory[line.cursor] - line.low);
      if (std::abs(line.low) < 1.e-20f)
        line.low = 0;
      sum += line.low;
    }
    const float send[] = {l, r, -l, r, l, -r, -l, -r};
    for (int k = 0; k < 8; ++k) {
      auto &line = lines[k];
      const float back = (line.low - .25f * sum) * (.62f + .105f * mix);
      line.memory[line.cursor] = send[k] + back;
      if (++line.cursor == line.memory.size())
        line.cursor = 0;
    }
    left += mix * .31f *
            (lines[0].low + lines[3].low - lines[5].low + lines[6].low);
    right += mix * .31f *
             (lines[1].low - lines[2].low + lines[4].low + lines[7].low);
  }
};
} // namespace band
