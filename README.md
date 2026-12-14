# Virtualogic · 0.9.1

Eigenständige virtuelle Band für den Mac. Entwicklungsstand vor der Bühnenabnahme.
Spielt ohne Netz, Zusatzinstrumente oder VioLogic. Die Anwendung enthält 208 Instrumentenaufnahmen,
fünf Syntheseklänge und zwei editierbare Songs. Für den Code gilt AGPL-3.0, für die
[Aufnahmen](assets/studio/ATTRIBUTION.md) CC0 und CC BY 3.0. Der eigenständig nutzbare
[VMP-Vertrag](docs/protocol/VMP-1.0.md) enthält eine gesonderte Freigabe unter 0BSD.

## Musik aus der App

- [Leuchtspur · 86 BPM](https://raw.githubusercontent.com/XLeathnex/VirtualLogic/feature/live-band/demos/audio/Leuchtspur.mp3) mit Flügel, Archtop und Cellosolo
- [Nachtfahrt · 108 BPM](https://raw.githubusercontent.com/XLeathnex/VirtualLogic/feature/live-band/demos/audio/Nachtfahrt.mp3) mit Funkbass, E-Gitarre und Klavierbreak

Die Hörbeispiele sind MP3-Kopien der Stereoausgabe des Offline-Renderers. Die App
erzeugt die Musik aus Noten, Einzelaufnahmen und Regeln. Sie spielt keine fertige
Begleitspur ab. Der Flügel stammt aus Salamander Grand Piano v3 von Alexander Holm,
bearbeitet unter [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).

## Auf dem Mac bauen

Vorausgesetzt sind die Xcode Command Line Tools, Git und CMake ab 3.22.
Der erste Build holt JUCE 9.0.6 am festgelegten Commit. Mit einem vorhandenen Checkout
funktioniert auch die Konfiguration offline über `-DFETCHCONTENT_SOURCE_DIR_JUCE=/absoluter/Pfad/zu/JUCE`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
open build/Virtualogic_artefacts/Release/Virtualogic.app
```

Für die lokale Installation die selbst gebaute App in den Programme-Ordner kopieren.
Bundle-ID `app.virtualogic.band`. Der CI-Build ist ein internes Prüfartefakt.
Vor öffentlicher Verteilung sind Mac-Abnahme, Signatur, Notarisierung, Quellcodebereitstellung
und die Prüfung einer eigenen SysEx-ID nötig. Keine automatische Veröffentlichung.

## Erster Durchlauf

1. Unter **Geräte** einen Stereoausgang wählen. Am Interface die Abhörlautstärke niedrig einstellen.
2. **Live → Start** spielt Leuchtspur. Leertaste startet und stoppt, Escape schaltet sofort stumm und löscht die Stimmen.
3. Über **Song** den zweiten Song Nachtfahrt laden oder einen Akkord wählen, ändern und mit Return übernehmen.
4. Über **Band** Klang und Rolle ändern. Über **Mixer** einzelne Stimmen abhören.
5. Mit **Speichern …** eine gemeinsame Projektdatei anlegen. Vor dem Überschreiben den Dateinamen prüfen.

## Reproduzierbar ohne Audiogerät

```sh
cmake -S . -B build-core -DBAND_APP=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel 3
ctest --test-dir build-core --output-on-failure
build-core/render leuchtspur.wav demos/Leuchtspur.vlg
build-core/render nachtfahrt.wav demos/Nachtfahrt.vlg
build-core/soak 300
python3 docs/protocol/simulator.py > build-core/session.bin
build-core/band_tests build-core/session.bin
```

Der optionale gemeinsame Test `tools/interop.sh ../VioLogic` benötigt beide lokalen Checkouts.
Die einzelnen Builds kommen jeweils ohne das andere Projekt aus.
Die native Prüfung mit `--selftest` schreibt sieben Fensteransichten in zwei Größen ins Arbeitsverzeichnis.
Mit `--audio-check 10` misst dieselbe Anwendung in sechs Durchläufen die Blockzeiten
und den Speicherbedarf. Die [Auswertung](docs/MAC.md) erklärt die Messgrenzen.

- [Bedienung und Live-Routing](docs/HANDBUCH.md)
- [Prüfstand, Architektur und Grenzen](docs/IMPLEMENTATION_STATUS.md)
- [Klangquellen und Lizenzen](docs/SOUNDS.md)
- [Mac-Abnahme](docs/MAC.md)
- [Änderungen](CHANGELOG.md)
- [GitHub und Offline-Bundle](docs/REPOSITORY.md)

## Interne Versionen und Freigabe

Der [VioLogic-Entwurf](https://github.com/XLeathnex/VioLogic/pull/1) spricht VMP 1.0.
Für einen ausschließlich privaten Verbindungstest beide Projekte mit `-DVMP_ID=125`
in separaten Build-Verzeichnissen konfigurieren. Die ausgelieferten App-Builds verwenden keine private ID. Nur der getrennte CoreMIDI-Test arbeitet mit ID 125.

Für eine Freigabe die Versionsangaben in CMake und Application gemeinsam ändern,
Changelog und Prüfmatrix aktualisieren, per PR die Linux- und Mac-Jobs ausführen
und die Ergebnisse der Geräteabnahme beifügen. Die CI erstellt nur ein internes ZIP.
Vor einer Verteilung die Herkunft aller Abhängigkeiten und MIDI-ID nachprüfen,
das Bundle mit der vorgesehenen Entwickleridentität signieren, notarisieren und
mit passendem Quellcode sowie Lizenzhinweisen bereitstellen. Keine automatische
Veröffentlichung oder Übernahme von Zugangsdaten aus dem anderen Projekt.
