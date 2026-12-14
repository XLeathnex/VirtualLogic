# Abnahmeprotokoll · macOS / Apple Silicon

**Status offen.** Kein Zugriff auf einen Mac mit Audiointerface, Geige, Pedalen,
BlackHole und MainStage oder Logic in der Linux-Umgebung. Hier stehen keine Messwerte
für den Bühnenbetrieb. Der [VioLogic-Lauf auf macOS](https://github.com/XLeathnex/VioLogic/actions/runs/49376305613)
bestand mit `5b1d824` den Universal-Build, die VMP-Tests, die Core-Tests auf Apple Silicon
und über Rosetta, den virtuellen MIDI-Test, die Bundle-, Updater- und Installationstests
sowie die Paketierung. Der [Virtualogic-Lauf](https://github.com/XLeathnex/VirtualLogic/actions/runs/49377111650)
bestand mit `1e067cb` den arm64-Build, den nativen Selbsttest und die virtuelle Verbindung.
Der [CoreMIDI-Test](https://github.com/XLeathnex/VirtualLogic/actions/runs/49377111650/job/152068801215)
zählte 130 SysEx-Pakete ohne Lücke und ohne Decoderfehler. A3 ein und aus, Tonart F,
Akkord F-Moll, Aktivität, Phrasenreaktion und das Lösen des Pedals wurden bestätigt.
Der Test nutzte synthetischen Eingang und einen eigenen Testprozess.
Die neuesten Messungen jedes Commits stehen im jeweiligen [Workflow](https://github.com/XLeathnex/VirtualLogic/actions).

## Audio-Callback ohne Interface prüfen

Im Build-Verzeichnis des Release-Builds starten. Die Zahl gibt Sekunden je Kombination
an, zulässig sind 1 bis 1800. Der Aufruf belegt kein Audiogerät.

```sh
Virtualogic_artefacts/Release/Virtualogic.app/Contents/MacOS/Virtualogic --audio-check 10
```

Der Test steuert den normalen Audio-Callback in Echtzeitabständen an. Die sechs Kombinationen
umfassen beide Raten mit 64, 128 und 256 Frames. Die Steuerung wechselt Live-Akkorde,
Aktivität, Szenen und Teile. Die Zeitwerte in Mikrosekunden beschreiben den Callback selbst.
`overBudget` zählt Überschreitungen der Blockdauer anhand verstrichener Zeit, `overCpu`
misst separat mit der CPU-Uhr des Threads. Größere Unterbrechungen vor dem Aufruf
erscheinen in keiner dieser beiden Zahlen. Auf virtuellen Maschinen können auch die
CPU-Zeitstempel ungenau sein. `peakRSS_KiB` ist der bisherige Höchststand des Prozesses.

Fehlende Pläne, Stimmenersetzung, Übersteuerung, ungültige Samples, fehlendes Nutzsignal
oder ein fehlerhafter Panic-Test lassen den Prüflauf scheitern. Zeitüberschreitungen sind
separat auszuwerten. Ein grüner CI-Job garantiert weder die Einhaltung des Zeitbudgets
noch einen aussetzerfreien Gerätebetrieb. Für die Abnahme alle Überschreitungen prüfen,
Gerätezähler und Aufzeichnung vergleichen. Die CI legt `callback.txt` neben dem App-ZIP ab.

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
