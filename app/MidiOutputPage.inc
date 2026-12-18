  // Included inside Studio; the route table intentionally shares the same
  // controls, viewport and keyboard behavior as the existing device pages.
  void midiOutputPage() {
    const int height = std::max(559, 231 + int(song.players.size()) * 42);
    body.setSize(1130, height);
    panelAt({0, 0, 1128, height - 4});
    text({20, 14, 510, 43}, "MIDI-Ausgang", 26, ink, true);
    button({911, 19, 195, 34}, Str::fromUTF8("Zurück zu Geräten"), [this] {
      page = 6;
      viewport.setViewPosition(0, 0);
      rebuild();
    })->setTooltip(Str::fromUTF8("Zu den Audio- und MIDI-Eingängen zurück"));
    text({20, 62, 1086, 28}, Str::fromUTF8(
        "Wähle in MainStage den Eingang Virtualogic Band A oder B und denselben MIDI-Kanal."),
        15, dim);
    auto *out = button({22, 102, 213, 36}, Str::fromUTF8("Virtuelle Ausgänge"),
        [this] {
          if (!offline)
            audio.midi.setEnabled(!audio.midi.enabled());
          rebuild();
        }, audio.midi.enabled());
    out->setTooltip(Str::fromUTF8(
        "Legt die beiden MIDI-Quellen für MainStage an. Es werden nur zugewiesene Musiker gesendet."));
    out->setEnabled(!offline);
    watch({253, 102, 602, 36}, [this] {
      if (!audio.midi.enabled())
        return Str("Aus");
      if (audio.midi.opening())
        return Str(Str::fromUTF8("Ausgänge werden geöffnet …"));
      const unsigned ports = audio.midi.ready();
      if (!ports)
        return Str(Str::fromUTF8("Keine MIDI-Ausgänge verfügbar · interner Klang bleibt an"));
      return Str("Aktiv: ") + (ports == 3 ? "A und B" : ports & 1 ? "nur A" : "nur B") +
             (audio.midi.dropped() ? Str("    ·    Verluste ") + Str(audio.midi.dropped())
                                   : Str());
    }, 15, mint, true);
    button({911, 102, 195, 36}, Str::fromUTF8("Erneut öffnen"), [this] {
      if (!offline && audio.midi.enabled())
        audio.midi.setEnabled(true, true);
    })->setEnabled(audio.midi.enabled() && !offline);
    text({20, 146, 1086, 28}, Str::fromUTF8(
        "Nur MIDI nutzt den internen Klang, solange der gewählte Ausgang fehlt. Routen gelten bis zum Projektwechsel."),
        14, dim);

    text({22, 183, 270, 29}, "Musiker", 13, dim, true);
    text({323, 183, 318, 29}, "Wiedergabe", 13, dim, true);
    text({665, 183, 210, 29}, "MainStage-Eingang", 13, dim, true);
    text({895, 183, 211, 29}, "MIDI-Kanal", 13, dim, true);
    const List modes{"Nur intern", "Intern + MIDI", "Nur MIDI"};
    const List destinations{"Band A", "Band B"};
    List channels;
    for (int i = 1; i <= 16; ++i)
      channels.add("Kanal " + Str(i));
    for (int row = 0; row < int(song.players.size()); ++row) {
      const auto &player = song.players[row];
      const int i = player.id - 1;
      const int y = 217 + row * 42;
      const auto route = audio.midiRoutes().player[i];
      text({22, y, 275, 34}, Str(player.id) + "  " + Str::fromUTF8(roles[player.role]) +
               Str::fromUTF8("  ·  ") + Str::fromUTF8(sounds[player.sound].name), 15,
           ink, true);
      auto *mode = choose({323, y, 312, 34}, modes, int(route.mode), [this, i](int n) {
        auto updated = audio.midiRoutes().player[i];
        updated.mode = MidiMode(n);
        if (!audio.setMidiRoute(i, updated)) {
          updated = nextMidiRoute(audio.midiRoutes(), i, updated);
          if (!updated.enabled() || !audio.setMidiRoute(i, updated))
            notice = "Kein freier MIDI-Kanal";
        }
        rebuild();
      });
      mode->setName("MIDI-Modus " + Str(player.id));
      mode->setTooltip(Str::fromUTF8(
          "Entscheidet, ob dieser Musiker intern klingt, MIDI sendet oder beides."));
      auto change = [this, i](int port, int channel) {
        auto updated = audio.midiRoutes().player[i];
        if (port >= 0)
          updated.port = uint8_t(port);
        if (channel > 0)
          updated.channel = uint8_t(channel);
        if (!audio.setMidiRoute(i, updated))
          notice = Str::fromUTF8("Port und Kanal sind bereits einem anderen Musiker zugewiesen.");
        rebuild();
      };
      auto *port = choose({665, y, 208, 34}, destinations, route.port,
                          [change](int p) { change(p, 0); });
      port->setTooltip(Str::fromUTF8("MIDI-Eingang, den du auch in MainStage auswählst."));
      port->setEnabled(route.enabled());
      auto *channel = choose({895, y, 211, 34}, channels, route.channel - 1,
                             [change](int c) { change(-1, c + 1); });
      channel->setTooltip(Str::fromUTF8("Wähle denselben Kanal im MainStage-Patch."));
      channel->setEnabled(route.enabled());
    }
  }
