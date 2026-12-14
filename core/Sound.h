#pragma once
#include "Bank.h"
#include "Music.h"
#include "Room.h"
#include <atomic>
namespace band {
struct VoiceSpec {
  const char *id;
  const char *name;
  float attack, decay, sustain, release, detune, brightness;
};
inline constexpr VoiceSpec sounds[] = {
    {"sub", "E-Bass", .006f, .21f, .54f, .07f, .001f, .18f},
    {"kit", "Studio Kit", .001f, .16f, .0f, .075f, 0, .03f},
    {"felt", "Flügel", .004f, .39f, .08f, .42f, .002f, .24f},
    {"cello", "Cello", .09f, .33f, .83f, .51f, .003f, .58f},
    {"steel", "Archtop", .002f, .2f, .08f, .26f, .001f, .65f},
    {"haze", "Abendlicht", .18f, .65f, .73f, .42f, .005f, .17f},
    {"reed", "Klarinette", .024f, .13f, .64f, .11f, .001f, .28f},
    {"bow", "Violine", .036f, .27f, .64f, .15f, .004f, .72f},
    {"choir", "Kammerchor", .14f, .38f, .76f, .37f, .006f, .33f},
    {"fm", "Glas / FM", .007f, .5f, .14f, .23f, .001f, .48f},
    {"amp", "E-Gitarre", .001f, .2f, .08f, .13f, .001f, .5f}};
constexpr int voiceCount = 96;
struct Backend {
  virtual void prepare(double) = 0;
  virtual void noteOn(Hit, double) = 0;
  virtual void noteOff(int) = 0;
  virtual void render(float *, float *, int) = 0;
  virtual void reset() = 0;
  virtual ~Backend() = default;
};
struct Mix {
  float left[N]{}, right[N]{}, master = .7f, room = .2f, width = .8f;
  int colour = 0;
};
Mix mix(const Song &, bool muted = false);
class Synth final : public Backend {
  struct Voice {
    int player = -1, note = 0, sound = 0, wait = 0, age = 0, end = 0;
    float phase = 0, other = 0, hz = 0, amp = 0, gain = 0, filter = 0, tail = 0,
          impact = 1;
    studio::Reader reader;
  };
  Voice voices[voiceCount]{};
  float sine[4096]{}, gainL[N]{}, gainR[N]{};
  StudioRoom room;
  unsigned takes[N][128]{};
  float rate = 48000, smooth = 0, master = 0, reverb = 0;
  bool fresh = true;
  float envelope = 0, recover = 0;
  float sample(Voice &);
  float sin1(float phase) const { return sine[int((phase + 8) * 4096) & 4095]; }

public:
  Mix target;
  std::atomic<float> peak[N]{}, left{0}, right{0};
  std::atomic<unsigned> steals{0}, clips{0};
  void prepare(double) override;
  void reset() override;
  void noteOn(Hit, double) override;
  void noteOff(int) override;
  void play(const Pattern &, double);
  void render(float *, float *, int) override;
};
} // namespace band
