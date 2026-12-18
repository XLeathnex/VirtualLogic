#include "../tools/CallbackCheck.h"
#include "MidiRxStatus.h"
#include "Playback.h"
#include "Ports.h"
#include "Style.h"
#include <deque>
#include <iostream>
namespace band {
using R = Rectangle<int>;
using Fn = std::function<void()>;
using Str = juce::String;
using List = juce::StringArray;
static Str str(const string &s) { return Str::fromUTF8(s.c_str()); }
static Str helpFor(const Str &name) {
  constexpr const char *parameterHelp[] = {
      "Wie viele Musiker und zusätzliche Anschläge Platz bekommen.",
      "Wie kräftig und rhythmisch dicht die Band spielt.",
      "Wie stark die Band auf Aktivität und Anschlag der Melodie reagiert.",
      "Erlaubt überraschendere Läufe, Sprünge und Zwischenanschläge.",
      "Erlaubt zusätzliche harmonische Farben, etwa die None.",
      "Begrenzt Abweichungen von den ausgewählten Stilprofilen.",
      "Gibt der Band mehr Freiheit für Durchgänge und Antworten.",
      "Verändert die Begleitung bei Wiederholungen derselben Passage.",
      "Bestimmt die Zahl der Stimmen und möglichen Akkorderweiterungen.",
      "Verändert Register und Bewegung zwischen den Grundschlägen.",
      "Variiert Anschlag und Timing der automatisch gespielten Noten.",
      "Bestimmt, wie lange eine Antwort auf die Melodie ausfällt.",
      "Bestimmt, wie stark der Anschlag auf die Melodie reagiert.",
      "Regelt, wie viel vom generierten Spiel ausgedünnt wird.",
      "Verändert den Intensitätsbogen der gespielten Passage.",
      "Lässt der Geige mehr Platz für die eigene Melodie.",
      "Verteilt die Instrumente enger oder breiter im Stereobild.",
      "Mischt die räumliche Hallfahne zur Band.",
      "Regelt den Pegel der gesamten Band am Audioausgang."};
  static_assert(sizeof(parameterHelp) / sizeof(*parameterHelp) == Count);
  for (int i = 0; i < Count; ++i)
    if (name == Str::fromUTF8(names[i]))
      return Str::fromUTF8(parameterHelp[i]);
  struct Hint { const char *name; const char *body; };
  constexpr Hint hints[] = {
      {"Live", "Spielt die Begleitung und reagiert auf die gewählten MIDI-Eingänge."},
      {"Song", "Bearbeitet Form, Akkorde und geschriebene Motive."},
      {"Band", "Wählt Besetzung, Klänge und Spielweise der einzelnen Musiker."},
      {"Mixer", "Mischt die Musiker, stellt Solo und Stumm ein."},
      {"Klang & Stil", "Stellt Stil-Mix, Stimmung und Produktion der Band ein."},
      {"MIDI-Learn", "Verknüpft Pedale und Controller mit Funktionen der Band."},
      {"Geräte", "Wählt Audio und MIDI und zeigt den Eingangstest."},
      {"Panik", "Beendet hängende Töne und leert den Hall."},
      {"Start", "Startet die Band; bei externer Clock auf das Startsignal warten."},
      {"Stopp", "Stoppt die Band und lässt laufende Töne ausklingen."},
      {"Ohne Motive", "Lässt die Band auch an geschriebenen Stellen frei begleiten."},
      {"Mitspielen", "Behält geschriebene Motive bei, auch bei neuen Live-Akkorden."},
      {"Songakkorde schützen", "Behält feste Songakkorde bei. Externe Akkorde füllen offene Zellen."},
      {"Solo", "Schaltet die anderen Musiker stumm, sofern sie nicht ebenfalls auf Solo stehen."},
      {"Mute", "Schaltet diesen Musiker stumm; hat Vorrang vor Solo."},
      {"Pegel", "Regelt die Lautstärke dieses Musikers im internen Mixer."},
      {"Panorama", "Platziert diesen Musiker links oder rechts im Stereobild."},
      {"Externe Clock", "Folgt Start, Stopp und Tempo eines externen MIDI-Taktgebers."},
      {"Verbindungen prüfen", "Sucht die MIDI-Geräte erneut und startet den Audioausgang neu."}};
  for (auto h : hints)
    if (name == Str::fromUTF8(h.name))
      return Str::fromUTF8(h.body);
  return {};
}
template <size_t M> List strings(const char *const (&nameset)[M]) {
  List a;
  for (auto *n : nameset)
    a.add(Str::fromUTF8(n));
  return a;
}
class Studio final : public Component, private Timer {
  StyleSheet theme;
  ScopedMessageBox dialog;
  unsigned previousLoss[5]{};
  // Written/read only on the message thread, after the bounded input queue.
  MidiRxStatus rx[2]{};
  Chord receivedChord;
  bool previouslyOnline = false;
  TooltipWindow tips{this, 550};
  Surface header, body;
  Viewport viewport;
  Surface *surface = &header;
  std::vector<std::unique_ptr<Component>> widgets;
  std::vector<Fn> bindings;
  Song song = demo();
  Playback audio;
  AudioDeviceManager devices;
  Listener listener;
  Port ports[5];
  PropertiesFile prefs;
  std::unique_ptr<FileChooser> chooser;
  std::deque<Song> undo, redo;
  int page = 0, part = 0, selected = 0, beat = 0, grid = 0, editStep = 0,
      mapping = 0, seq = 0, ticks = 0;
  int family = -1;
  bool rebuilding = false, muted = false, learning = false, holding = false,
       answering = false, dirty = false, external = false, offline = false;
  Mapping draft;
  Str notice;
  File project;
  int64_t lastUpdate = 0;
  static PropertiesFile::Options options() {
    PropertiesFile::Options o;
    o.applicationName = "Virtualogic";
    o.filenameSuffix = "settings";
    o.osxLibrarySubFolder = "Application Support";
    o.storageFormat = PropertiesFile::storeAsXML;
    return o;
  }
  template <class T, class... A> T *add(R r, A &&...args) {
    auto p = std::make_unique<T>(std::forward<A>(args)...);
    auto *raw = p.get();
    widgets.push_back(std::move(p));
    surface->addAndMakeVisible(raw);
    raw->setBounds(r);
    return raw;
  }
  Label *text(R r, Str s, float size = 15, Colour col = ink, bool bold = false,
              bool centre = false) {
    auto *l = add<Label>(r);
    l->setText(s, dontSendNotification);
    l->setColour(Label::textColourId, col);
    l->setFont(font(size, bold));
    l->setMinimumHorizontalScale(.8f);
    if (centre)
      l->setJustificationType(Justification::centred);
    return l;
  }
  void watch(R r, std::function<Str()> fn, float size = 15, Colour c = dim,
             bool bold = false) {
    auto *l = text(r, fn(), size, c, bold);
    bindings.push_back([l, fn] {
      auto s = fn();
      if (s != l->getText())
        l->setText(s, dontSendNotification);
    });
  }
  TextButton *button(R r, Str name, Fn cb, bool on = false, Colour c = mint) {
    auto *b = add<TextButton>(r, name);
    b->setTooltip(helpFor(name));
    b->onClick = std::move(cb);
    b->setColour(TextButton::buttonOnColourId, c);
    b->setToggleState(on, dontSendNotification);
    return b;
  }
  void panelAt(R r) { surface->tiles.push_back({r, panel}); }
  ComboBox *choose(R r, const List &items, int value,
                   std::function<void(int)> changed) {
    auto *b = add<ComboBox>(r);
    b->addItemList(items, 1);
    b->setSelectedItemIndex(value, dontSendNotification);
    b->onChange = [b, changed] {
      int i = b->getSelectedItemIndex();
      if (i >= 0)
        changed(i);
    };
    return b;
  }
  TextEditor *entry(R r, Str initial, std::function<void(Str)> commit) {
    auto *e = add<TextEditor>(r);
    e->setMultiLine(false);
    e->setText(initial, false);
    e->setInputRestrictions(512);
    e->onReturnKey = [e, commit] { commit(e->getText().trim()); };
    e->onEscapeKey = [e, initial] { e->setText(initial); };
    e->setTooltip(juce::String::fromUTF8("Mit Eingabetaste übernehmen"));
    return e;
  }
  Slider *slider(R r, Str name, std::function<float()> read,
                 std::function<void(float)> write, int style = 0,
                 Colour colour = mint) {
    if (!style) {
      text(r.removeFromTop(20), name, 14, dim);
    }
    auto *s = add<Slider>(r);
    s->setSliderStyle(style == 1   ? Slider::RotaryHorizontalVerticalDrag
                      : style == 2 ? Slider::LinearVertical
                                   : Slider::LinearHorizontal);
    s->setTextBoxStyle(style == 1   ? Slider::NoTextBox
                       : style == 2 ? Slider::TextBoxBelow
                                    : Slider::TextBoxRight,
                       false, 48, 20);
    s->setRange(0, 100, 1);
    s->setTextValueSuffix("%");
    s->setColour(Slider::trackColourId, colour);
    s->setTooltip(helpFor(name));
    s->setValue(read() * 100, dontSendNotification);
    s->onDragStart = [this] { before(); };
    s->onValueChange = [this, s, write] {
      write(float(s->getValue() * .01));
      changed();
    };
    bindings.push_back([s, read] {
      if (!s->isMouseButtonDown())
        s->setValue(read() * 100, dontSendNotification);
    });
    return s;
  }
  void param(R r, int k, int mode = 0, Colour c = mint) {
    slider(
        r, Str::fromUTF8(names[k]), [this, k] { return song.p[k]; },
        [this, k](float x) { song.p[k] = x; }, mode, c);
  }
  void rebuild() { rebuilding = true; }
  void changed(bool refresh = false) {
    dirty = true;
    audio.update(song, muted);
    if (refresh)
      rebuild();
  }
  void before() {
    if (undo.size() >= 48)
      undo.pop_front();
    undo.push_back(song);
    redo.clear();
  }
  void restore(bool forward) {
    auto &src = forward ? redo : undo;
    auto &dst = forward ? undo : redo;
    if (src.empty())
      return;
    dst.push_back(song);
    song = std::move(src.back());
    src.pop_back();
    changed(true);
  }
  void confirm(Str message, Fn fn) {
    Component::SafePointer<Studio> safe(this);
    dialog = AlertWindow::showScopedAsync(
        MessageBoxOptions{}
            .withIconType(MessageBoxIconType::WarningIcon)
            .withTitle("Virtualogic")
            .withMessage(message)
            .withButton(juce::String::fromUTF8("Bestätigen"), 1)
            .withButton("Abbrechen", 0)
            .withAssociatedComponent(this),
        [safe, fn](int result) {
          if (result == 1 && safe)
            fn();
        });
  }
  void action(int n) {
    if (n == Play) {
      if (!audio.online && !offline) {
        notice = juce::String::fromUTF8("Kein Audioausgang – Geräte prüfen");
        return;
      }
      if (external && !listener.externalRunning) {
        notice = "Warte auf externe MIDI-Clock";
        return;
      }
      audio.start(0, external);
      holding = answering = false;
    } else if (n == Stop || n == Panic) {
      audio.stop(n == Panic);
      holding = answering = false;
      listener.reset();
      audio.root = -1;
      for (auto &m : song.maps) {
        m.caught = false;
        m.last = -1;
      }
    } else if (n == Mute) {
      muted = !muted;
      audio.update(song, muted);
    } else if (n == SceneA || n == SceneB) {
      song.blend(n == SceneB ? 1 : 0);
      changed();
    } else {
      if (n == Hold)
        holding = !holding;
      if (n == Answer)
        answering = !answering;
      audio.command(n);
    }
    notice = Str::fromUTF8(actions[n]);
  }
  void actionButton(R r, int a) {
    auto *b = button(
        r, Str::fromUTF8(actions[a]), [this, a] { action(a); }, a == Panic,
        a == Panic ? red : mint);
    if (a != Panic)
      bindings.push_back([this, b, a] {
        b->setToggleState(
            (a == Play && audio.running) || (a == Hold && holding) ||
                (a == Answer && answering) || (a == Mute && muted),
            dontSendNotification);
      });
  }
  void install(Song next, File f = {}) {
    action(Panic);
    audio.clearMidiRoutes();
    song = std::move(next);
    project = f;
    undo.clear();
    redo.clear();
    part = selected = beat = grid = editStep = seq = 0;
    dirty = false;
    audio.update(song, muted);
    rebuild();
    notice = juce::String::fromUTF8("Geladen · ") + str(song.title);
  }
  void file(bool writing) {
    chooser = std::make_unique<FileChooser>(
        writing ? "Speichern" : juce::String::fromUTF8("Projekt öffnen"),
        project == File()
            ? File::getSpecialLocation(File::userDocumentsDirectory)
            : project,
        "*.vlg");
    auto flags = FileBrowserComponent::canSelectFiles |
                 (writing ? FileBrowserComponent::saveMode |
                                FileBrowserComponent::warnAboutOverwriting
                          : FileBrowserComponent::openMode);
    chooser->launchAsync(flags, [this, writing](const FileChooser &fc) {
      auto f = fc.getResult();
      if (f == File())
        return;
      if (writing) {
        if (!f.hasFileExtension("vlg")) {
          f = f.withFileExtension("vlg");
          if (f.exists()) {
            notice = juce::String::fromUTF8(
                "Datei existiert bereits – Namen mit .vlg wählen");
            return;
          }
        }
        try {
          auto data = save(song);
          TemporaryFile tmp(f);
          if (tmp.getFile().replaceWithData(data.data(), data.size()) &&
              tmp.overwriteTargetFileWithTemporary()) {
            project = f;
            dirty = false;
            notice = juce::String::fromUTF8("Gesichert · ") + f.getFileName();
          } else
            notice = "Schreiben fehlgeschlagen";
        } catch (...) {
          notice = juce::String::fromUTF8("Ungültige Projektdaten");
        }
      } else {
        Song temp;
        if (f.getSize() > 8388608 ||
            !load(f.loadFileAsString().toStdString(), temp)) {
          notice = juce::String::fromUTF8(
              "Ungültiges Projekt – bisheriger Song bleibt erhalten");
          return;
        }
        install(std::move(temp), f);
      }
    });
  }
  void replace(Fn fn) {
    if (dirty)
      confirm(juce::String::fromUTF8("Ungesicherte Änderungen verwerfen?"), fn);
    else
      fn();
  }
  Str inputState(int i) const {
    const auto now = int64_t(Time::getMillisecondCounterHiRes());
    using State = MidiRxStatus::Connection;
    switch (rx[i].connection(ports[i].id.isNotEmpty(), bool(ports[i].device), now)) {
    case State::Off: return "aus";
    case State::Disconnected: return "getrennt";
    case State::Active: return "MIDI aktiv";
    case State::Ready: return "bereit";
    }
    return {};
  }
  Str inputDetails(int i) const {
    const auto &p = ports[i];
    const auto &r = rx[i];
    Str detail = inputState(i) + "   /   " +
                 (p.name.isEmpty() ? Str("kein Port") : p.name) + "   /   " +
                 (p.channel ? "Kanal " + Str(p.channel) : Str::fromUTF8("alle Kanäle"));
    if (!p.device || !r.received)
      return detail;
    constexpr const char *types[] = {"Note aus", "Note an", "Tastendruck",
                                     "Controller", "Programm", "Kanaldruck",
                                     "Pitch Bend"};
    const int kind = r.status >> 4;
    if (kind >= 8 && kind <= 14)
      detail += "   /   zuletzt " + Str(types[kind - 8]) + " (Kanal " +
                Str(r.channel) + ")";
    return detail + Str::fromUTF8("   /   empfangen ") + Str(r.received);
  }
  Str vmpState() const {
    if (!listener.decoder.id.valid())
      return Str::fromUTF8("Standard-MIDI: Diese Version wertet keine zusätzlichen VMP-SysEx-Daten aus.");
    if (!ports[2].device)
      return "Kein VMP-Kontext-Port verbunden.";
    if (!listener.context.fresh(vmp::Hello, int64_t(Time::getMillisecondCounterHiRes())))
      return "Port verbunden, kein aktueller VMP-Kontext.";
    return "VMP 1.0 aktiv. Aktuell empfangene Datentypen:";
  }
  Str vmpDetails() const {
    constexpr vmp::Type types[] = {vmp::Key, vmp::Chord, vmp::Performance,
        vmp::Phrase, vmp::Meter, vmp::Gesture, vmp::Status};
    constexpr const char *labels[] = {"Tonart", "Akkord", "Ausdruck",
        "Phrase", "Takt", "Geste", "Status"};
    List received;
    const auto now = int64_t(Time::getMillisecondCounterHiRes());
    for (size_t i = 0; i < sizeof(types) / sizeof(*types); ++i)
      if (listener.context.fresh(types[i], now))
        received.add(Str::fromUTF8(labels[i]));
    return received.isEmpty() ? "Noch keine aktuellen Kontextdaten."
                              : received.joinIntoString("   /   ");
  }
  void top() {
    surface = &header;
    text({22, 9, 184, 39}, "Virtualogic", 28, ink, true);
    watch(
        {22, 46, 175, 24},
        [this] {
          return str(song.title) + (dirty ? juce::String::fromUTF8("  •") : "");
        },
        14, mint);
    actionButton({211, 19, 78, 40}, Play);
    actionButton({295, 19, 78, 40}, Stop);
    auto *tempo = entry({391, 22, 57, 34}, Str(song.bpm), [this](Str s) {
      if (s != Str(s.getIntValue()) || s.getIntValue() < 30 ||
          s.getIntValue() > 260) {
        notice = "Tempo von 30 bis 260 BPM eingeben";
        rebuild();
        return;
      }
      before();
      song.bpm = jlimit(30, 260, s.getIntValue());
      changed(true);
    });
    tempo->setReadOnly(external);
    bindings.push_back([this, tempo] {
      int bpm = audio.clockBpm.load();
      if (external && tempo->getText() != Str(bpm ? bpm : song.bpm))
        tempo->setText(Str(bpm ? bpm : song.bpm), false);
    });
    text({452, 23, 47, 30}, "BPM", 13, dim, true);
    watch(
        {500, 12, 108, 31},
        [this] {
          return audio.running
                     ? str(label({audio.root, audio.mask, audio.bass}))
                     : Str(keys[song.key]);
        },
        23, amber, true);
    watch(
        {500, 43, 199, 24},
        [this] {
          int pos = audio.position;
          if (pos < 0 || pos >= int(song.order.size()))
            return Str();
          return str(song.parts[song.find(song.order[pos])].name) +
                 juce::String::fromUTF8("   ·   ") +
                 Str(1 + audio.step / song.bar());
        },
        14);
    watch(
        {683, 8, 197, 21},
        [this] {
          return Str(audio.online ? juce::String::fromUTF8("● Audio")
                                  : juce::String::fromUTF8("○ Kein Audio")) +
                 (external ? (listener.externalRunning ? "    MIDI-Clock"
                                                       : "    Clock fehlt")
                           : "    Intern");
        },
        14, mint, true);
    watch({683, 30, 197, 18}, [this] {
      return "Melodie: " + inputState(0);
    }, 13);
    watch({683, 50, 197, 18}, [this] {
      return "Akkorde: " + inputState(1);
    }, 13);
    param({880, 12, 172, 54}, Master);
    actionButton({1064, 19, 95, 40}, Panic);
    const Str titles[] = {"Live",
                          "Song",
                          "Band",
                          "Mixer",
                          "Klang & Stil",
                          "MIDI-Learn",
                          juce::String::fromUTF8("Geräte")};
    for (int i = 0; i < 7; ++i)
      button(
          {22 + i * 122, 86, 116, 36}, titles[i],
          [this, i] {
            page = i;
            viewport.setViewPosition(0, 0);
            rebuild();
          },
          page == i);
    button({909, 86, 106, 36}, juce::String::fromUTF8("Öffnen"),
           [this] { replace([this] { file(false); }); });
    button({1023, 86, 136, 36}, juce::String::fromUTF8("Speichern …"),
           [this] { file(true); });
    watch({19, 727, 718, 27}, [this] { return notice; }, 14, amber);
    watch(
        {744, 727, 416, 27},
        [this] {
          return Str("L  ") + Str(audio.synth.left.load(), 2) + "     R  " +
                 Str(audio.synth.right.load(), 2) + "     Clip  " +
                 Str(audio.synth.clips.load()) + "     Block  " +
                 Str(audio.load.load() * 100, 1) + " %";
        },
        14);
    surface = &body;
  }
  struct Meter final : Component {
    std::atomic<float> &peak;
    float held = 0;
    bool vertical;
    Meter(std::atomic<float> &p, bool vert) : peak(p), vertical(vert) {}
    void tick() {
      float n = std::max(peak.load(), held * .88f);
      if (n < .0001f)
        n = 0;
      if (n != held) {
        held = n;
        repaint();
      }
    }
    void paint(Graphics &g) override {
      auto r = getLocalBounds().toFloat();
      g.setColour(line);
      g.fillRoundedRectangle(r, 3);
      g.setColour(held > .85f ? amber : mint);
      float v = unit((Decibels::gainToDecibels(held) + 54) / 54);
      g.fillRoundedRectangle(vertical ? r.removeFromBottom(r.getHeight() * v)
                                      : r.removeFromLeft(r.getWidth() * v),
                             3);
    }
  };
  void meter(R r, std::atomic<float> &peak, bool vertical = false) {
    auto *m = add<Meter>(r, peak, vertical);
    bindings.push_back([m] { m->tick(); });
  }
  // The timeline uses the same step as synthesis, including meter changes.
  struct Timeline final : Component {
    Studio &studio;
    int position = -1, step = -1;
    explicit Timeline(Studio &s) : studio(s) { tick(); }
    void tick() {
      int now = studio.audio.position, head = studio.audio.step;
      if (position != now || step != head) {
        position = now;
        step = head;
        repaint();
      }
    }
    void paint(Graphics &g) override {
      auto &s = studio.song;
      if (position < 0 || position >= int(s.order.size()))
        return;
      auto &a = s.parts[s.find(s.order[position])];
      int beats = int(a.cells.size());
      int index = jlimit(0, beats - 1, step / s.units());
      g.setFont(font(14, true));
      g.setColour(dim);
      g.drawText("SONGFOLGE    " + Str(position + 1) + " / " +
                     Str(int(s.order.size())),
                 0, 0, getWidth(), 22, Justification::centredLeft);
      g.setFont(font(22, true));
      g.setColour(ink);
      g.drawFittedText(str(a.name), 0, 29, getWidth(), 30,
                       Justification::centredLeft, 1);
      const int bars = (beats + s.beats() - 1) / s.beats();
      const int visible = jmin(16, bars);
      const int current = index / s.beats();
      int start = jlimit(0, bars - visible, current - 7);
      float w = getWidth() / float(visible);
      for (int i = 0; i < visible; ++i) {
        g.setColour(start + i < current    ? mint.withAlpha(.4f)
                    : start + i == current ? mint
                                           : line);
        g.fillRoundedRectangle(i * w, 70.f, w - 4, 7.f, 3.f);
      }
      g.setFont(font(16));
      g.setColour(dim);
      g.drawText("Takt  " + Str(current + 1) + " / " + Str(bars) +
                     "      Beat  " + Str(1 + index % s.beats()),
                 0, 84, getWidth(), 28, Justification::centredLeft);
      int next = position + 1;
      if (next == int(s.order.size()) && s.loop)
        next = 0;
      Str title = next < int(s.order.size())
                      ? str(s.parts[s.find(s.order[next])].name)
                      : Str("Ende");
      g.setColour(amber);
      g.drawFittedText("Danach    " + title, 0, 124, getWidth(), 25,
                       Justification::centredLeft, 1);
    }
  };
  void live() {
    button(
        {267, 16, 234, 34}, juce::String::fromUTF8("Songakkorde schützen"),
        [this] {
          before();
          song.lockChords = !song.lockChords;
          changed(true);
        },
        song.lockChords)
        ->setTooltip(juce::String::fromUTF8(
            "In Live haben feste Akkorde Vorrang. ? bleibt für "
            "externe Akkorde offen."));
    panelAt({0, 0, 782, 320});
    text({21, 13, 220, 34}, "Performance", 22, ink, true);
    choose({516, 16, 244, 34},
           {juce::String::fromUTF8("Song · Arrangement"),
            juce::String::fromUTF8("Live · Mitspielen"),
            juce::String::fromUTF8("Live · Ohne Motive")},
           !song.live ? 0
           : song.jam ? 2
                      : 1,
           [this](int i) {
             before();
             song.live = i != 0;
             song.jam = i == 2;
             changed();
           });
    Colour colours[] = {mint, amber, Colour(0xff83c4ff), violet};
    for (int i = 0; i < 4; ++i) {
      int x = 13 + 190 * i;
      text({x, 70, 181, 24}, Str::fromUTF8(names[i]), 16, colours[i], true,
           true);
      param({x, 101, 181, 160}, i, 1, colours[i]);
    }
    watch(
        {27, 269, 724, 34},
        [this] {
          return Str("Tonart   ") + keys[song.key] + "      /      " +
                 List{"4/4", "3/4", "6/8"}[song.meter] + "      /      " +
                 Str::fromUTF8(feels[song.feel]) + "      /      " +
                 Str::fromUTF8(production[song.production]);
        },
        15);
    panelAt({798, 0, 330, 559});
    text({818, 15, 279, 33}, "Ensemble", 21, ink, true);
    int i = 0;
    for (auto &v : song.players) {
      int y = 66 + int(i / 2) * 39, x = 814 + (i % 2) * 155;
      text({x, y, 149, 23},
           Str(v.id) + "   " + Str::fromUTF8(sounds[v.sound].name), 14,
           v.mute ? dim : ink, true);
      meter({x + 5, y + 26, 134, 5}, audio.synth.peak[v.id - 1]);
      ++i;
    }
    if (i <= 16) {
      auto *timeline = add<Timeline>({820, 388, 286, 155}, *this);
      bindings.push_back([timeline] { timeline->tick(); });
    }
    panelAt({0, 335, 782, 224});
    int order[] = {Fill, Break, Build, Answer, Prev, Next, Hold, Mute};
    for (int j = 0; j < 8; ++j)
      actionButton({20 + j % 4 * 187, 352 + j / 4 * 48, 179, 41}, order[j]);
    actionButton({20, 470, 113, 41}, SceneA);
    slider(
        {145, 460, 482, 55}, juce::String::fromUTF8("Szenen überblenden"),
        [this] { return song.morph; }, [this](float x) { song.blend(x); });
    actionButton({640, 470, 120, 41}, SceneB);
    for (int j = 0; j < 2; ++j)
      button({20 + 620 * j, 519, 120, 29}, juce::String::fromUTF8("Übernehmen"),
             [this, j] {
               before();
               song.store(j);
               notice = Str("Szene ") + (j ? "B" : "A") + " gespeichert";
               changed();
             });
  }
  List players() {
    List l;
    for (auto &v : song.players)
      l.add(Str(v.id) + "   " + Str::fromUTF8(roles[v.role]) +
            juce::String::fromUTF8("  ·  ") +
            Str::fromUTF8(sounds[v.sound].name));
    return l;
  }
  void number(R r, int value, int low, int high,
              std::function<void(int)> callback) {
    entry(r, Str(value), [this, low, high, callback](Str t) {
      int n = t.getIntValue();
      if (n < low || n > high || Str(n) != t) {
        notice = "Wert von " + Str(low) + " bis " + Str(high) + " eingeben";
        rebuild();
        return;
      }
      before();
      callback(n);
      changed(true);
    });
  }
  void partCopy(bool copy) {
    if (song.parts.size() >= 512 || song.order.size() >= 4096)
      return;
    before();
    auto a = copy ? song.parts[part] : Part{};
    int id = 1;
    while (song.find(id) >= 0)
      ++id;
    a.id = id;
    a.name = "Teil " + std::to_string(id);
    if (!copy) {
      a.cells.assign(song.beats() * 4, ".");
      a.cells[0] = keys[song.key];
    }
    song.parts.push_back(a);
    song.order.push_back(id);
    part = int(song.parts.size()) - 1;
    beat = grid = 0;
    changed(true);
  }
  Motif *motif() {
    for (auto &m : song.parts[part].motifs)
      if (m.player == song.players[selected].id)
        return &m;
    return nullptr;
  }
  void put(Motif value) {
    before();
    if (auto *m = motif())
      *m = value;
    else
      song.parts[part].motifs.push_back(value);
    changed(true);
  }
  void songView() {
    auto &a = song.parts[part];
    panelAt({0, 0, 1128, 85});
    text({15, 5, 200, 25}, juce::String::fromUTF8("Titel · Eingabetaste"), 13,
         dim);
    entry({18, 33, 185, 34}, str(song.title), [this](Str t) {
      if (t.isNotEmpty() && t.getNumBytesAsUTF8() <= 128) {
        before();
        song.title = t.toStdString();
        changed(true);
      }
    });
    text({213, 5, 125, 25}, "Tonart", 13, dim);
    choose({218, 33, 85, 34}, strings(keys), song.key, [this](int i) {
      before();
      song.key = i;
      changed();
    });
    text({308, 5, 120, 25}, "Takt", 13, dim);
    choose({313, 33, 85, 34}, {"4/4", "3/4", "6/8"}, song.meter, [this](int i) {
      before();
      song.meter = i;
      changed(true);
    });
    text({404, 5, 100, 25}, "Seed", 13, dim);
    number({409, 33, 95, 34}, song.seed, 1, 99999999,
           [this](int x) { song.seed = x; });
    button(
        {521, 33, 89, 34}, "Loop",
        [this] {
          before();
          song.loop = !song.loop;
          changed(true);
        },
        song.loop);
    auto *undoButton =
        button({630, 33, 107, 34}, juce::String::fromUTF8("Rückgängig"),
               [this] { restore(false); });
    undoButton->setEnabled(!undo.empty());
    auto *redoButton =
        button({745, 33, 83, 34}, "Wieder", [this] { restore(true); });
    redoButton->setEnabled(!redo.empty());
    bindings.push_back([this, undoButton, redoButton] {
      undoButton->setEnabled(!undo.empty());
      redoButton->setEnabled(!redo.empty());
    });
    for (int i = 0; i < 2; ++i)
      button({846 + 136 * i, 33, 129, 34}, i ? "Nachtfahrt" : "Leuchtspur",
             [this, i] { replace([this, i] { install(demo(i)); }); });
    panelAt({0, 100, 1128, 284});
    List parts;
    for (auto &v : song.parts)
      parts.add(str(v.name));
    choose({17, 115, 157, 34}, parts, part, [this](int i) {
      part = i;
      beat = grid = 0;
      rebuild();
    });
    entry({184, 115, 147, 34}, str(a.name), [this](Str x) {
      if (x.isNotEmpty() && x.getNumBytesAsUTF8() <= 128) {
        before();
        song.parts[part].name = x.toStdString();
        changed(true);
      }
    });
    button({343, 115, 81, 34}, "+ Teil", [this] { partCopy(false); });
    button({434, 115, 102, 34}, "Kopieren", [this] { partCopy(true); });
    button({547, 115, 99, 34}, juce::String::fromUTF8("Löschen"), [this] {
      confirm("Teil und alle Verweise entfernen?", [this] {
        before();
        auto id = song.parts[part].id;
        song.parts.erase(song.parts.begin() + part);
        auto &o = song.order;
        o.erase(std::remove(o.begin(), o.end(), id), o.end());
        if (o.empty())
          o.push_back(song.parts[0].id);
        part = grid = beat = 0;
        changed(true);
      });
    })->setEnabled(song.parts.size() > 1);
    text({655, 115, 93, 34}, "Wiederhol.", 13, dim);
    number({750, 115, 54, 34}, a.repeats, 1, 128,
           [this](int x) { song.parts[part].repeats = x; });
    text({810, 115, 76, 34}, "Beats", 14, dim);
    entry({877, 115, 72, 34}, Str(int(a.cells.size())), [this](Str t) {
      int n = t.getIntValue();
      rebuild();
      if (n < 1 || n > 4096 || t != Str(n)) {
        notice = "1 bis 4096 Beats eingeben";
        return;
      }
      auto resizePart = [this, n] {
        before();
        song.parts[part].cells.resize(n, ".");
        changed(true);
      };
      if (n < int(song.parts[part].cells.size()))
        confirm("Teil auf " + Str(n) +
                    " Beats begrenzen und folgende Akkorde entfernen?",
                resizePart);
      else
        resizePart();
    });
    button({958, 115, 68, 34}, juce::String::fromUTF8("‹"), [this] {
      grid -= 16;
      rebuild();
    })->setEnabled(grid > 0);
    button({1034, 115, 75, 34}, juce::String::fromUTF8("›"), [this] {
      grid += 16;
      rebuild();
    })->setEnabled(grid + 16 < int(a.cells.size()));
    int beats = song.beats();
    for (int i = grid; i < std::min(grid + 16, int(a.cells.size())); ++i) {
      int x = 17 + (i - grid) % 8 * 137, y = 158 + (i - grid) / 8 * 59;
      text({x, y, 120, 19}, Str(i / beats + 1) + "  /  " + Str(i % beats + 1),
           12, i % beats == 0 ? mint : dim);
      auto *b = button(
          {x, y + 20, 130, 34}, str(a.cells[i]),
          [this, i] {
            beat = i;
            rebuild();
          },
          i == beat);
      bindings.push_back([this, b, i] {
        int p = audio.position;
        bool here = audio.running && p >= 0 && p < int(song.order.size()) &&
                    song.find(song.order[p]) == part &&
                    audio.step / song.units() == i;
        b->setColour(TextButton::buttonOnColourId, here ? amber : mint);
        b->setToggleState(here || i == beat, dontSendNotification);
      });
    }
    entry({18, 292, 130, 34}, str(a.cells[beat]), [this](Str t) {
      auto value = t.toStdString();
      if (value.size() > 16 ||
          (value != "." && value != "?" && parse(value).root == -1)) {
        notice = "Akkord unbekannt";
        return;
      }
      before();
      song.parts[part].cells[beat] = value;
      changed(true);
    });
    text({155, 288, 457, 42},
         juce::String::fromUTF8("Akkord ↵     Am7 / C / G/B    ·    . halten   "
                                " ·    - Pause    ·    "
                                "? offen"),
         14, dim);
    slider(
        {624, 278, 222, 53}, "Teildichte",
        [this] { return song.parts[part].density; },
        [this](float v) { song.parts[part].density = v; });
    slider(
        {863, 278, 239, 53}, "Teilenergie",
        [this] { return song.parts[part].energy; },
        [this](float v) { song.parts[part].energy = v; });
    List sequence;
    for (int id : song.order)
      sequence.add(Str(sequence.size() + 1) + "   " +
                   str(song.parts[song.find(id)].name));
    text({15, 337, 80, 31}, "Folge", 15, mint, true);
    choose({91, 337, 265, 32}, sequence, seq, [this](int i) {
      seq = i;
      part = song.find(song.order[seq]);
      beat = grid = 0;
      rebuild();
    });
    button({369, 337, 131, 32}, juce::String::fromUTF8("Teil einfügen"),
           [this] {
             before();
             song.order.insert(song.order.begin() + seq + 1,
                               song.parts[part].id);
             ++seq;
             changed(true);
           })
        ->setEnabled(song.order.size() < 4096);
    for (int j : {-1, 1})
      button({j < 0 ? 510 : 615, 337, 96, 32},
             j < 0 ? juce::String::fromUTF8("Früher")
                   : juce::String::fromUTF8("Später"),
             [this, j] {
               before();
               std::swap(song.order[seq], song.order[seq + j]);
               seq += j;
               changed(true);
             })
          ->setEnabled(seq + j >= 0 && seq + j < int(song.order.size()));
    button({721, 337, 122, 32}, "Entfernen", [this] {
      before();
      song.order.erase(song.order.begin() + seq);
      changed(true);
    })->setEnabled(song.order.size() > 1);
    button({856, 337, 245, 32}, "Ab hier starten", [this] {
      if (!external && audio.online) {
        holding = answering = false;
        audio.start(seq);
      } else if (!audio.online)
        notice = "Kein Audioausgang";
      else
        notice = "Externe Clock ist aktiv";
    });
    panelAt({0, 398, 1128, 160});
    text({14, 410, 111, 32}, "Motiv", 19, ink, true);
    choose({119, 410, 265, 32}, players(), selected, [this](int i) {
      selected = i;
      editStep = 0;
      rebuild();
    });
    button({393, 410, 142, 32}, "MIDI-Import", [this] {
      chooser =
          std::make_unique<FileChooser>("MIDI-Motiv", File(), "*.mid;*.midi");
      chooser->launchAsync(
          FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
          [this](const FileChooser &c) {
            if (c.getResult() == File())
              return;
            Motif m;
            m.player = m.id = song.players[selected].id;
            if (!importMotif(c.getResult(), m)) {
              notice = juce::String::fromUTF8(
                  "Keine gültigen MIDI-Noten mit PPQ-Zeitbasis");
              return;
            }
            confirm("Motiv mit " + Str(int(m.notes.size())) +
                        juce::String::fromUTF8(" Noten übernehmen?"),
                    [this, m] { put(m); });
          });
    });
    auto *m = motif();
    if (!m) {
      button({547, 410, 166, 32}, "+ Step-Motiv", [this] {
        Motif m;
        m.id = m.player = song.players[selected].id;
        m.notes.push_back({});
        put(m);
      });
      text({16, 467, 1050, 50},
           juce::String::fromUTF8(
               "Die Rolle spielt frei. Für ein festes Motiv eine MIDI-Datei "
               "importieren oder Schritte im Sechzehntelraster anlegen."),
           15, dim);
      return;
    }
    choose({548, 410, 160, 32}, {"Fix", "Variieren", "Entwickeln"}, m->mode,
           [this](int i) {
             before();
             motif()->mode = i;
             changed();
           });
    button(
        {717, 410, 159, 32}, "Transponieren",
        [this] {
          before();
          motif()->transpose = !motif()->transpose;
          changed(true);
        },
        m->transpose);
    button({886, 410, 218, 32}, "Motiv entfernen", [this] {
      confirm(juce::String::fromUTF8("Motiv löschen?"), [this] {
        before();
        auto &v = song.parts[part].motifs;
        auto *p = motif();
        v.erase(v.begin() + (p - v.data()));
        changed(true);
      });
    });
    editStep = jlimit(0, int(m->notes.size()) - 1, editStep);
    auto &n = m->notes[editStep];
    List steps;
    for (auto &v : m->notes)
      steps.add(Str(steps.size() + 1) + juce::String::fromUTF8("  ·  ") +
                Str(v.note));
    text({13, 455, 150, 22}, "Schritt", 14, dim);
    choose({17, 483, 128, 34}, steps, editStep, [this](int i) {
      editStep = i;
      rebuild();
    });
    auto field = [&](int i, Str name, int value, int lo, int hi,
                     std::function<void(int)> fn) {
      text({153 + i * 122, 455, 119, 22}, name, 14, dim);
      number({158 + i * 122, 483, 104, 34}, value, lo, hi, fn);
    };
    field(0, "Start ab 0", n.start, 0, m->length - 1,
          [this](int x) { motif()->notes[editStep].start = x; });
    field(1, "MIDI-Note", n.note, 0, 127,
          [this](int x) { motif()->notes[editStep].note = x; });
    field(2, "Dauer", n.duration, 1, 16384,
          [this](int x) { motif()->notes[editStep].duration = x; });
    field(3, "Velocity", n.velocity, 1, 127,
          [this](int x) { motif()->notes[editStep].velocity = x; });
    int min = 1;
    for (auto &v : m->notes)
      min = std::max(min, v.start + 1);
    field(4, juce::String::fromUTF8("Looplänge"), m->length, min, 16384,
          [this](int x) { motif()->length = x; });
    button({772, 483, 111, 34}, "+ Schritt", [this] {
      before();
      auto *m = motif();
      auto x = m->notes[editStep];
      x.start = (x.start + x.duration) % m->length;
      m->notes.push_back(x);
      editStep = int(m->notes.size()) - 1;
      changed(true);
    })->setEnabled(m->notes.size() < 4096);
    button({893, 483, 92, 34}, juce::String::fromUTF8("Löschen"), [this] {
      before();
      auto &v = motif()->notes;
      v.erase(v.begin() + editStep);
      changed(true);
    })->setEnabled(m->notes.size() > 1);
    List targets;
    std::vector<int> available;
    for (auto &v : song.players)
      if (std::none_of(a.motifs.begin(), a.motifs.end(),
                       [&](auto &x) { return x.player == v.id; })) {
        targets.add("An " + Str(v.id));
        available.push_back(v.id);
      }
    choose({995, 483, 110, 34}, targets, -1, [this, available](int i) {
      before();
      motif()->player = available[i];
      selected = song.slot(available[i]);
      changed(true);
    })->setTextWhenNothingSelected(juce::String::fromUTF8("Ziel …"));
  }
  List library() {
    List l;
    for (auto &s : sounds)
      l.add(Str::fromUTF8(s.name));
    return l;
  }
  void addPlayer(int role) {
    if (song.players.size() >= N)
      return;
    before();
    int id = 1;
    while (song.slot(id) >= 0)
      ++id;
    Player p = role < 0 ? song.players[selected] : player(id, role);
    if (role >= 0)
      applySound(p, song.soundPalette);
    p.id = id;
    song.players.push_back(p);
    selected = int(song.players.size()) - 1;
    for (auto &s : song.scenes) {
      s.activity[id - 1] = p.activity;
      s.level[id - 1] = p.volume;
    }
    changed(true);
  }
  void remove() {
    if (song.players.size() <= 1)
      return;
    confirm("Musiker samt Motiven und Zuordnungen entfernen?", [this] {
      before();
      int id = song.players[selected].id;
      for (auto &a : song.parts) {
        auto &v = a.motifs;
        v.erase(std::remove_if(v.begin(), v.end(),
                               [&](auto &m) { return m.player == id; }),
                v.end());
      }
      auto &v = song.maps;
      v.erase(std::remove_if(v.begin(), v.end(),
                             [&](auto &m) { return m.player == id; }),
              v.end());
      song.players.erase(song.players.begin() + selected);
      selected = 0;
      changed(true);
    });
  }
  void presetButtons(int x, int y, bool ensemble) {
    Str key = ensemble ? "ensemblePreset" : "playerPreset";
    Str label = ensemble ? "Band" : "Klang";
    button({x, y, 149, 34}, label + " sichern", [this, key, ensemble, label] {
      auto write = [this, key, ensemble, label] {
        auto preset = demo();
        preset.parts.resize(1);
        preset.order = {preset.parts.front().id};
        preset.parts.front().motifs.clear();
        if (ensemble) {
          preset.players = song.players;
          std::copy_n(song.scenes, 2, preset.scenes);
        } else {
          preset.players = {song.players[selected]};
        }
        try {
          prefs.setValue(key, str(save(preset)));
          notice = label + " lokal gespeichert";
        } catch (...) {
          notice = "Speichern der Vorlage fehlgeschlagen";
        }
      };
      if (prefs.containsKey(key))
        confirm(label + "-Vorlage ersetzen?", write);
      else
        write();
    });
    button({x + 160, y, 149, 34}, label + " laden",
           [this, key, ensemble, label] {
             Song preset;
             if (!load(prefs.getValue(key).toStdString(), preset)) {
               notice = juce::String::fromUTF8(
                   "Noch keine gültige Vorlage gespeichert");
               return;
             }
             confirm(label + " und Kanalwerte aus Vorlage einsetzen?",
                     [this, preset, ensemble] {
                       Song next = song;
                       if (ensemble) {
                         if (!applyEnsemble(next, preset)) {
                           notice = juce::String::fromUTF8(
                               "Vorlage enthält nicht alle Musiker für Motive "
                               "und Zuordnungen");
                           return;
                         }
                       } else {
                         applyPlayer(next.players[selected],
                                     preset.players.front());
                         next.players[selected].keepSound = true;
                       }
                       before();
                       song = std::move(next);
                       changed(true);
                     });
           });
  }
  void bandView() {
    body.setSize(1128, 716);
    panelAt({0, 0, 357, 711});
    text({16, 12, 270, 37}, "Besetzung", 22, ink, true);
    choose({19, 61, 310, 35}, players(), selected, [this](int i) {
      selected = i;
      rebuild();
    });
    auto &v = song.players[selected];
    button({20, 111, 146, 34}, "Duplizieren", [this] {
      addPlayer(-1);
    })->setEnabled(song.players.size() < N);
    button({178, 111, 151, 34}, "Entfernen", [this] {
      remove();
    })->setEnabled(song.players.size() > 1);
    text({16, 170, 306, 26}, juce::String::fromUTF8("Musiker hinzufügen"), 16,
         dim, true);
    for (int i = 0; i < 7; ++i)
      button({20 + (i % 2) * 159, 210 + (i / 2) * 45, 148, 36},
             Str("+  ") + Str::fromUTF8(roles[i]), [this, i] { addPlayer(i); })
          ->setEnabled(song.players.size() < N);
    text({16, 399, 313, 28}, "Ensemble", 16, dim, true);
    choose({19, 438, 310, 36},
           {"Solo", "Duo", "Trio", "Kleine Band", "Volle Band", "Orchester"},
           -1,
           [this](int i) {
             confirm("Besetzung ersetzen? Motive und Musikerzuordnungen werden "
                     "entfernt.",
                     [this, i] {
                       int sizes[] = {1, 2, 3, 5, 7, 16};
                       before();
                       song.players.clear();
                       for (int j = 0; j < sizes[i]; ++j) {
                         int role = i == 0       ? Keys
                                    : j < 7      ? j
                                    : j % 3 == 0 ? Lead
                                                 : Strings;
                         auto p = player(j + 1, role);
                         if (j >= 7) {
                           p.sound = j % 2 ? 7 : 8;
                           p.pan = .12f + .74f * (j % 5) / 4;
                           p.volume = .38f;
                         }
                         applySound(p, song.soundPalette);
                         song.players.push_back(p);
                       }
                       for (auto &a : song.parts)
                         a.motifs.clear();
                       auto &m = song.maps;
                       m.erase(
                           std::remove_if(m.begin(), m.end(),
                                          [](auto &x) { return x.player > 0; }),
                           m.end());
                       song.store(0);
                       song.store(1);
                       selected = 0;
                       changed(true);
                     });
           })
        ->setTextWhenNothingSelected(
            juce::String::fromUTF8("Vorlage wählen …"));
    text({17, 486, 310, 29}, "Klangpaket", 16, dim, true);
    choose({19, 520, 311, 35}, strings(soundPalettes), song.soundPalette,
           [this](int palette) {
             before();
             applySounds(song, palette);
             changed(true);
           })->setTooltip(juce::String::fromUTF8(
               "Nur die Klänge der nicht gesperrten Musiker ersetzen. "
               "Besetzung, Motive, Pegel und Routings bleiben erhalten."));
    presetButtons(19, 584, true);
    presetButtons(673, 653, false);
    panelAt({372, 0, 756, 711});
    text({394, 14, 511, 36},
         Str(v.id) + "   /   " + Str::fromUTF8(sounds[v.sound].name), 23, mint,
         true);
    button({941, 16, 159, 35}, juce::String::fromUTF8("Vorhören"),
           [this] { audio.preview(song.players[selected]); });
    const Str labels[] = {"Rolle", "Klang",
                          juce::String::fromUTF8("Persönlichkeit"), "Gruppe"};
    for (int j = 0; j < 4; ++j)
      text({395 + j % 2 * 358, 78 + j / 2 * 82, 320, 22}, labels[j], 14, dim);
    choose({399, 106, 329, 35}, strings(roles), v.role, [this](int r) {
      before();
      auto &v = song.players[selected];
      auto model = player(v.id, r);
      v.role = r;
      v.low = model.low;
      v.high = model.high;
      applySound(v, song.soundPalette);
      changed(true);
    });
    choose({757, 106, 338, 35}, library(), v.sound, [this](int i) {
      before();
      setPlayerSound(song.players[selected], i);
      changed(true);
    })->setTooltip(juce::String::fromUTF8(
        "Klang für diesen Musiker wählen und vor Klangpaketen schützen."));
    choose({399, 188, 329, 35}, strings(characters), v.character,
           [this](int i) {
             before();
             song.players[selected].character = i;
             changed();
           })->setTooltip(juce::String::fromUTF8(
               "Charakter innerhalb der Spielweise. Beeinflusst z. B. "
               "Aktivität und Artikulation, nicht den Klang."));
    choose({757, 188, 338, 35}, {"Rhythmus", "Harmonie", "Textur", "Solo"},
           v.group, [this](int i) {
             before();
             song.players[selected].group = i;
             changed();
           });
    text({394, 245, 206, 26}, "MIDI-Tonumfang", 15, dim);
    number({590, 242, 80, 33}, v.low, 12, v.high - 11,
           [this](int n) { song.players[selected].low = n; });
    number({682, 242, 80, 33}, v.high, v.low + 11, 120,
           [this](int n) { song.players[selected].high = n; });
    meter({790, 253, 301, 10}, audio.synth.peak[v.id - 1]);
    float Player::*fields[] = {&Player::activity, &Player::dynamics,
                               &Player::gate, &Player::volume, &Player::pan};
    const Str captions[] = {juce::String::fromUTF8("Aktivität"), "Dynamik",
                            juce::String::fromUTF8("Notenlänge"), "Pegel",
                            "Panorama"};
    for (int j = 0; j < 5; ++j) {
      auto f = fields[j];
      slider(
          {397 + j % 2 * 358, 303 + j / 2 * 77, 333, 57}, captions[j],
          [this, f] { return song.players[selected].*f; },
          [this, f](float x) { song.players[selected].*f = x; });
    }
    text({757, 456, 334, 24}, "Spielweise", 15, dim);
    choose({757, 482, 338, 35}, strings(phrasingStyles), v.phrasing,
           [this](int i) {
             before();
             song.players[selected].phrasing = i;
             changed();
           })->setTooltip(juce::String::fromUTF8(
               "Eigene Phrasen, Anschläge und Rhythmik; der Klang und "
               "der Songcharakter wechseln nicht."));
    button({757, 525, 338, 32}, juce::String::fromUTF8("Klang individuell schützen"),
           [this] {
             before();
             auto &musician = song.players[selected];
             musician.keepSound = !musician.keepSound;
             applySound(musician, song.soundPalette);
             changed(true);
           }, v.keepSound)->setTooltip(juce::String::fromUTF8(
             "Geschützte Klänge bleiben bei einem Klangpaket-Wechsel erhalten."));
    float Player::*touch[] = {&Player::timing, &Player::accents, &Player::humanGate};
    const char *touchLabels[] = {"Timing", "Anschlag", "Notenlaenge variieren"};
    const char *touchTips[] = {
        "Rollengerecht kleine Verzögerungen. Bei 0 % keine zusätzliche Abweichung.",
        "Zusätzliche Anschlagsvariation. Feste Motive bleiben unverändert.",
        "Zusätzliche Variation der Notenlänge, ohne den Akkordwechsel zu überziehen."};
    for (int j = 0; j < 3; ++j) {
      auto f = touch[j];
      slider({397 + j * 237, 573, 229, 55},
             j == 2 ? juce::String::fromUTF8("Notenlänge variieren") : Str(touchLabels[j]),
             [this, f] { return song.players[selected].*f; },
             [this, f](float x) { song.players[selected].*f = x; })
          ->setTooltip(juce::String::fromUTF8(touchTips[j]));
    }
  }
  void mixer() {
    int count = int(song.players.size());
    body.setSize(std::max(1132, count * 141 + 145), 551);
    for (int i = 0; i < count; ++i) {
      auto &v = song.players[i];
      int x = i * 141;
      panelAt({x, 0, 135, 534});
      text({x + 3, 11, 129, 27},
           Str(v.id) + "  " + Str::fromUTF8(roles[v.role]), 16, ink, true,
           true);
      choose({x + 6, 48, 123, 32}, library(), v.sound, [this, i](int n) {
        before();
        setPlayerSound(song.players[i], n);
        changed();
      });
      slider(
          {x + 5, 94, 125, 56}, "Panorama",
          [this, i] { return song.players[i].pan; },
          [this, i](float f) { song.players[i].pan = f; });
      meter({x + 86, 174, 11, 258}, audio.synth.peak[v.id - 1], true);
      slider(
          {x + 24, 163, 53, 300}, "Pegel",
          [this, i] { return song.players[i].volume; },
          [this, i](float f) { song.players[i].volume = f; }, 2);
      for (int j = 0; j < 2; ++j) {
        auto field = j ? &Player::solo : &Player::mute;
        auto *b = button(
            {x + 7 + j * 63, 478, 58, 39}, j ? "Solo" : "Mute",
            [this, i, field] {
              auto &v = song.players[i];
              v.*field = !(v.*field);
              changed();
            },
            v.*field, j ? amber : red);
        bindings.push_back([this, b, i, field] {
          b->setToggleState(song.players[i].*field, dontSendNotification);
        });
      }
    }
    int x = count * 141;
    panelAt({x, 0, 145, 534});
    text({x + 8, 12, 127, 30}, "Master", 17, mint, true, true);
    param({x + 11, 65, 123, 53}, Room);
    meter({x + 89, 174, 9, 258}, audio.synth.left, true);
    meter({x + 102, 174, 9, 258}, audio.synth.right, true);
    param({x + 24, 163, 53, 300}, Master, 2);
    actionButton({x + 11, 478, 123, 39}, Mute);
  }
  void stylePage() {
    body.setSize(1118, 921);
    panelAt({0, 0, 1118, 386});
    text({17, 11, 250, 33}, "Stil-Mix", 19, mint, true);
    choose({760, 10, 335, 34}, {"Live-Arranger: Klassisch", "Live-Arranger: Lebendig"},
           song.lively || (song.style >> legacyStyleCount) ? 1 : 0,
           [this](int mode) {
             if (mode == 0 && (song.style >> legacyStyleCount)) {
               notice = "Neue Stile brauchen den lebendigen Arranger";
               rebuild();
               return;
             }
             before();
             song.lively = mode != 0;
             changed(true);
           })->setTooltip(juce::String::fromUTF8(
             "Klassisch bewahrt die bisherigen Arrangements. Lebendig gibt "
             "einzelnen Stimmungen und gemischten Stilen eigene Akzente."));
    for (int i = 0; i < styleCount; ++i)
      button(
          {20 + i % 5 * 219, 53 + i / 5 * 37, 212, 31},
          Str::fromUTF8(styles[i].name),
          [this, i] {
            if (song.style != (1u << i)) {
              before();
              song.style ^= 1u << i;
              changed(true);
            }
          },
          song.style & (1u << i))->setTooltip(juce::String::fromUTF8(
              "Stile beeinflussen Groove und Arrangement, nicht das "
              "Klangpaket. Mehrere Stile teilen sich die Phrasen."));
    text({16, 251, 280, 29}, "Stimmung", 18, violet, true);
    for (int i = 0; i < 16; ++i)
      button(
          {20 + i % 8 * 137, 289 + i / 8 * 39, 130, 33},
          Str::fromUTF8(moods[i]),
          [this, i] {
            before();
            song.mood ^= 1u << i;
            song.lively = true;
            changed(true);
          },
          song.mood & (1u << i), violet)->setTooltip(juce::String::fromUTF8(
              "Färbt Dichte, Akzente, Notenlänge und Freiraum. "
              "Feste Motive werden nicht umgeschrieben."));
    panelAt({0, 400, 1118, 501});
    text({16, 413, 333, 28}, "Groove", 15, dim);
    text({386, 413, 333, 28}, "Produktion", 15, dim);
    text({752, 413, 333, 28}, "Tonart in Live", 15, dim);
    choose({21, 444, 343, 34}, strings(feels), song.feel, [this](int i) {
      before();
      song.feel = i;
      changed();
    });
    choose({390, 444, 343, 34}, strings(production), song.production,
           [this](int i) {
             before();
             song.production = i;
             changed();
           });
    choose({758, 444, 343, 34}, {"Fest", "Auto-Scale", "Extern"},
           song.keySource, [this](int i) {
             before();
             song.keySource = i;
             changed();
           });
    for (int j = 4; j < Master; ++j)
      param({20 + (j - 4) % 3 * 368, 507 + (j - 4) / 3 * 75, 344, 56}, j);
  }
  void mappingPage() {
    panelAt({0, 0, 1128, 550});
    text({17, 15, 440, 36}, "Pedale & Makros", 23, mint, true);
    List targets = strings(names);
    std::vector<int> codes;
    for (int k = 0; k < Count; ++k)
      codes.push_back(k);
    for (auto n : List{"Pegel", "Panorama", juce::String::fromUTF8("Aktivität"),
                       "Dynamik", juce::String::fromUTF8("Notenlänge"), "Mute",
                       "Solo"}) {
      codes.push_back(playerBase + targets.size() - Count);
      targets.add(Str("Musiker  /  ") + n);
    }
    for (int j = 0; j < 4; ++j) {
      targets.add(Str("Gruppe  /  ") +
                  List{"Rhythmus", "Harmonie", "Textur", "Solo"}[j]);
      codes.push_back(groupBase + j);
    }
    targets.add(juce::String::fromUTF8("Szenen überblenden"));
    codes.push_back(morphTarget);
    for (int j = 0; j < ActionCount; ++j) {
      codes.push_back(actionBase + j);
      targets.add(Str::fromUTF8(actions[j]));
    }
    auto idx = [&](int code) {
      return int(std::find(codes.begin(), codes.end(), code) - codes.begin());
    };
    auto describe = [&](Mapping &m) {
      return List{"Note", "", "CC", "Programm"}[m.kind - 9] + " " +
             Str(m.number) + juce::String::fromUTF8("    ·    Kanal ") +
             Str(m.channel) + juce::String::fromUTF8("    →    ") +
             targets[idx(m.target)] + (m.player ? "  #" + Str(m.player) : "");
    };
    List saved;
    for (auto &m : song.maps)
      saved.add(describe(m));
    choose({21, 64, 580, 35}, saved, song.maps.empty() ? -1 : mapping,
           [this](int i) {
             mapping = i;
             draft = song.maps[i];
             selected = jmax(0, song.slot(draft.player));
             rebuild();
           })
        ->setTextWhenNothingSelected("Noch keine Zuordnungen");
    button({613, 64, 142, 35}, "Entfernen", [this] {
      before();
      song.maps.erase(song.maps.begin() + mapping);
      changed(true);
    })->setEnabled(!saved.isEmpty());
    button({767, 64, 161, 35}, "Global sichern", [this] {
      try {
        prefs.setValue("maps", str(save(song)));
        notice = "Zuordnungen lokal gespeichert";
      } catch (...) {
        notice = juce::String::fromUTF8("Projekt ungültig");
      }
    });
    button({938, 64, 166, 35}, "Global laden", [this] {
      Song t;
      if (load(prefs.getValue("maps").toStdString(), t)) {
        before();
        song.maps.clear();
        for (auto &m : t.maps)
          if (!m.player || song.slot(m.player) >= 0)
            song.maps.push_back(m);
        changed(true);
      } else
        notice = "Keine globalen Zuordnungen vorhanden";
    });
    text({17, 121, 274, 24}, "Ziel", 14, dim);
    choose({21, 151, 344, 36}, targets, idx(draft.target),
           [this, codes](int i) {
             draft.target = codes[i];
             rebuild();
           });
    choose({378, 151, 321, 36}, players(), selected, [this](int i) {
      selected = i;
    })->setEnabled(draft.target >= playerBase && draft.target < groupBase);
    button(
        {716, 151, 181, 36},
        learning ? juce::String::fromUTF8("Warte auf MIDI …") : "MIDI lernen",
        [this] {
          learning = !learning;
          rebuild();
        },
        learning, amber);
    button({909, 151, 195, 36}, "+ Zuordnung", [this] {
      if (song.maps.size() >= 512)
        return;
      before();
      auto m = draft;
      m.player = m.target >= playerBase && m.target < groupBase
                     ? song.players[selected].id
                     : 0;
      m.port = ports[4].id.isEmpty() ? "*" : ports[4].id.toStdString();
      m.last = -1;
      m.caught = false;
      song.maps.push_back(m);
      mapping = int(song.maps.size()) - 1;
      learning = false;
      changed(true);
    });
    text({17, 206, 213, 23}, "Ereignis", 14, dim);
    choose({21, 236, 206, 34}, {"CC", "Note", "Program Change"},
           draft.kind == 11  ? 0
           : draft.kind == 9 ? 1
                             : 2,
           [this](int i) { draft.kind = i == 0   ? 11
                                        : i == 1 ? 9
                                                 : 12; });
    text({238, 206, 150, 23}, "Nummer", 14, dim);
    number({243, 236, 102, 34}, draft.number, 0, 127,
           [this](int x) { draft.number = x; });
    text({354, 206, 120, 23}, "Kanal", 14, dim);
    number({359, 236, 98, 34}, draft.channel, 1, 16,
           [this](int x) { draft.channel = x; });
    for (int j = 0; j < 4; ++j) {
      bool Mapping::*fields[] = {&Mapping::invert, &Mapping::soft,
                                 &Mapping::toggle, &Mapping::falling};
      auto f = fields[j];
      button(
          {479 + j * 158, 236, 149, 34},
          List{"Invertieren", "Soft-Takeover", "Toggle", "Fallende Flanke"}[j],
          [this, f] {
            draft.*f = !(draft.*f);
            rebuild();
          },
          draft.*f);
    }
    slider(
        {19, 302, 327, 55}, "Minimum", [this] { return draft.min; },
        [this](float v) { draft.min = v; });
    slider(
        {382, 302, 327, 55}, "Maximum", [this] { return draft.max; },
        [this](float v) { draft.max = v; });
    slider(
        {748, 302, 345, 55}, juce::String::fromUTF8("Kurve · Mitte linear"),
        [this] { return (std::log(draft.curve) / std::log(4.f) + 1) * .5f; },
        [this](float v) { draft.curve = std::pow(4.f, 2 * v - 1); });
    watch(
        {16, 381, 1077, 40},
        [this] {
          int count = 0;
          for (auto &m : song.maps)
            if (m.kind == draft.kind && m.number == draft.number &&
                m.channel == draft.channel)
              ++count;
          return Str(juce::String::fromUTF8("Pedalport   ·   ")) +
                 (ports[4].device ? ports[4].name : "nicht verbunden") +
                 "      /      " + Str(count) +
                 juce::String::fromUTF8(" bestehende Ziele für dieses Signal");
        },
        16, amber, true);
    text(
        {17, 444, 1070, 72},
        juce::String::fromUTF8(
            "Mehrere Ziele am selben Signal bilden ein Makro. Ohne Toggle "
            "arbeiten "
            "Halten, Antwort und Stumm als Taster. Zum Ändern eine Zuordnung "
            "auswählen, entfernen und mit den neuen Werten wieder hinzufügen."),
        15, dim);
  }
  void reconnect() {
    const auto ownOutputs = audio.midi.identifiers();
    auto list = MidiInput::getAvailableDevices();
    for (int i = 0; i < 5; ++i) {
      auto &p = ports[i];
      if (p.reconcile(list, i == 0 || i == 2, ownOutputs)) {
        if (i < 2)
          rx[i] = {};
        if (p.device) {
          prefs.setValue("port" + Str(i), p.id);
          prefs.setValue("portName" + Str(i), p.name);
        } else {
          action(Stop);
          notice = "MIDI-Port getrennt";
        }
        if (page == 6)
          rebuild();
      }
    }
  }
#include "MidiOutputPage.inc"
  void settings() {
    panelAt({0, 0, 553, 555});
    panelAt({569, 0, 559, 555});
    text({16, 13, 181, 39}, "Audioausgang", 22, ink, true);
    button({202, 16, 144, 33}, "MIDI-Ausgang", [this] {
      page = 8;
      viewport.setViewPosition(0, 0);
      rebuild();
    })->setTooltip(Str::fromUTF8("Weist Musikern einen MIDI-Ausgang zu, etwa für MainStage."));
    add<AudioDeviceSelectorComponent>({16, 65, 521, 392}, devices, 0, 0, 2, 2,
                                      false, false, true, false);
    watch({16, 463, 512, 32}, [this] {
      auto *d = devices.getCurrentAudioDevice();
      if (!d)
        return Str(juce::String::fromUTF8("Kein Audiogerät verbunden"));
      return d->getName() + "   /   " + Str(d->getCurrentSampleRate(), 0) +
             " Hz   /   " + Str(d->getCurrentBufferSizeSamples()) + " Samples";
    });
    watch(
        {16, 500, 518, 34},
        [this] {
          auto *d = devices.getCurrentAudioDevice();
          if (!d || d->getCurrentSampleRate() <= 0)
            return Str();
          const auto xruns = d->getXRunCount();
          return Str("Ausgang ") +
                 Str(1000. * d->getOutputLatencyInSamples() /
                         d->getCurrentSampleRate(),
                     1) +
                 " ms   /   XRuns " + (xruns < 0 ? Str("k. A.") : Str(xruns)) +
                 juce::String::fromUTF8("   /   Über Budget ") +
                 Str(audio.overBudget.load());
        },
        14);
    button({356, 16, 180, 33}, "Klangquellen", [] {
      AlertWindow::showMessageBoxAsync(
          MessageBoxIconType::InfoIcon, "Virtualogic 0.9.1",
          Str::fromUTF8(
              "Salamander Grand Piano v3 · Alexander Holm (CC BY 3.0)\n"
              "archive.org/details/SalamanderGrandPianoV3\n"
              "creativecommons.org/licenses/by/3.0/\n\n"
              "Swagbass und Shinyguitar · D. Smolken\n"
              "Karoryfer × bigcat cello · Kamila Borowiak\n"
              "Virtuosity Drums · Austin McMahon, Versilian Studios (CC0)\n\n"
              "Bearbeitet für Virtualogic. Alle Quellen und Lizenzen stehen in "
              "Contents/Resources der Mac-App und im Quellcode."));
    });
    text({588, 13, 304, 39}, juce::String::fromUTF8("MIDI-Eingänge"), 22, ink,
         true);
    text({830, 14, 144, 36}, juce::String::fromUTF8("Bend in Halbtönen"), 14,
         dim);
    entry({987, 14, 114, 36}, Str(listener.defaultRange, 1), [this](Str value) {
      float n = value.replaceCharacter(',', '.').getFloatValue();
      if (n >= .1f && n <= 96) {
        listener.bendRange(n);
        prefs.setValue("bendRange", double(n));
      } else
        notice = "Bend von 0,1 bis 96 eingeben";
      rebuild();
    });
    auto source = MidiInput::getAvailableDevices();
    const auto ownOutputs = audio.midi.identifiers();
    for (int i = source.size(); --i >= 0;)
      if (MidiBandOutput::isOwnSource(source[i], ownOutputs))
        source.remove(i);
    List list{"Aus"};
    for (auto &d : source)
      list.add(d.name);
    const Str labels[] = {"Melodie", "Akkorde", "VMP-Kontext", "MIDI-Clock",
                          "Pedale"};
    List channels{"Alle"};
    for (int i = 1; i <= 16; ++i)
      channels.add("Kanal " + Str(i));
    for (int i = 0; i < 5; ++i) {
      auto &p = ports[i];
      int y = 66 + i * 69;
      int index = 0;
      for (int j = 0; j < source.size(); ++j)
        if (source[j].identifier == p.id)
          index = j + 1;
      text({589, y, 470, 23},
           Str(labels[i]) +
               (!p.device && p.id.isNotEmpty()
                    ? juce::String::fromUTF8("    ·    nicht verbunden")
                    : ""),
           14, p.device ? mint : dim);
      auto *b =
          choose({593, y + 25, 335, 33}, list, index, [this, source, i](int n) {
            auto &p = ports[i];
            p.close();
            if (i < 2)
              rx[i] = {};
            p.id = n ? source[n - 1].identifier : Str();
            p.name = n ? source[n - 1].name : Str();
            prefs.setValue("port" + Str(i), p.id);
            prefs.setValue("portName" + Str(i), p.name);
            listener.reset();
            action(Stop);
            reconnect();
            rebuild();
          });
      constexpr const char *inputHelp[] = {"Von hier kommen die einzelnen Melodietöne.",
        "Von hier kommt ein gehaltener Akkord; ein einzelner Ton reicht nicht.",
        "Optionaler Eingang für zusätzliche VMP-Kontextdaten, nicht für Noten.",
        "Eingang des externen Taktgebers, wenn Externe Clock aktiv ist.",
        "Controller oder Pedal für MIDI-Learn und zugewiesene Funktionen."};
      b->setTooltip(Str::fromUTF8(inputHelp[i]));
      if (!index && p.id.isNotEmpty())
        b->setTextWhenNothingSelected("Getrennt");
      choose({940, y + 25, 163, 33}, channels, p.channel, [this, i](int c) {
        ports[i].channel = c;
        if (i < 2)
          rx[i] = {};
        prefs.setValue("channel" + Str(i), c);
        action(Stop);
      })->setEnabled(i != 2 && i != 3);
    }
    button(
        {592, 430, 200, 34}, "Externe Clock",
        [this] {
          action(Stop);
          external = !external;
          rebuild();
        },
        external);
    button({806, 430, 295, 34}, juce::String::fromUTF8("Verbindungen prüfen"),
           [this] {
             reconnect();
             devices.restartLastAudioDevice();
             rebuild();
           });
    watch(
        {588, 471, 519, 32},
        [this] {
          unsigned lost = 0;
          for (auto &p : ports)
            lost += p.drops.load();
          return Str(vmp::configured().valid()
                         ? "VMP 1.0"
                         : juce::String::fromUTF8(
                               "Standard-MIDI · keine SysEx-ID")) +
                 "   /   Fehler " + Str(listener.decoder.errors) +
                 juce::String::fromUTF8("   /   Lücken ") +
                 Str(listener.decoder.gaps) + "   /   Verluste " + Str(lost) +
                 "   /   Plan fehlt " + Str(audio.missed.load());
        },
        14);
    button({592, 507, 509, 34}, "MIDI-Eingangsmonitor", [this] {
      page = 7;
      viewport.setViewPosition(0, 0);
      rebuild();
    })->setTooltip(Str::fromUTF8("Zeigt, welche Daten von Melodie, Akkorden und VMP ankommen."));
  }
  void midiInputMonitor() {
    panelAt({0, 0, 1128, 99});
    panelAt({0, 114, 1128, 187});
    panelAt({0, 316, 1128, 181});
    text({20, 12, 439, 37}, "MIDI-Eingangsmonitor", 23, ink, true);
    text({20, 59, 730, 27}, Str::fromUTF8(
        "Eingänge prüfen, ohne das laufende Spiel zu verändern."), 14, dim);
    button({737, 17, 166, 35}, Str::fromUTF8("Zurück zu Geräte"), [this] {
      page = 6;
      viewport.setViewPosition(0, 0);
      rebuild();
    });
    text({20, 125, 950, 30}, "Standard-MIDI", 18, mint, true);
    text({20, 327, 950, 30}, "VMP-Kontext", 18, mint, true);
    button({914, 17, 192, 35}, Str::fromUTF8("Zähler zurücksetzen"),
           [this] { rx[0] = {}; rx[1] = {}; })
        ->setTooltip(Str::fromUTF8("Setzt nur die Anzeige zurück. Stoppt keine Töne."));
    watch({20, 164, 1085, 28}, [this] { return "Melodie   /   " + inputDetails(0); }, 15);
    watch({20, 206, 1085, 28}, [this] { return "Akkorde   /   " + inputDetails(1); }, 15);
    watch({20, 250, 1085, 25}, [this] {
      return Str("Erkannter externer Akkord: ") +
             (receivedChord.root >= 0 ? str(label(receivedChord))
                                      : Str::fromUTF8("keiner"));
    }, 14, dim);
    watch({20, 371, 1085, 28}, [this] { return vmpState(); }, 15, mint);
    watch({20, 409, 1085, 28}, [this] { return vmpDetails(); }, 15);
    text({20, 456, 1085, 26}, Str::fromUTF8(
        "Nur Status, Zähler und letzter Nachrichtentyp. Es wird nichts gespeichert."), 14, dim);
  }
  void build() {
    rebuilding = false;
    if (page != 5)
      learning = false;
    bindings.clear();
    widgets.clear();
    header.tiles.clear();
    body.tiles.clear();
    body.setSize(1130, 559);
    part = jlimit(0, int(song.parts.size()) - 1, part);
    seq = jlimit(0, int(song.order.size()) - 1, seq);
    selected = jlimit(0, int(song.players.size()) - 1, selected);
    beat = jlimit(0, int(song.parts[part].cells.size()) - 1, beat);
    grid =
        jlimit(0, ((int(song.parts[part].cells.size()) - 1) / 16) * 16, grid);
    mapping = jlimit(0, jmax(0, int(song.maps.size()) - 1), mapping);
    top();
    switch (page) {
    case 0:
      live();
      break;
    case 1:
      songView();
      break;
    case 2:
      bandView();
      break;
    case 3:
      mixer();
      break;
    case 4:
      stylePage();
      break;
    case 5:
      mappingPage();
      break;
    case 6:
      settings();
      break;
    case 7:
      midiInputMonitor();
      break;
    case 8:
      midiOutputPage();
      break;
    }
    viewport.toFront(false);
    repaint();
  }
  void incoming() {
    bool modify = false;
    for (int i = 0; i < 5; ++i) {
      Port::Event e;
      auto &p = ports[i];
      if (p.drops != previousLoss[i]) {
        previousLoss[i] = p.drops.load();
        p.tail = p.head.load();
        action(Stop);
        notice =
            juce::String::fromUTF8("MIDI-Überlauf – Eingang zurückgesetzt");
        continue;
      }
      for (int j = 0; j < 512 && p.pop(e); ++j) {
        int status = e.data[0], kind = status >> 4;
        if (i == 2) {
          for (int k = 0; k < e.size; ++k)
            listener.sysex(e.data[k], e.time);
          continue;
        }
        if (status >= 240) {
          if (i == 3 && external)
            listener.midi(i, status, 0, 0, e.time);
          continue;
        }
        if (p.channel && p.channel != (status & 15) + 1)
          continue;
        if (i < 2) {
          rx[i].observe(e.size, status, e.data[2], e.time, i == 0);
          listener.midi(i, status, e.data[1], e.data[2], e.time);
        } else if (i == 4 &&
                 (kind == 8 || kind == 9 || kind == 11 || kind == 12)) {
          if (learning) {
            if (kind == 8)
              continue;
            draft.kind = kind;
            draft.channel = (status & 15) + 1;
            draft.number = e.data[1];
            learning = false;
            rebuild();
          } else {
            control(song, status, e.data[1], e.data[2], p.id.toStdString(),
                    [this](int a) { action(a); });
            modify = true;
          }
        }
      }
    }
    auto now = int64_t(Time::getMillisecondCounterHiRes());
    Input in = listener.read(now, song.keySource);
    receivedChord = in.external;
    if (listener.action >= 0) {
      int a = listener.action;
      listener.action = -1;
      if (a == Stop && external && audio.externalTicks >= 0) {
        int pulses = listener.pulses;
        audio.pauseClock();
        holding = answering = false;
        listener.reset();
        listener.pulses = pulses;
        in = {};
        notice = "MIDI-Clock pausiert";
      } else if (a == Play && external && listener.resume &&
                 audio.externalTicks >= 0 && audio.online) {
        audio.externalTicks = listener.pulses;
        audio.running = true;
        notice = "MIDI-Clock fortgesetzt";
      } else
        action(a);
    }
    if (external && listener.externalRunning) {
      audio.externalTicks = listener.pulses;
      if (listener.interval > 0) {
        int bpm = jlimit(30, 260, roundToInt(2500 / listener.interval));
        if (std::abs(audio.clockBpm.load() - bpm) > 1)
          audio.clockBpm = bpm;
      }
    }
    if (modify)
      changed();
    if (listener.context.session >= 0 &&
        !listener.context.fresh(vmp::Hello, now)) {
      listener.context = {};
      listener.sessionChanged = true;
      listener.decoder.reset();
      notice = juce::String::fromUTF8("VMP veraltet – Songrahmen aktiv");
    }
    if (listener.sessionChanged) {
      listener.sessionChanged = false;
      if (holding)
        action(Hold);
      if (answering)
        action(Answer);
    }
    if (song.live && (in.respond || now - lastUpdate >= 30)) {
      audio.context(in);
      lastUpdate = now;
    }
  }
  void timerCallback() override {
    incoming();
    if (audio.consumeEnd()) {
      notice = "Song beendet";
      holding = answering = false;
    }
    if (++ticks % 60 == 0)
      reconnect();
    if (previouslyOnline && !audio.online) {
      action(Stop);
      notice = juce::String::fromUTF8("Audiogerät getrennt");
    }
    previouslyOnline = audio.online;
    if (rebuilding)
      build();
    if (isShowing() && ticks % 3 == 0)
      for (auto &fn : bindings)
        fn();
  }

public:
  explicit Studio(bool self) : prefs(options()), offline(self) {
    setLookAndFeel(&theme);
    addAndMakeVisible(header);
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&body, false);
    viewport.setScrollBarsShown(true, true);
    setSize(1180, 760);
    if (!self) {
      for (int i = 0; i < 5; ++i) {
        ports[i].id = prefs.getValue("port" + Str(i));
        ports[i].name = prefs.getValue("portName" + Str(i));
        ports[i].channel = prefs.getIntValue("channel" + Str(i), 0);
      }
      reconnect();
      listener.bendRange(float(prefs.getDoubleValue("bendRange", 2)));
      auto state = prefs.getXmlValue("device");
      notice = devices.initialise(0, 2, state.get(), state == nullptr);
      devices.addAudioCallback(&audio);
    }
    audio.update(song, false);
    build();
    startTimerHz(60);
  }
  ~Studio() override {
    stopTimer();
    chooser.reset();
    for (auto &p : ports)
      p.close();
    if (!offline) {
      if (auto state = devices.createStateXml())
        prefs.setValue("device", state.get());
      devices.removeAudioCallback(&audio);
      devices.closeAudioDevice();
    }
    widgets.clear();
    viewport.setViewedComponent(nullptr, false);
    setLookAndFeel(nullptr);
  }
  void paint(Graphics &g) override { g.fillAll(bg); }
  void resized() override {
    float factor = jmin(getWidth() / 1180.f, getHeight() / 760.f);
    auto trans = AffineTransform::scale(factor).translated(
        (getWidth() - 1180 * factor) * .5f, (getHeight() - 760 * factor) * .5f);
    header.setBounds(0, 0, 1180, 760);
    viewport.setBounds(22, 143, 1136, 576);
    header.setTransform(trans);
    viewport.setTransform(trans);
  }
  bool keyPressed(const KeyPress &k) override {
    if (k == KeyPress::spaceKey) {
      action(audio.running ? Stop : Play);
      return true;
    }
    if (k == KeyPress::escapeKey) {
      action(Panic);
      return true;
    }
    if (k.getModifiers().isCommandDown() && k.getKeyCode() == 'Z') {
      restore(k.getModifiers().isShiftDown());
      return true;
    }
    return false;
  }
  bool check() {
    {
      // Feed the same input queue and channel filters as a physical MIDI port.
      ports[1].channel = 16;
      const auto now = int64_t(Time::getMillisecondCounterHiRes());
      auto queueNote = [&](int status, int note) {
        auto &p = ports[1];
        const auto h = p.head.load();
        auto &e = p.queue[h % p.queue.size()];
        e.data[0] = uint8_t(status);
        e.data[1] = uint8_t(note);
        e.data[2] = 100;
        e.size = 3;
        e.time = now;
        p.head = h + 1;
      };
      queueNote(0x9e, 61); // reject unmatched channel 15
      queueNote(0x9f, 60);
      incoming();
      if (rx[1].received != 1 || receivedChord.root != -1)
        return false;
      queueNote(0x9f, 64);
      queueNote(0x9f, 67);
      incoming();
      if (rx[1].received != 3 || rx[1].channel != 16 || receivedChord.root != 0)
        return false;
      page = 7;
      build();
      bool hasMonitor = false;
      for (const auto &w : widgets)
        if (const auto *l = dynamic_cast<const Label *>(w.get()))
          hasMonitor |= l->getText() == "MIDI-Eingangsmonitor";
      if (!hasMonitor)
        return false;
      ports[1].channel = 0;
      listener.reset();
      rx[1] = {};
    }
    {
      Port port;
      port.id = "previous";
      port.name = "VioLogic VMP";
      Array<MidiDeviceInfo> devicesFound;
      devicesFound.add(MidiDeviceInfo{"VioLogic VMP", "new"});
      if (port.resolve(devicesFound, true) != "new" ||
          port.resolve(devicesFound, false).isNotEmpty())
        return false;
      devicesFound.add(MidiDeviceInfo{"VioLogic VMP", "another"});
      if (port.resolve(devicesFound, true).isNotEmpty())
        return false;
      devicesFound.add(MidiDeviceInfo{"VioLogic VMP", "previous"});
      if (port.resolve(devicesFound, true) != "previous")
        return false;
      devicesFound.add(MidiDeviceInfo{"Virtualogic Band A", "virtual-a"});
      devicesFound.add(MidiDeviceInfo{"Renamed Band", "virtual-b"});
      port.id = "virtual-a";
      if (port.resolve(devicesFound, false).isNotEmpty())
        return false;
      port.id = "virtual-b";
      if (port.resolve(devicesFound, false, {"virtual-b"}).isNotEmpty())
        return false;
    }
    // Import one quarter note at 480 PPQ and reject truncated input atomically.
    {
      TemporaryFile file(".mid");
      const uint8_t bytes[] = {'M', 'T', 'h', 'd', 0,   0,   0,   6,   0,
                               0,   0,   1,   1,   224, 'M', 'T', 'r', 'k',
                               0,   0,   0,   13,  0,   144, 64,  100, 131,
                               96,  128, 64,  0,   0,   255, 47,  0};
      Motif m;
      if (!file.getFile().replaceWithData(bytes, sizeof bytes) ||
          !importMotif(file.getFile(), m) || m.notes.size() != 1 ||
          m.notes[0].duration != 4 || m.notes[0].note != 64)
        return false;
      if (!file.getFile().replaceWithData(bytes, 12) ||
          importMotif(file.getFile(), m) || m.notes.size() != 1)
        return false;
    }
    // Exercise the same mailbox and callback as a device, at both target rates.
    for (int rate : {44100, 48000}) {
      audio.prepare(rate);
      action(Play);
      float left[128]{}, right[128]{};
      float *channels[] = {left, right};
      float peak = 0;
      for (int k = 0; k < 200; ++k) {
        if (k % 16 == 0)
          Thread::sleep(5);
        audio.audioDeviceIOCallbackWithContext(nullptr, 0, channels, 2, 128,
                                               {});
        for (float x : left) {
          if (!std::isfinite(x))
            return false;
          peak = std::max(peak, std::abs(x));
        }
      }
      if (peak < .0001f)
        return false;
      action(Panic);
      audio.audioDeviceIOCallbackWithContext(nullptr, 0, channels, 2, 128, {});
      for (float x : left)
        if (x != 0)
          return false;
      audio.audioDeviceStopped();
    }
    {
      // Let the audio thread race several stop/start pairs, then restart a
      // one-beat piece. A stale completion must never stop its successor.
      auto shortSong = demo();
      shortSong.order = {shortSong.parts[0].id};
      shortSong.parts[0].repeats = 1;
      shortSong.parts[0].cells = {"Dm7"};
      shortSong.bpm = 200;
      shortSong.loop = false;
      audio.prepare(48000);
      audio.update(shortSong, false);
      std::atomic<bool> closing{false};
      std::thread callbacks([&] {
        float l[128], r[128];
        float *out[] = {l, r};
        while (!closing)
          audio.audioDeviceIOCallbackWithContext(nullptr, 0, out, 2, 128, {});
      });
      for (int k = 0; k < 100; ++k) {
        audio.start();
        audio.stop(k % 2 == 0);
      }
      closing = true;
      callbacks.join();
      for (int run = 0; run < 3; ++run) {
        audio.start();
        if (audio.consumeEnd())
          return false;
        float l[256], r[256];
        float *out[] = {l, r};
        for (int i = 0; i < 600 && audio.running; ++i) {
          if (i % 8 == 0)
            Thread::sleep(4);
          audio.audioDeviceIOCallbackWithContext(nullptr, 0, out, 2, 256, {});
          audio.consumeEnd();
        }
        if (audio.running || audio.consumeEnd() ||
            audio.step != shortSong.units() - 1 || audio.root != 2)
          return false;
      }
      audio.stop(true);
      audio.audioDeviceStopped();
      if (audio.load != 0 || audio.synth.left != 0 || audio.synth.right != 0)
        return false;
    }
    install(demo());
    page = 1;
    build();
    // Go through the real chord entry, validation, undo and redo handlers.
    TextEditor *chord = nullptr;
    for (auto &widget : widgets)
      if (widget->getParentComponent() == &body &&
          widget->getBounds().contains(30, 308))
        if (auto *editor = dynamic_cast<TextEditor *>(widget.get()))
          chord = editor;
    if (!chord || !chord->onReturnKey)
      return false;
    const auto original = song.parts[0].cells[0];
    chord->setText("???", false);
    chord->onReturnKey();
    if (dirty || song.parts[0].cells[0] != original)
      return false;
    chord->setText("Dm7/A", false);
    chord->onReturnKey();
    if (!dirty || song.parts[0].cells[0] != "Dm7/A")
      return false;
    keyPressed(KeyPress('Z', ModifierKeys::commandModifier, 0));
    if (song.parts[0].cells[0] != original)
      return false;
    keyPressed(KeyPress(
        'Z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0));
    Song reloaded;
    if (!load(save(song), reloaded) || reloaded.parts[0].cells[0] != "Dm7/A")
      return false;
    install(demo());
    for (int i = 0; i < 8; ++i) {
      addPlayer(i % 7);
      restore(false);
    }
    if (song.players.size() != 7)
      return false;
    install(demo());
    part = 2;
    selected = 4;
    notice = "";
    for (int width : {960, 1440})
      for (page = 0; page < 7; ++page) {
        setSize(width, width * 760 / 1180);
        build();
        for (auto &w : widgets)
          if (!w->getParentComponent()->getLocalBounds().contains(
                  w->getBounds()) ||
              w->getBounds().isEmpty()) {
            std::cerr << "Bounds " << page << " " << w->getBounds().toString()
                      << "\n";
            return false;
          }
        auto image = createComponentSnapshot(getLocalBounds());
        if (!image.isValid())
          return false;
        File f = File::getCurrentWorkingDirectory().getChildFile(
            "view-" + Str(width) + "-" + Str(page) + ".png");
        FileOutputStream stream(f);
        stream.setPosition(0);
        stream.truncate();
        if (!PNGImageFormat().writeImageToStream(image, stream))
          return false;
      }
    page = 8;
    build();
    for (auto &w : widgets)
      if (w->getBounds().isEmpty() ||
          !w->getParentComponent()->getLocalBounds().contains(w->getBounds()))
        return false;
    auto mode = std::find_if(widgets.begin(), widgets.end(), [](const auto &w) {
      auto *combo = dynamic_cast<ComboBox *>(w.get());
      return combo && combo->getName() == "MIDI-Modus 1";
    });
    if (mode == widgets.end())
      return false;
    auto *combo = static_cast<ComboBox *>(mode->get());
    combo->setSelectedItemIndex(1, dontSendNotification);
    combo->onChange();
    if (audio.midiRoutes().player[0].mode != MidiMode::layer)
      return false;
    install(demo());
    return !audio.midiRoutes().player[0].enabled();
  }
  bool unsaved() const { return dirty; }
};
class Application final : public JUCEApplication {
  struct Window final : DocumentWindow {
    Window() : DocumentWindow("Virtualogic", bg, allButtons) {
      setUsingNativeTitleBar(true);
      setContentOwned(new Studio(false), true);
      setResizable(true, true);
      setResizeLimits(940, 620, 2560, 1660);
      centreWithSize(1180, 760);
      setVisible(true);
    }
    void closeButtonPressed() override {
      JUCEApplication::getInstance()->systemRequestedQuit();
    }
  };
  std::unique_ptr<Window> window;
  ScopedMessageBox dialog;

public:
  const String getApplicationName() override { return "Virtualogic"; }
  const String getApplicationVersion() override { return "0.9.1"; }
  void initialise(const String &args) override {
    if (args.startsWith("--audio-check ")) {
      setApplicationReturnValue(diagnostics::callbackCheck(
          args.fromFirstOccurrenceOf(" ", false, false).trim().getIntValue()));
      quit();
      return;
    }
    if (args.contains("--selftest")) {
      Studio s(true);
      setApplicationReturnValue(s.check() ? 0 : 1);
      quit();
      return;
    }
    window = std::make_unique<Window>();
  }
  void systemRequestedQuit() override {
    if (window &&
        static_cast<Studio *>(window->getContentComponent())->unsaved()) {
      dialog = AlertWindow::showScopedAsync(
          MessageBoxOptions{}
              .withIconType(MessageBoxIconType::WarningIcon)
              .withTitle("Virtualogic")
              .withMessage(
                  juce::String::fromUTF8("Ungesicherte Änderungen verwerfen?"))
              .withButton("Beenden", 1)
              .withButton("Abbrechen", 0)
              .withAssociatedComponent(window.get()),
          [](int result) {
            if (result == 1)
              JUCEApplication::quit();
          });
      return;
    }
    quit();
  }
  void shutdown() override { window.reset(); }
};
} // namespace band
START_JUCE_APPLICATION(band::Application)
