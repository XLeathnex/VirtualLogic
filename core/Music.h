#pragma once
#include "Vmp.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace band {
constexpr int N = 24;
using std::string;
enum Param {
  Density,
  Energy,
  Interaction,
  Creative,
  Odd,
  Loyalty,
  Freedom,
  Variation,
  Complexity,
  Motion,
  Human,
  Phrasing,
  Dynamics,
  Activity,
  Emotion,
  Space,
  Width,
  Room,
  Master,
  Count
};
using Values = std::array<float, Count>;
inline constexpr const char *names[] = {
    "Dichte",    "Energie",       "Interaktion", "Originalität", "Weirdness",
    "Stiltreue", "Improvisation", "Variation",   "Komplexität",  "Bewegung",
    "Humanize",  "Phrasen",       "Dynamik",     "Aktivität",    "Emotion",
    "Freiraum",  "Breite",        "Raum",        "Master"};
enum Role { Bass, Kit, Keys, Strings, Guitar, Pad, Lead };
inline constexpr const char *roles[] = {
    "Bass", "Drums", "Tasten", "Streicher", "Gitarre", "Fläche", "Antwort"};
inline constexpr const char *characters[] = {
    "Zurückhaltend", "Melodisch",     "Virtuos",   "Rhythmisch",
    "Emotional",     "Experimentell", "Klassisch", "Improvisierend"};
inline constexpr const char *moods[] = {
    "Ballade",       "Zart",      "Sehnsucht",     "Romantisch",
    "Melancholisch", "Verträumt", "Mystisch",      "Düster",
    "Meditativ",     "Verspielt", "Euphorisch",    "Episch",
    "Dramatisch",    "Kraftvoll", "Triumphierend", "Treibend"};
inline constexpr const char *feels[] = {"Gerade",     "Swing",    "Shuffle",
                                        "Laid-back",  "Up-tempo", "Half-time",
                                        "Double-time"};
inline constexpr const char *production[] = {
    "Natürlich", "Warm",      "Vintage", "Modern",
    "Breit",     "Cinematic", "Roh",     "Elektronisch"};
inline constexpr const char *keys[] = {"C",  "C#", "D",  "Eb", "E",  "F",
                                       "F#", "G",  "Ab", "A",  "Bb", "B"};
struct Style {
  const char *name;
  unsigned kicks, snare, comp;
  float drive, swing;
};
constexpr int legacyStyleCount = 20;
constexpr int styleCount = 25;
enum StyleId { ChillLounge = 20, ElectroHouse, Techno, HardTechno, Rap };
enum PhrasingStyle {
  FollowSong, LoungePhrasing, RockPhrasing, JazzPhrasing, FolkPhrasing,
  FunkPhrasing, NewWavePhrasing, ElectronicPhrasing, RapPhrasing
};
inline constexpr const char *phrasingStyles[] = {
    "Wie im Song", "Lounge", "Rock", "Jazz", "Folk", "Funk", "New Wave",
    "Elektronisch", "Rap / Hip-Hop"};
enum SoundPalette { ExistingPalette, RockPalette, BalladPalette, JazzPalette,
                    FolkPalette, FunkPalette, NewWavePalette, LoungePalette,
                    HousePalette, TechnoPalette, HardPalette, RapPalette };
inline constexpr const char *soundPalettes[] = {
    "Eigene Auswahl", "Rockband", "Akustische Ballade", "Jazz-Session",
    "Folk / Celtic", "Funk", "New Wave", "Chill-Lounge",
    "Electro-House", "Techno", "Hard Techno", "Rap / Hip-Hop"};
