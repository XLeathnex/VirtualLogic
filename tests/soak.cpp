#include "Sound.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace band;
// Render as quickly as the CPU permits. No device or wall-clock guarantees.
int main(int argc, char **argv) {
  int seconds = argc > 1 ? std::atoi(argv[1]) : 5;
  for (int rate : {44100, 48000})
    for (int block : {64, 128, 256}) {
      Song s = demo();
      Synth synth;
      synth.prepare(rate);
      Planner a;
      double remaining = 0, sum = 0;
      int frames = 0;
      float l[256], r[256], maximum = 0;
      auto begin = std::chrono::steady_clock::now();
      while (frames < seconds * rate) {
        if (remaining <= 0) {
          int t = frames / rate;
          if (t % 13 == 3)
            a.director.command(Fill);
          if (t % 19 == 7)
            a.director.command(Build);
          s.blend(.5f + .5f * std::sin(frames / (rate * 3.0)));
          synth.target = mix(s);
          auto pattern = a.plan(s, {});
          double duration = rate * 15. / s.bpm;
          for (int i = 0; i < pattern.count; ++i)
            synth.noteOn(pattern.hits[i], duration);
          remaining += duration;
        }
        int count = std::min(block, int(std::ceil(remaining)));
        synth.render(l, r, count);
        for (int i = 0; i < count; ++i)
          for (float x : {l[i], r[i]}) {
            if (!std::isfinite(x) || std::abs(x) >= 1)
              return 1;
            sum += x * x;
            maximum = std::max(maximum, std::abs(x));
          }
        frames += count;
        remaining -= count;
      }
      if (sum < 1)
        return 2;
      std::cout << rate << " / " << block << " / " << frames
                << " frames / peak " << maximum << " / over " << synth.clips
                << " / steals " << synth.steals << " / elapsed "
                << std::chrono::duration<double>(
                       std::chrono::steady_clock::now() - begin)
                       .count()
                << std::endl;
    }
}
