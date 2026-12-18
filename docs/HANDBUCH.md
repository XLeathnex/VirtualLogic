# Handbuch · Virtualogic

## Spielen und dirigieren

Im **Song**-Betrieb gilt die gespeicherte Akkordfolge. **Live** berücksichtigt die Eingänge unter
Geräte. Ohne Eingang spielt die Band weiter. Halten friert den gültigen Akkord ein. Bei aktiviertem
Schutz haben feste Songakkorde Vorrang. Offene Zellen lassen externe Akkorde zu. Ohne Schutz
ersetzt ein erkannter Keyboard-Akkord den VMP-Akkord, dieser wiederum den Songakkord.
Ein einzelner Melodieton moduliert die Harmonie nicht.

**Live · Mitspielen** behält die geschriebenen Motive bei. Bei externen Akkorden können
feste Melodien daher bewusst außerhalb der neuen Harmonie liegen. Für eine eigene
Geigenstimme **Live · Ohne Motive** wählen. Dann werden auch die Spuren mit festem
Bassriff oder Solo vom Begleitmodell gespielt. Ein Zurückschalten stellt die geschriebenen
Stimmen wieder her. Projektformat 3 speichert diese Wahl und liest auch die Formate 1 und 2.

Bei **Leuchtspur** spielt Musiker 7 das Klavierthema, 5 das Zwischenspiel und 4 das
Cellosolo. Bei **Nachtfahrt** spielen 7 und 5 E-Gitarre, 1 spielt das Bassriff und 3
übernimmt den Break. Die betreffenden Noten stehen im jeweiligen Teil unter Motiv.
Für den Schlussakkord **Loop** ausschalten. Unter **Geräte → Klangquellen** finden
sich die Angaben zu den Aufnahmen. [Klangumfang und Lizenzen](SOUNDS.md).

Dichte bestimmt, welche Rollen und zusätzlichen Anschläge einsetzen. Energie verändert Anschlag
und rhythmische Ausgestaltung. Interaktion bestimmt den Einfluss von Aktivität und Stärke der
Melodie. Originalität ändert melodische Sprünge und zusätzliche Ereignisse.
**Fill** verdichtet die Schlagzeugfigur, **Break** lässt vier Sechzehntel frei, **Aufbau** steigert
die Energie über 16 Schritte. **Antwort** bevorzugt die Antwortrolle nach einer Melodiepause.
Weiter und Zurück wechseln die Position auf der nächsten Zählzeit. Mit Stumm läuft der Transport
weiter, bei Stopp klingen Stimmen aus. Panik leert auch die Hallpuffer.

**Übernehmen** unter A oder B speichert die globalen Werte, Pegel und Aktivität des Ensembles.
Der Regler dazwischen interpoliert die Szenen. Bei automatischer Überblendung den Master beider
Szenen vorab kontrollieren.

## Song und Motive

Text- und Zahlenfelder mit Return bestätigen. Rückgängig und Wieder stellen Bearbeitungsschritte
dieser Sitzung wieder her. Titel und Namen sind auf 128 UTF-8-Bytes begrenzt.
Ein Teil enthält bis zu 4096 Zählzeiten und wird 1–128 Mal wiederholt.
Bei 4/4 und 3/4 ist eine Zählzeit eine Viertelnote, bei 6/8 eine Achtelnote. BPM bezeichnet Viertel pro Minute.
Die Taktwahl ändert die Gruppierung der Zellen. Die Länge lässt sich im Feld Beats ändern.
Die Pfeile blättern in Gruppen von 16 Zellen. Bei laufendem Transport ist die aktuelle Zelle gelb,
die gewählte mintfarben. Die Folge verweist auf Teile. Eine Kopie kann unabhängig bearbeitet werden.

Die Schreibweise ist international. B und H stehen für H, Bb für deutsches B. Erlaubt sind
Dur ohne Zusatz, m, dim, aug, sus, sus2, sus4, 6, m6, 7, maj7, m7, add9, madd9, 9, m9, maj9, dim7 und m7b5.
Ein Basston kann nach dem Schrägstrich stehen. Punkt verlängert die vorige Zelle, Fragezeichen
lässt die Harmonie offen, Bindestrich oder N.C. lässt die Begleitung pausieren.