extern const Style styles[styleCount];
struct Chord {
  int root = -1, mask = 0, bass = -1;
  bool operator==(Chord b) const {
    return root == b.root && mask == b.mask && bass == b.bass;
  }
};
Chord parse(string text);
string label(Chord c);
struct Step {
  int start = 0, note = 60, duration = 2, velocity = 90;
};
struct Motif {
  int id = 1, player = 1, mode = 0, transpose = 0, length = 16;
  std::vector<Step> notes;
};
struct Part {
  int id = 1;
  string name = "A";
  int repeats = 1;
  float density = .5f, energy = .5f;
  std::vector<string> cells;
  std::vector<Motif> motifs;
};
struct Player {
  int id = 1, role = 0, sound = 0, character = 0, low = 28, high = 55,
      group = 0;
  float activity = .85f, dynamics = .8f, gate = .68f, volume = .72f, pan = .5f;
  bool mute = false, solo = false;
  int phrasing = FollowSong;
  // Extra touch for generated notes only. Zero keeps the underlying phrasing.
  float timing = 0, accents = 0, humanGate = 0;
  bool keepSound = false;
};
enum Action {
  Play,
  Stop,
  Panic,
  Mute,
  Fill,
  Break,
  Build,
  Answer,
  Next,
  Prev,
  Hold,
  SceneA,
  SceneB,
  ActionCount
};
inline constexpr const char *actions[] = {
    "Start",   "Stopp",  "Panik",  "Stumm",  "Fill",    "Break",  "Aufbau",
    "Antwort", "Weiter", "Zurück", "Halten", "Szene A", "Szene B"};
constexpr int actionBase = 1000, groupBase = 800, morphTarget = 900,
              playerBase = 100;
struct Mapping {
  int kind = 11, channel = 1, number = 11, target = 0, player = 0;
  float min = 0, max = 1, curve = 1;
  bool invert = false, soft = false, toggle = false, falling = false;
  string port;
  float last = -1;
  bool caught = false;
};
struct Scene {
  Values p{};
  std::array<float, N> level{}, activity{};
};
struct Song {
  string title = "Leuchtspur";
  int id = 1, bpm = 102, meter = 0, key = 9, seed = 19, feel = 0,
      production = 0;
  unsigned style = 1, mood = 1;
  bool loop = true, live = false, lockChords = false, jam = false;
  int keySource = 0;
  int soundPalette = ExistingPalette;
  bool lively = false;
  Values p{.68, .64, .65, .42, .18, .72, .44, .53, .42, .51,
           .28, .8,  .68, .72, .6,  .65, .8,  .18, .73};
  std::vector<Player> players;
  std::vector<Part> parts;
  std::vector<int> order;
  std::vector<Mapping> maps;
  Scene scenes[2];
  float morph = 0;
  int beats() const { return meter == 0 ? 4 : meter == 1 ? 3 : 6; }
  int units() const { return meter == 2 ? 2 : 4; }
  int bar() const { return beats() * units(); }
  void store(int index);
  void blend(float x);
  int find(int id) const;
  int slot(int id) const;
};
Player player(int id, int role);
Song demo(int index = 0);
// A preset must never silently discard a motif or a controller target.
bool applyEnsemble(Song &target, const Song &preset);
void applyPlayer(Player &target, const Player &preset);
// Touch only sound IDs of unlocked musicians. Keep routing, roles, IDs, desk
// levels, settings and individual phrasing; no lineup or song replacement.
void applySounds(Song &target, int palette);
void applySound(Player &v, int palette);
void setPlayerSound(Player &v, int sound);
string save(const Song &);
bool load(const string &, Song &);
struct Input {
  Chord external;
  int key = -1, melody = -1, mask = 0;
  float activity = 0, intensity = .5f;
  bool respond = false, keepKey = false;
};
struct Hit {
  int player = 0, sound = 0, note = 0;
  float velocity = 0, delay = 0, length = 0;
};
struct Pattern {
  std::array<Hit, N * 8> hits{};
  int count = 0;
  Chord chord;
  bool silence = false;
  uint32_t release = 0;
  int part = 0, step = 0, position = 0;
};
struct Director {
  bool hold = false, answer = false;
  int move = 0, fill = 0, rest = 0, build = 0;
  void command(int action);
};
class Planner {
  int position = 0, step = 0, repeat = 0, cycle = 0, reply = 0, tonic = -1;
  int last[N]{};
  Chord harmony;

public:
  bool finished = false;
  Director director;
  Pattern plan(const Song &, Input);
  void seek(int index) {
    position = index;
    step = repeat = 0;
    finished = false;
  }
};
inline float unit(float x) { return std::clamp(x, 0.f, 1.f); }
} // namespace band
