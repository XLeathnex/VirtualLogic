#include "Music.h"
namespace band {
namespace {
Part section(int id, const char *name, float density, float energy,
             std::initializer_list<const char *> bars) {
  Part a;
  a.id = id;
  a.name = name;
  a.density = density;
  a.energy = energy;
  for (auto chord : bars) {
    a.cells.push_back(chord);
    a.cells.insert(a.cells.end(), 3, ".");
  }
  return a;
}
// Each line spans the whole section. Notes use sixteenth offsets and MIDI
// pitch.
void line(Part &a, int musician, std::initializer_list<Step> phrase) {
  a.motifs.push_back(
      {a.id * 10 + musician, musician, 0, 0, int(a.cells.size()) * 4, phrase});
}
void leuchtspur(Song &s) {
  s.bpm = 86;
  s.style = 1 << 1;
  s.mood = 1 << 2;
  s.p[Density] = .61f;
  s.p[Energy] = .62f;
  s.p[Room] = .43f;
  s.production = 1;
  s.p[Master] = .91f;
  auto verse =
      section(1, "Strophe", .20f, .36f, {"Am", "Fmaj7", "C/E", "Gsus4"});
  verse.cells[14] = "G";
  line(verse, 7,
       {{0, 76, 5, 85},
        {6, 72, 2, 68},
        {8, 71, 3, 66},
        {12, 69, 7, 78},
        {22, 64, 2, 56},
        {24, 69, 3, 70},
        {28, 72, 2, 76},
        {30, 74, 2, 70},
        {32, 76, 6, 87},
        {40, 79, 3, 77},
        {44, 76, 2, 60},
        {46, 74, 6, 74},
        {54, 72, 2, 64},
        {56, 71, 5, 63}});
  auto refrain =
      section(2, "Refrain", .68f, .71f, {"Fmaj7", "C", "G/B", "Am7"});
  line(refrain, 7,
       {{0, 81, 6, 98},
        {6, 79, 2, 76},
        {8, 76, 4, 91},
        {14, 72, 4, 78},
        {20, 74, 2, 72},
        {22, 76, 4, 88},
        {28, 79, 3, 84},
        {32, 74, 7, 87},
        {40, 71, 2, 69},
        {42, 74, 3, 82},
        {46, 72, 7, 93},
        {54, 71, 2, 66},
        {56, 69, 6, 77}});
  auto bridge =
      section(3, "Zwischenspiel", .28f, .38f, {"Dm7", "Am/C", "Fmaj7", "E7"});
  line(bridge, 5,
       {{0, 62, 3, 80},
        {4, 65, 3, 73},
        {8, 69, 6, 87},
        {14, 65, 2, 62},
        {16, 64, 6, 82},
        {24, 60, 3, 76},
        {28, 57, 3, 63},
        {32, 60, 3, 75},
        {36, 64, 3, 74},
        {40, 69, 4, 86},
        {44, 72, 3, 81},
        {48, 71, 5, 76},
        {54, 68, 2, 67},
        {56, 64, 6, 72}});
  line(bridge, 4,
       {{0, 50, 14, 75},
        {16, 52, 10, 68},
        {28, 52, 4, 57},
        {32, 53, 14, 81},
        {48, 56, 15, 86}});
  auto solo = section(4, "Cello", .43f, .52f, {"Am", "Em/G", "Fmaj7", "Gsus4"});
  solo.cells[14] = "G";
  line(solo, 4,
       {{0, 64, 6, 97},
        {6, 60, 2, 77},
        {8, 59, 3, 80},
        {11, 57, 5, 89},
        {16, 55, 7, 86},
        {24, 59, 4, 76},
        {28, 64, 4, 85},
        {32, 65, 10, 97},
        {42, 64, 3, 74},
        {45, 60, 3, 81},
        {48, 62, 6, 92},
        {54, 60, 2, 78},
        {56, 59, 7, 84}});
  auto end = section(5, "Coda", .21f, .31f, {"Dm7", "E7", "Amadd9"});
  line(end, 7,
       {{0, 65, 5, 73},
        {6, 69, 3, 69},
        {10, 72, 4, 70},
        {16, 71, 6, 73},
        {24, 68, 3, 62},
        {28, 71, 2, 56},
        {32, 69, 14, 76},
        {34, 76, 12, 57}});
  auto second =
      section(6, "Strophe II", .54f, .56f, {"Am7", "Fmaj7", "C/E", "G"});
  line(second, 7,
       {{0, 76, 5, 88},
        {6, 72, 2, 73},
        {8, 71, 3, 68},
        {12, 69, 7, 82},
        {22, 72, 2, 62},
        {24, 76, 3, 77},
        {28, 77, 2, 81},
        {30, 76, 2, 77},
        {32, 72, 5, 87},
        {40, 67, 3, 73},
        {44, 72, 2, 77},
        {46, 74, 6, 86},
        {54, 76, 2, 69},
        {56, 79, 5, 81}});
  auto last = section(7, "Refrain II", .79f, .8f, {"Fmaj7", "C/E", "G", "Am7"});
  line(last, 7,
       {{0, 81, 6, 105},
        {6, 79, 2, 85},
        {8, 76, 4, 91},
        {14, 72, 4, 77},
        {20, 74, 2, 76},
        {22, 76, 4, 89},
        {28, 79, 3, 86},
        {32, 83, 6, 96},
        {38, 81, 2, 76},
        {40, 79, 4, 88},
        {46, 76, 7, 94},
        {54, 74, 2, 76},
        {56, 72, 4, 85},
        {60, 69, 3, 69}});
  s.parts = {verse, refrain, bridge, solo, end, second, last};
  s.order = {1, 2, 6, 2, 3, 4, 7, 5};
}
void nachtfahrt(Song &s) {
  s.title = "Nachtfahrt";
  s.bpm = 108;
  s.key = 2;
  s.id = 2;
  s.style = 1 << 10;
  s.mood = 1 << 9;
  s.seed = 71;
  s.p[Energy] = .69f;
  s.p[Density] = .64f;
  s.p[Room] = .22f;
  s.production = 3;
  s.players[4].volume = .39f;
  s.players[6].volume = .74f;
  s.players[1].volume = .97f;
  s.players[0].volume = .83f;
  s.players[4].sound = 10;
  s.players[4].pan = .79f;
  s.players[6].sound = 10;
  s.players[2].pan = .23f;
  s.players[3].activity = 0;
  s.players[5].activity = 0;
  auto head = section(1, "Riff", .50f, .58f, {"Dm9", "G9", "Dm9", "G9"});
  line(head, 7,
       {{0, 69, 2, 103},
        {3, 72, 1, 86},
        {6, 74, 3, 110},
        {10, 72, 1, 83},
        {12, 69, 2, 90},
        {15, 67, 4, 99},
        {22, 65, 1, 75},
        {23, 67, 2, 93},
        {26, 71, 2, 87},
        {30, 69, 1, 68},
        {32, 69, 2, 101},
        {35, 72, 1, 81},
        {38, 74, 3, 108},
        {42, 72, 1, 86},
        {44, 69, 2, 91},
        {47, 67, 3, 96},
        {54, 71, 2, 89},
        {57, 74, 1, 80},
        {59, 76, 3, 97}});
  // The octave pickup and short fifth anticipate the kit's second kick.
  line(head, 1,
       {{0, 38, 5, 106},
        {6, 45, 2, 84},
        {9, 50, 2, 98},
        {12, 48, 2, 87},
        {15, 43, 5, 108},
        {22, 43, 2, 93},
        {25, 41, 2, 84},
        {28, 38, 2, 91},
        {30, 36, 1, 69},
        {32, 38, 5, 106},
        {38, 45, 2, 86},
        {41, 50, 2, 103},
        {44, 48, 2, 87},
        {47, 43, 5, 106},
        {54, 43, 2, 89},
        {57, 47, 2, 85},
        {60, 48, 2, 91},
        {62, 49, 1, 67}});
  auto lift = section(2, "Aufgang", .64f, .69f, {"Bbmaj7", "C9", "Am7", "Dm9"});
  line(lift, 7,
       {{0, 77, 5, 109},
        {6, 76, 1, 78},
        {7, 77, 2, 94},
        {10, 74, 3, 86},
        {15, 72, 5, 104},
        {22, 70, 2, 84},
        {26, 67, 2, 87},
        {29, 70, 2, 93},
        {32, 69, 4, 97},
        {38, 72, 2, 82},
        {41, 76, 2, 102},
        {45, 72, 1, 77},
        {47, 74, 5, 107},
        {54, 69, 2, 88},
        {58, 65, 2, 86},
        {62, 64, 1, 71}});
  auto middle = section(3, "Break", .25f, .37f, {"Em7b5", "A7", "Dm9", "Dm9"});
  line(middle, 3,
       {{0, 55, 4, 80},  {0, 58, 4, 83},  {0, 62, 4, 92},  {6, 67, 2, 79},
        {10, 70, 2, 88}, {14, 74, 1, 82}, {16, 73, 4, 97}, {16, 67, 4, 82},
        {22, 69, 2, 71}, {25, 67, 1, 64}, {27, 64, 2, 85}, {30, 61, 1, 63},
        {32, 62, 5, 91}, {32, 65, 5, 79}, {32, 72, 5, 82}, {39, 69, 2, 74},
        {42, 72, 2, 84}, {46, 76, 3, 91}, {52, 77, 2, 84}, {55, 76, 1, 74},
        {58, 72, 2, 86}});
  auto end = section(4, "Schluss", .55f, .61f, {"Bbmaj7", "A7", "Dm9"});
  line(end, 7,
       {{0, 77, 5, 100},
        {6, 74, 3, 86},
        {10, 70, 2, 91},
        {15, 69, 4, 103},
        {22, 67, 1, 78},
        {24, 64, 2, 88},
        {27, 61, 2, 80},
        {30, 64, 1, 73},
        {32, 62, 10, 106}});
  auto answer = section(5, "Antwort", .48f, .48f, {"Dm9", "G9", "Dm9", "G9"});
  line(answer, 7,
       {{0, 69, 2, 98},
        {3, 72, 1, 77},
        {6, 74, 5, 104},
        {15, 76, 3, 95},
        {21, 74, 1, 76},
        {22, 71, 3, 88},
        {26, 67, 2, 83},
        {30, 65, 1, 70},
        {32, 64, 3, 87},
        {38, 65, 2, 95},
        {41, 69, 2, 94},
        {46, 72, 2, 81},
        {48, 71, 5, 90},
        {56, 67, 2, 84},
        {59, 69, 1, 73},
        {62, 74, 2, 94}});
  auto turn = section(6, "Dialog", .43f, .51f, {"Dm9", "G9", "Fmaj7", "E7"});
  line(turn, 7,
       {{0, 69, 2, 101},
        {3, 72, 1, 81},
        {6, 74, 3, 104},
        {10, 72, 1, 80},
        {12, 69, 2, 91},
        {15, 67, 4, 99},
        {32, 69, 2, 91},
        {35, 72, 1, 79},
        {38, 76, 4, 102},
        {45, 72, 1, 86},
        {47, 71, 5, 92}});
  line(turn, 3,
       {{0, 53, 4, 89},
        {0, 60, 4, 79},
        {0, 64, 4, 86},
        {16, 53, 3, 73},
        {16, 59, 3, 85},
        {22, 71, 1, 91},
        {24, 74, 2, 84},
        {27, 76, 1, 83},
        {30, 74, 2, 77},
        {32, 53, 4, 81},
        {32, 57, 4, 78},
        {32, 64, 4, 88},
        {48, 56, 4, 79},
        {48, 62, 4, 80},
        {54, 68, 1, 86},
        {56, 71, 2, 87},
        {59, 74, 1, 94},
        {62, 76, 2, 79}});
  s.parts = {head, lift, middle, end, answer, turn};
  s.order = {1, 5, 2, 6, 3, 2, 1, 4};
}
} // namespace
Song demo(int index) {
  Song s;
  for (int i = 0; i < 7; ++i)
    s.players.push_back(player(i + 1, i));
  s.p[Human] = .69f;
  s.p[Master] = .81f;
  const float levels[] = {.75f, .86f, .50f, .42f, .49f, .08f, .92f};
  for (int i = 0; i < 7; ++i)
    s.players[i].volume = levels[i];
  s.players[6].sound = 2;
  s.players[6].pan = .53f;
  s.players[2].pan = .38f;
  s.players[4].pan = .23f;
  s.players[3].pan = .75f;
  if (index)
    nachtfahrt(s);
  else
    leuchtspur(s);
  s.store(0);
  s.store(1);
  s.scenes[0].p[Density] = .32f;
  s.scenes[1].p[Density] = .96f;
  s.scenes[1].p[Energy] = .9f;
  s.scenes[1].p[Creative] = .84f;
  s.scenes[1].p[Emotion] = .87f;
  for (int i = 3; i < 7; ++i)
    s.scenes[0].activity[i] = s.scenes[0].level[i] = 0;
  return s;
}
} // namespace band