Unter **Motiv** einen Musiker wählen. Schrittpositionen beginnen bei null und zählen Sechzehntel.
Die Länge ist die Loop-Dauer. Für mehrstimmige Figuren mehrere Noten mit identischem Start anlegen.
MIDI-Import übernimmt Note-On/Off-Paare aller Spuren einer PPQ-Datei (bis 2 MiB) auf diesem Raster.
Import ersetzt das Motiv nach Bestätigung. Fix erhält Ton, Anschlag und Länge. Eine ausdrücklich
aktivierte Transposition folgt der Grundtonverschiebung. Variieren und Entwickeln erlauben
zunehmende Änderungen. Das Zielmenü verschiebt das Motiv zu einem freien Musiker desselben Teils.

## Band und Mixer

Pro Musiker sind Rolle, Klang, Register, Gruppenindex, Persönlichkeit, Aktivität, Dynamik,
Notenlänge, Pegel und Panorama getrennt. Bis zu 24 Plätze. Duplizieren erzeugt eine eigene ID.
Vorhören verwendet den Kanal einschließlich seiner Mute-/Solo-Einstellung. Bei einem oder mehreren
Solos bleiben nur diese hörbar. Mute hat Vorrang. Der Stereoausgang hat einen weichen Begrenzer,
der Clip-Zähler misst Überschreitungen vor der Begrenzung. Der Mixer ist horizontal scrollbar.

**Klang & Stil** kombiniert Stilprofile. Rhythmische Muster wechseln je Takt, Drive und Swing
werden gemittelt. Stimmungen wirken auf Dichte, Akzent und Notenlänge, das Tempo bleibt unabhängig.
Weirdness erlaubt zusätzliche Farben wie die None, Stiltreue begrenzt die Abweichung.
Improvisation beeinflusst Durchgänge, Variation den Seed bei Wiederholungen, Komplexität
die Zahl der Stimmen und Erweiterungen. Bewegung beeinflusst Register und Zwischenanschläge.
Humanize streut Anschlag und Zeitpunkt. Phrasen, Dynamik, Aktivität, Emotion und Freiraum
steuern Antwortlänge, Eingangspegelreaktion, Ausdünnung, Intensitätsbogen und Abstand zur Geige.
Breite skaliert das Panorama. Raum speist einen Stereohall mit acht gedämpften Verzögerungsleitungen.
Die Produktionswahl ändert Klangfarbe, Sättigung, Breite oder Raum.

### Klangpaket, Spielweise und Songcharakter

- **Band → Klangpaket** tauscht nur die Instrumentenklänge der nicht geschützten
  Musiker aus. Besetzung, Motive, Pegel, MIDI-Zuordnungen und der Song bleiben
  erhalten. Eine manuelle Klangwahl in Band oder Mixer schützt diesen Musiker
  automatisch. Den Schutz kannst du unter **Band** wieder lösen. **Eigene
  Auswahl** lässt die aktuellen Klänge stehen.
- **Band → Spielweise** bestimmt für jeden Musiker, wie er spielt, nicht womit:
  etwa Jazz für den Bass und New Wave für die Tasten. **Timing** streut kurze
  rollengerechte Verzögerungen, **Anschlag** variiert die Stärke und
  **Notenlänge variieren** lässt sie etwas voneinander abweichen. Die Regler
  wirken zusätzlich zum globalen Humanize; feste Motive bleiben unverändert.
- **Klang & Stil** bestimmt das gemeinsame Arrangement. So kann eine Ballade
  einen Funk Bass und New Wave Keys behalten. Neue Stile in dieser Ansicht:
  Chill-Lounge, Electro-House, Techno, Hard Techno und Rap (instrumental).
  Das sind live auf Akkorde und Transport reagierende Begleitregeln, keine
  fertigen Audiospuren und keine generierten Stimmen. Ein Stilwechsel ändert
  keine Instrumentenklänge. Für ein passendes Tempo oder Paket den BPM-Wert
  bzw. das Klangpaket getrennt wählen.

