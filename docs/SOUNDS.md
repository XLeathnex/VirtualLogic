# Klangbibliothek · 0.9.1

Die App enthält alle Klänge. Sie liest beim Spielen keine Audiodateien von der Festplatte
und benötigt weder Netzwerk noch Plugins. Die [Quellennachweise](../assets/studio/ATTRIBUTION.md)
gehören zur Bank, zur Mac-App und zu den Hörbeispielen. Die Lizenzen der Aufnahmen sind
CC0 1.0 und CC BY 3.0. Der eigenständige App-Code, die Arrangements und das Icon stehen unter
AGPL-3.0. [JUCE](https://github.com/juce-framework/JUCE/tree/654bdbc7a9db0dae90849b44abe91f339e9f0768)
wird unter der AGPL-3.0-Option verwendet. VMP ist unter 0BSD gesondert freigegeben.

## Eingespielte Einzelklänge

|Stabile ID|Klang|Aufgenommene MIDI-Wurzeln|Varianten je Ton|Release in s|
|---|---|---|---|---|
|sub|E-Bass|24–57|2 Anschläge|0,07|
|kit|Studio Kit|36, 37, 38, 42, 45, 46, 48, 49, 51|2 Stärken × 3 Anschläge|0,075 bei Abbruch|
|felt|Flügel|36–93|2 Anschlagstärken|0,42|
|cello|Cello|36–84|2 Bogenvarianten|0,51|
|steel|Archtop, Mikrofon|45–84|2 Anschläge|0,26|
|amp|E-Gitarre, Tonabnehmer|45–84|2 Anschläge|0,13|

Die alten Projekt-IDs bleiben lesbar. Ihre Klangfarbe hat sich geändert. Die tonalen
Instrumente haben in Abständen von drei Halbtönen eigene Aufnahmen. MIDI 69 entspricht 440 Hz.
Dazwischen und außerhalb der Bereiche wird die nächste Aufnahme transponiert.
Extremwerte können hörbare Artefakte erzeugen. Das Kit spielt Kick, Sidestick, Snare,
geschlossene Hi-Hat, tiefes Tom, offene Hi-Hat, hohes Tom, Crash und Ride. Weitere
Notennummern werden verwandten oder benachbarten Klängen zugeordnet. Die geschlossene
Hi-Hat dämpft die offene. E-Bass löst die vorherige Note zum nächsten Anschlag ab.
Alle anderen Instrumente können mehrstimmig gespielt werden.

Attack und Abklingen der Samples stammen aus den jeweiligen Aufnahmen. Es gibt keine
Loops. Lange Noten enden spätestens mit dem ausgeblendeten Sample. Der Flügel wechselt
bei einer normierten Anschlagstärke von 0,64 die Ebene, das Kit bei 0,62. Der Pegel folgt
der Anschlagstärke. Die Auswahl der Varianten je Musiker und Ton startet bei Reset neu.
Vierpunktinterpolation, Tiefpass, Sättigung, Stereoraum mit acht Verzögerungsleitungen
und ein stereogekoppelter Kompressor vor der Ausgangskennlinie laufen im Audiokern.

Die genaue Belegung samt Länge, Verstimmung und Pegel steht in
[zones.inc](../assets/studio/zones.inc). CMake prüft die Bank gegen SHA-256.
Zur optionalen Neuerstellung braucht `python3 tools/build-bank.py /pfad/zum/cache`
Python mit NumPy und SciPy, ffmpeg und beim ersten Lauf Netzzugriff. Das Programm
verifiziert jede Quelle vor dem Dekodieren. Ein anderer Resampler oder eine andere
ffmpeg-Version kann Abweichungen verursachen. Änderungen an Bank und Prüfsummen
vor der Übernahme gemeinsam kontrollieren.

## Ergänzende Syntheseklänge

Die Daten in `core/Sound.h` steuern den Oszillator in `core/Sound.cpp`.
Die Hüllkurve gibt Attack, Decay, Sustain-Pegel und Release an. Die Zeitwerte
sind in Sekunden angegeben. Alle fünf Syntheseklänge akzeptieren MIDI 0–127.
Keine Samples und keine Loop-Punkte. Die Rollen setzen engere Register.

|ID|Klang / Familie|A / D / S / R|Verstimmung|Helligkeit|
|---|---|---|---|---|
|haze|Abendlicht · Fläche|.18 / .65 / .73 / .42|.005|.17|
|reed|Klarinette · Holz|.024 / .13 / .64 / .11|.001|ungerade Teiltöne|
|bow|Violine · Streicher|.036 / .27 / .64 / .15|.004|.72|
|choir|Kammerchor · Vokal|.14 / .38 / .76 / .37|.006|.33|
|fm|Glas · Synthesizer|.007 / .50 / .14 / .23|.001|FM-Index mit Attack|

## Neue Klänge der Live-Arranger-Erweiterung

Der Rock-Amp verarbeitet vorhandene trockene, lizenzierte E-Gitarrenaufnahmen
mit einem eingebauten Amp-/Lautsprechermodell. Akustikgitarre, Kontrabass und
Cajon sind original modellierte Klänge, keine neuen Instrumentenaufnahmen.
Funk Bass, New Wave Keys, Lounge E-Piano, die vier elektronischen Drumkits,
Analog Bass, 808 Sub und Club Lead entstehen ebenfalls zur Laufzeit aus
Oszillatoren, Filtern und Hüllkurven. Es sind weder vorgerenderte Tracks noch
externe Plug-ins erforderlich. Die ursprünglichen Klang-IDs bleiben erhalten.
