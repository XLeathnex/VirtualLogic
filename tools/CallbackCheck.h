#pragma once
#include "../app/Playback.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sys/resource.h>
#include <thread>
#include <time.h>
#include <vector>
namespace band::diagnostics {
// Keep scheduler stalls distinct from the callback's CPU cost.
inline double cpuMicros() {
  timespec stamp{};
  if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &stamp) != 0)
    std::abort();
  return 1e6 * double(stamp.tv_sec) + double(stamp.tv_nsec) * .001;
}
inline int callbackCheck(int seconds) {
  using namespace std::chrono;
  if (seconds < 1 || seconds > 1800)
    return 2;
  bool signalOk = true;
  for (int rate : {44100, 48000})
    for (int bs : {64, 128, 256}) {
      auto player = std::make_unique<Playback>();
      auto &p = *player;
      Song s = demo(1);
      s.live = s.jam = true;
      s.keySource = 2;
      s.loop = true;
      s.bpm = 178;
      p.prepare(rate);
      p.update(s, false);
      p.start();
      std::this_thread::sleep_for(milliseconds(50));
      std::vector<double> times, cpu;
      auto capacity = 1 + rate * seconds / bs;
      times.reserve(capacity);
      cpu.reserve(capacity);
      int overCpu = 0;
      float l[256], r[256];
      float *out[] = {l, r};
      auto begin = steady_clock::now();
      double max = 0, energy = 0;
      int interval = -1, silentBlocks = 0, late = 0;
      for (int frame = 0; frame < rate * seconds; frame += bs) {
        int step = frame * 10 / rate;
        if (step != interval) {
          interval = step;
          Input input;
          input.activity = step % 20 < 12 ? 1 : 0;
          input.respond = step % 20 == 12;
          input.melody = 69;
          input.external = parse(step % 40 < 10   ? "Dm9"
                                 : step % 40 < 20 ? "G7"
                                 : step % 40 < 30 ? "Cmaj7"
                                                  : "A7");
          p.context(input);
          if (step % 17 == 0)
            p.command(Fill);
          if (step % 32 == 3)
            p.command(Next);
          if (step % 31 == 1)
            p.command(Build);
          if (step == 63 || step == 149)
            p.command(Break);
          s.blend(.5f + .45f * std::sin(step * .17));
          p.update(s, false);
        }
        const double c = cpuMicros();
        const auto t = steady_clock::now();
        p.audioDeviceIOCallbackWithContext(nullptr, 0, out, 2, bs, {});
        const double us =
            duration<double, std::micro>(steady_clock::now() - t).count();
        cpu.push_back(cpuMicros() - c);
        overCpu += cpu.back() >= 1.e6 * bs / rate;
        times.push_back(us);
        late += us >= 1.e6 * bs / rate;
        float peak = 0;
        for (int k = 0; k < bs; ++k)
          for (auto x : {l[k], r[k]}) {
            if (!std::isfinite(x) || std::abs(x) >= 1)
              return 3;
            peak = std::max(peak, std::abs(x));
            energy += x * x;
          }
        silentBlocks += peak == 0;
        max = std::max(max, double(peak));
        std::this_thread::sleep_until(
            begin + nanoseconds(1000000000LL * (frame + bs) / rate));
      }
      p.stop(true);
      p.audioDeviceIOCallbackWithContext(nullptr, 0, out, 2, bs, {});
      for (int k = 0; k < bs; ++k)
        if (l[k] || r[k])
          return 4;
      if (energy < 1)
        return 5;
      signalOk &= !p.missed && !p.synth.clips && !p.synth.steals;
      std::sort(times.begin(), times.end());
      std::sort(cpu.begin(), cpu.end());
      rusage rss{};
      getrusage(RUSAGE_SELF, &rss);
#if JUCE_MAC
      const long kib = rss.ru_maxrss / 1024;
#else
      const long kib = rss.ru_maxrss;
#endif
      std::cout << rate << " " << bs << " count=" << times.size()
                << " p50_us=" << times[times.size() / 2]
                << " p95_us=" << times[times.size() * 95 / 100]
                << " peak_us=" << times.back()
                << " budget_us=" << 1.e6 * bs / rate << " overBudget=" << late
                << " cpu95_us=" << cpu[cpu.size() * 95 / 100]
                << " cpuMax_us=" << cpu.back() << " overCpu=" << overCpu
                << " missing=" << p.missed << " clips=" << p.synth.clips
                << " stolen=" << p.synth.steals
                << " silentBlocks=" << silentBlocks << " maxLevel=" << max
                << " peakRSS_KiB=" << kib << " panic=ok" << std::endl;
    }

  return signalOk ? 0 : 6;
}
} // namespace band::diagnostics