Alte Projekte laden weiterhin mit dem klassischen Arranger und ihren
ursprünglichen Klang- und Spielerwerten. Ein Wechsel bei Stil-Mix oder Stimmung
aktiviert den lebendigen Arranger. Ohne einen neuen Stil ist **Klassisch** weiter
wählbar. Projektformat 4 speichert die neuen Felder; die vorherige App-Version
kann ein Projekt im Format 4 nicht laden. Vor dem Überschreiben wichtiger
Bühnenprojekte eine Kopie behalten.

## MIDI, Pedale und Audio

Im Gerätebereich Melodie, Akkorde, Kontext, Clock und Pedale getrennt auswählen.
Als Melodiequelle nur einen Ausgang der Geige verwenden. VioLogic VMP darf zugleich Kontext
liefern. Kontext und Clock sind kanalunabhängig. Nur eine Clock aktivieren. Intern läuft die
lokale Zeitbasis. Bei externer Clock auf Start oder Continue warten. 24 Pulse entsprechen einer
Viertel. Bei einer Lücke von über 650 ms stoppt die Band. Erst nach erneutem Start weiterspielen.

**MIDI-Learn** öffnen, Ziel und gegebenenfalls Musiker wählen. „MIDI lernen“ aktivieren, einen
Controller bewegen, CC, Note oder Programm prüfen, dann „+ Zuordnung“ drücken.
Mehrere Einträge mit derselben Quelle bilden ein Makro. Beispiel für Pedal 1 sind Dichte und
Gruppenpegel, für Pedal 2 Interaktion und Emotion. Kurvenmitte ist linear, die Enden entsprechen
Exponenten von 0,25 und 4. Soft-Takeover wartet auf das Kreuzen des eingestellten Werts.
Ohne Toggle wirken Halten, Antwort und Stumm als Taster. Program Change hat keinen Loslasswert.
Zuordnungen werden im Song gespeichert. Global sichern und laden überträgt Zuordnungen zwischen
Songs auf diesem Rechner. Die konkrete Gerätewahl bleibt lokal.

Für zwei getrennte Stereowege nach MainStage oder Logic ein Interface mit mindestens vier
virtuellen Kanälen verwenden. VioLogic auf 1/2, Virtualogic auf 3/4 legen. Die beiden
Eingangsstrips ausschließlich auf den physischen Ausgang routen. Niemals auf denselben
virtuellen Eingang zurückführen. Ein 2-Kanal-Gerät reicht für genau einen Stereoweg.
Bei getrennten Geräten gemeinsame Rate und Clock prüfen, gegebenenfalls ein Hauptgerät mit
Driftkorrektur in Audio-MIDI-Setup erstellen. Testablauf und offene Punkte im Mac-Protokoll.

## Vorlagen und Projektgrenzen

**Band sichern** speichert lokal eine Besetzung mit Kanalwerten und den Spielerwerten beider
Szenen. **Band laden** lässt die Akkordfolge, globalen Parameter, Motive und Zuordnungen bestehen.
Fehlt in der Vorlage eine dafür benötigte Musiker-ID, wird die Übernahme abgebrochen.
**Klang sichern** speichert den gewählten Musiker einschließlich Rolle, Register, Ausdruck,
Mute, Solo und Mischung. **Klang laden** behält die ID des Zielkanals. Pro Typ gibt es einen
lokalen Speicherplatz. Für eine größere Sammlung vollständige Projekte unter eigenen Namen sichern.
Die sechs eingebauten Ensemblegrößen ersetzen nach Bestätigung auch Motive und Spielerzuordnungen.

Ein Projekt erlaubt bis zu 512 Teile, 4096 Folgepositionen, 512 Zuordnungen und 24 Spieler.
Je Teil und Spieler ist ein Motiv mit bis zu 4096 Noten möglich, insgesamt höchstens 65 536
Motivnoten und 8 MiB je Datei. Die Planung fasst 192 Anschläge pro Sechzehntel, der Synthesizer
96 gleichzeitige Stimmen. Bei sehr dichter Polyphonie kann er leise Stimmen ersetzen. Fixierung
schützt den Notentext vor Variation. Die Polyphoniegrenze und bewusst gesetzte Pausen gelten weiter.

## Eingänge und Fehler

- **Bend in Halbtönen** auf den Wert des Senders stellen, ab Werk 2, für VioLogic-MPE 48.
  Ein empfangener Pitch-Bend-Bereich per RPN 0 überschreibt den Wert für seinen Kanal.
  Bend beeinflusst Antworten und Abstand zur Geige. CC64 hält Noten pro Kanal.
