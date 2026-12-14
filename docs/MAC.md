# Abnahmeprotokoll · macOS / Apple Silicon

**Status offen.** Kein Zugriff auf einen Mac mit Audiointerface, Geige, Pedalen,
BlackHole und MainStage oder Logic in der Linux-Umgebung. Hier stehen keine Messwerte
für den Bühnenbetrieb. Der [VioLogic-Lauf auf macOS](https://github.com/XLeathnex/VioLogic/actions/runs/49353205952)
bestand am 14.12.2026 mit dem dateigleichen Stand von `31bcdd6` den Universal-Build, die VMP-Tests,
je 236 Gruppen auf Apple Silicon und über Rosetta, den bisherigen virtuellen MIDI-Test,
die Bundle-, Updater- und Installationstests und die Paketierung. Der Runner besaß keinen
Aufbau mit der Band. Der [Virtualogic-Workflow](https://github.com/XLeathnex/VirtualLogic/actions) enthält einen separaten arm64-Build mit nativem Selbsttest.
Messwerte und Prüfumfang stehen in der [Matrix](IMPLEMENTATION_STATUS.md).

## Durchführung

1. Beide Revisionen, macOS-Version, Chip, RAM, Interface, Firmware und Treiber protokollieren.
   Mit identischer Eingangsdatei VioLogic 2.4 und den Prüfstand mit VMP aus vergleichen.
   Alte Presets mit Profil, Auto-Scale, Kamera, Einmessung und Updateprüfung laden.
2. Interface als Geigeneingang, VioLogic auf BlackHole 1/2, Virtualogic auf 3/4.
   Im Host getrennte Stereostrips anlegen, Ausgang nur an die Hardware.
   Ohne aktiven Rückweg den Direktmonitor und dann den Harmonizer einzeln prüfen.
   Ein zweiter Durchgang nutzt ausschließlich Hardwareausgänge.
3. Jeweils 44,1 und 48 kHz mit 64 und 128 Samples, 256 nur als Ausweichwert.
   Bei Aggregatgeräten eine Clock wählen und Driftkorrektur der übrigen Geräte prüfen.
   Erste Note nach Start, drei schnelle Neustarts, Pause, Panic, Kabel abziehen,
   Rückkehr und Gerätewechsel testen. Keine unerwartete Ausgabe auf Ersatzgeräten tolerieren.
4. Einmal nur Standard-MIDI, dann privat mit identischer VMP-ID testen.
   MPE, Dynamik, Bend, externer Akkord mit Bass, unsichere Tonart, gehaltene Noten,
   Sequenzsprung, Clock-Ausfall und ausbleibende Heartbeats prüfen. Kein doppeltes On,
   kein fremdes Off. Nach Stopp müssen die internen Stimmen vollständig enden.
5. Zwei Expression-Pedale und Fußschalter zuweisen, Soft-Takeover in beiden Richtungen,
   Szenen A/B, Fill, Break, Aufbau, Hold, Antwort, Weiter, Zurück und Stumm erproben.
   Leise Ballade, treibenden Groove, Solo mit Pausen, Trio zum Orchester und Schluss
   aufnehmen und mit Musiker auf störende Sprünge, Timing und Verständlichkeit abhören.
6. Mindestens 30 Minuten mit beiden Apps und Host spielen. CPU und RSS pro Prozess,
   Spitzenlast, Aussetzer, verlorene Ereignisse und Hin-/Rücklaufzeit mit Loopback
   messen. Ein-/Ausgang zeitgleich aufnehmen. Versatz in Samples durch Rate teilen.
   Keine Schlussfolgerung zur Latenz aus der nominellen Pufferdauer allein ziehen.

|Aufbau|CPU / RSS|Latenz Median / p95|Aussetzer / Spitzen|Hörtest|Freigabe|
|---|---|---|---|---|---|
|44,1 kHz · 64 / 128|offen|offen|offen|offen|nein|
|48 kHz · 64 / 128|offen|offen|offen|offen|nein|
|256 Samples bei Bedarf|offen|offen|offen|offen|nein|

## Automatischer Porttest mit zwei Checkouts

Der Job **coremidi** läuft getrennt vom produktiven App-Build und referenziert einen
festen VioLogic-Commit. Zum Nachstellen auf dem Mac zuerst andere VioLogic-Sitzungen
beenden. Der Test sendet kurzzeitig auf einem virtuellen Port. In einem Live-Host
vorher den automatischen Empfang aller MIDI-Quellen ausschalten.

```sh
cmake -S tests/bridge -B build-bridge -DVIOLOGIC="$PWD/../VioLogic" -DCMAKE_BUILD_TYPE=Release
cmake --build build-bridge --target port_check --parallel 3
build-bridge/port_check --packets
build-bridge/port_check
```

Der erste Aufruf stellt definierte Einzelnachrichten in die Eingangsqueues.
Der zweite Aufruf erzeugt im selben Prüfprozess eine virtuelle CoreMIDI-Quelle über
VioLogics VmpPort und öffnet sie für Melodie und Kontext in zwei Eingängen der Band.
Das Signal durchläuft Tonerkennung, Publisher, MIDI-Worker, Systemport, Eingangsqueues,
Decoder, Kontext und Akkordplanung. Erwartet werden ein On und ein Off für A3,
die Übernahme von F, F-Moll als erster Akkord, Phrasenreaktion und das Lösen von CC64
nach einem Reset. Fehler, Lücken oder Überläufe brechen den Test ab.
Die Test-ID 125 ist nur in diesem isolierten Prüftarget aktiv. Das Programm wird
nicht paketiert. Der Test prüft keine Audiohardware, GUI-Prozessgrenzen oder Host-Latenzen.
