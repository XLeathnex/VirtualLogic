# Klang- und Lizenzmanifest

Alle zehn Klänge sind eigene, lokal berechnete Synthesepatches. Es gibt keine Samples
Dritter und keine nachzuladenden Instrumente. Quellcode, Klangparameter, Demos und
das in diesem Projekt gezeichnete Icon stehen unter AGPL-3.0. Der Framework-Code
von [JUCE](https://github.com/juce-framework/JUCE/tree/654bdbc7a9db0dae90849b44abe91f339e9f0768)
wird unter der AGPL-3.0-Option verwendet. Dessen Lizenzhinweise zu eingebundenen
Komponenten bei Weitergabe mitliefern. VMP ist unter 0BSD gesondert freigegeben.

Verbindliche Parameter in `core/Sound.h`, Umsetzung in `Synth::sample`.
Der Tongenerator ist chromatisch gestimmt, Referenz A4 = MIDI 69 = 440 Hz.
Es gibt keine Sample-Root, keine Loop-Punkte und keine Velocity-Layer.
Alle Patches akzeptieren MIDI 0–127, die Rollen setzen engere Register.
Velocity wirkt kontinuierlich auf Amplitude und bei tonalen Klängen auf Obertöne.
Die Hüllkurve gibt Attack und die Zeitkonstantenparameter für Decay und Release in Sekunden
an. Sustain ist der relative Haltepegel. Die Werte beschreiben die Syntheseparameter,
keine gemessenen akustischen Instrumente.

|ID|Klang / Familie|A / D / S / R|Verstimmung|Helligkeit|
|---|---|---|---|---|
|sub|Kontrabass · Bass|.006 / .21 / .54 / .11|.001|.18|
|kit|Studio Kit · Schlagzeug|.001 / .16 / 0 / .075|0|separates Rauschmodell|
|felt|Filzklavier · Tasten|.004 / .39 / .08 / .18|.002|.24|
|cello|Cello · Streicher|.09 / .33 / .83 / .24|.003|.58|
|steel|Stahlsaiten · Gitarre|.002 / .20 / .08 / .125|.001|.65|
|haze|Abendlicht · Fläche|.18 / .65 / .73 / .42|.005|.17|
|reed|Klarinette · Holz|.024 / .13 / .64 / .11|.001|ungerade Teiltöne|
|bow|Violine · Streicher|.036 / .27 / .64 / .15|.004|.72|
|choir|Kammerchor · Vokal|.14 / .38 / .76 / .37|.006|.33|
|fm|Glas · Synthesizer|.007 / .50 / .14 / .23|.001|FM-Index mit Attack|

Das Kit belegt die Bereiche bis 37 mit Kick, 38–41 mit Snare und ab 42 mit Hi-Hat.
Die Klänge sind stilisierte Instrumente. Der Hörtest mit einer realen Geige steht aus.