- Unter **Klang & Stil** verwendet Auto-Scale eine hinreichend sichere VMP-Schätzung ab 68 von
  100. Extern übernimmt feste oder externe VMP-Tonarten. Ohne neuen sicheren Hinweis bleibt
  der letzte bestätigte Grundton während einer gültigen Sitzung erhalten. Wenn das
  Lebenszeichen oder die Tonartdaten ablaufen, gilt wieder die Songtonart. Halten
  behält den Akkord bis zum Lösen. Bei einem Akkordwechsel lässt die Band die
  automatisch erzeugten Stimmen ausklingen. Feste Motive bleiben bestehen.
  Die Clock-Einstellung betrifft die laufende Sitzung. Start beginnt vorne, Continue setzt nach
  empfangenem Stop oder einer Clock-Lücke fort. Lokaler Stop und Panic verwerfen die Position.
- Bleibt der Ausgang stumm, zuerst Gerät und Ausgangspaar, anschließend den Master, Stumm,
  Solo und die Szenenwerte prüfen. Nach einem Portverlust erneut verbinden, **Verbindungen prüfen**
  und den Transport neu starten. Bei falscher ID nur die Standard-MIDI-Verbindung verwenden.
- Nach einem Neustart von VioLogic kann der virtuelle Port eine neue Kennung haben.
  Virtualogic erkennt einen eindeutig benannten Port „VioLogic VMP“ für Melodie und
  Kontext wieder. Bei mehreren gleichnamigen Quellen die Auswahl manuell prüfen.
  Bei Pedalen und Keyboards zählt ausschließlich die gespeicherte Gerätekennung.
- **Plan fehlt** zählt Audioblöcke, in denen der nächste fällige Schritt nicht bereit war.
  Steigt der Zähler, den Puffer vergrößern und die Last prüfen. **Verluste** bezeichnet
  verworfene MIDI-Eingangspakete. **Lücken** weist auf Sprünge der VMP-Sequenz hin.

## Leistung beim Spielen

**Block** unter dem Mischpult zeigt an, wie viel der verfügbaren Zeit der letzte
Audioaufruf beansprucht hat. Bei 48 kHz und 128 Samples bleiben rund 2,67 ms.
Unter **Geräte** zählt **Über Budget** seit dem letzten Start des Audiogeräts,
wie oft der Callback die Blockdauer erreicht oder überschritten hat. Ein kurzer
Ausschlag allein beweist keinen hörbaren Aussetzer.

**Ausgang** zeigt die vom Treiber gemeldete Ausgangslatenz. Geige, Tonerkennung,
MIDI-Verbindung und weitere Hosts kommen hinzu. **XRuns** ist der Fehlerzähler
des Treibers, sofern verfügbar. „k. A.“ bedeutet, dass er keinen Wert liefert.
Bei steigenden Zählern den Puffer vergrößern und die Messung mit derselben
Besetzung wiederholen. Die gesamte Latenz lässt sich per Loopback messen.

## MIDI-Eingänge prüfen

In der Kopfzeile zeigen **Melodie** und **Akkorde** getrennt „aus“,
„getrennt“, „bereit“ oder „MIDI aktiv“. „Bereit“ heißt, dass der Eingang
offen ist. „MIDI aktiv“ zeigt, dass in den letzten zwei Sekunden auf
dem gewählten Kanal passende Standard-MIDI-Daten eingetroffen sind.
Ein einzelner Ton am Akkordport kann die Aktivitätsanzeige einschalten,
ist aber noch kein erkannter Akkord.

Unter **Geräte → MIDI-Eingangsmonitor** stehen Port, Kanalfilter, letzter
Nachrichtentyp und Anzahl. Der Knopf zum Zurücksetzen betrifft nur diese
Anzeige. Der Monitor speichert keine Noten oder Nachrichtenverläufe.
Der VMP-Abschnitt zeigt zusätzlich, ob die App aktuelle Kontextdaten
wie Tonart, Akkord oder Phrase empfangen hat. In der öffentlichen Version
ist Standard-MIDI ohne VMP-SysEx normal.
