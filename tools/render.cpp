#include "Sound.h"
#include <fstream>
#include <iostream>
using namespace band;
int main(int argc, char **argv) {
  if (argc < 2)
    return 2;
  Song s = demo(argc > 2 && string(argv[2]) == "2");
  if (argc > 2 && string(argv[2]) != "2" && string(argv[2]) != "1") {
    std::ifstream in(argv[2]);
    if (!in || !load(string(std::istreambuf_iterator<char>(in), {}), s))
      return 3;
  }
  if (argc > 3) {
    std::ofstream project(argv[3]);
    project << save(s);
    if (!project)
      return 4;
  }
  std::ofstream out(argv[1], std::ios::binary);
  auto num = [&](uint32_t x, int n = 4) {
    for (int i = 0; i < n; ++i) {
      out.put(char(x & 255));
      x >>= 8;
    }
  };
  int rate = 48000;
  out << "RIFF";
  num(0);
  out << "WAVEfmt ";
  num(16);
  num(1, 2);
  num(2, 2);
  num(rate);
  num(rate * 4);
  num(4, 2);
  num(16, 2);
  out << "data";
  num(0);
  Synth syn;
  syn.prepare(rate);
  syn.target = mix(s);
  s.loop = false;
  Planner planner;
  double samples = rate * 15. / s.bpm;
  int frames = 0;
  float peak = 0;
  double sum = 0;
  auto block = [&](int n) {
    float l[256], r[256];
    while (n > 0) {
      int k = std::min(n, 256);
      syn.render(l, r, k);
      for (int i = 0; i < k; ++i)
        for (float x : {l[i], r[i]}) {
          peak = std::max(peak, std::abs(x));
          sum += x * x;
          num(uint16_t(int16_t(x * 32767)), 2);
        }
      frames += k;
      n -= k;
    }
  };
  for (int step = 1; !planner.finished && frames < rate * 600; ++step) {
    auto p = planner.plan(s, {});
    if (p.silence)
      syn.noteOff(-1);
    for (int i = 0; i < p.count; ++i)
      syn.noteOn(p.hits[i], samples);
    block(int(std::round(samples * step)) - frames);
  }
  if (!planner.finished)
    return 5;
  syn.noteOff(-1);
  block(rate * 2);
  out.seekp(4);
  num(36 + frames * 4);
  out.seekp(40);
  num(frames * 4);
  std::cout << frames << " frames, peak " << peak << ", RMS "
            << std::sqrt(sum / (frames * 2)) << ", clips " << syn.clips
            << ", steals " << syn.steals << '\n';
  return !out || peak < .01f || peak >= 1;
}
