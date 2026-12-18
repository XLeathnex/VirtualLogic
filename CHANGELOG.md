# Änderungen

## In Vorbereitung · Klang, Spielweise und MIDI
- Eigene Groove- und Arrangementprofile für Chill-Lounge, Electro-House, Techno, Hard Techno und Rap-Begleitung. Die Musiker behalten frei gewählte Klänge, wenn der Stil wechselt.
- Klangpakete getrennt von Rolle, Spielweise und Songstil. Einzelne Klangwahlen lassen sich festhalten. Pro Musiker lassen sich Anschlag, Timing und Notenlänge dosieren.
- Projektformat 4 liest ältere Versionen. Die bestehenden Demos erzeugen im bisherigen Arrangeur-Modus dieselben Audiodaten wie zuvor.
- Getrennte Anzeigen für Melodie und Akkorde, MIDI-Eingangsmonitor und Erläuterungen an Reglern. In der öffentlichen Version bleibt Standard-MIDI auch ohne SysEx nutzbar.
- Bis zu zwei virtuelle MIDI-Ausgänge für MainStage und andere MIDI-Instrumente. Routen gelten für die laufende Sitzung. Kein automatischer Versand oder Export der Monitorinformationen.
- Linux-Softwaretests ersetzen keine Prüfung mit realem macOS, MainStage und Instrument. Noch kein neuer Release.

## 0.9.1 · Band und Arrangement

- Sechs Instrumente aus 208 Einzelaufnahmen mit Quellen, Lizenzen und geprüftem Bankformat.
- Neue Partituren für Leuchtspur und Nachtfahrt. Eigenständige Stimmen, Bass und Schlagzeug mit gemeinsamen Akzenten, Gitarrenpicking, Gegenstimmen und zeitversetzte Akkorde.
- Stereo-Raum, gemeinsame Dynamikregelung und kontrolliertes Abstoppen von Bass und Hi-Hat.
- Live-Modus ohne feste Motive für die eigene Melodiestimme. Projektformat 3 liest auch ältere Dateien. Der Klang älterer Projekte ändert sich.
- Live-Wechsel lösen automatisch erzeugte Begleitstimmen. Beim Wiedereinsatz der Geige endet die freie Antwort. Nach abgelaufenem VMP-Kontext greift die Songtonart.
- Eindeutige VioLogic-VMP-Quelle nach Kennungswechsel erneut verbinden. Zusätzlicher virtueller Porttest auf macOS.
- Stimmen pro Audioblock gruppiert. Ein alter Audioaufruf kann den Folgestart nicht mehr vorziehen oder beenden.
- Treiberlatenz, XRuns und Zeitüberschreitungen in der Geräteansicht. Neuer Testmodus `--audio-check`.
- Musikalische Beurteilung und reale Bühnenabnahme stehen aus.

## 0.9.0 · Interner Prüfstand

- Eigenständige native Anwendung mit lokaler Synthese, zwei Arrangements und sieben Ansichten.
- VMP 1.0, Standard-MIDI, interner Transport und externe Clock. Private SysEx-ID ausschließlich per Build-Option.
- Projektformat 2 mit symbolischen Klang-IDs und geschützten Akkorden. Format 1 der Demos bleibt lesbar.
- Offline-Renderer, Protokoll-, Musik-, Mischpult- und Belastungstests. Reale Bühnenabnahme offen.
