# Die Band in MainStage spielen lassen

Unter **Geräte → MIDI-Ausgang** die virtuellen Ausgänge einschalten. In
MainStage den Eingang **Virtualogic Band A** oder **Virtualogic Band B**
und den zum Musiker passenden MIDI-Kanal wählen. Beispiel: Bass auf Band A,
Kanal 2, und Klavier auf Band A, Kanal 3. Pro Ausgang gibt es 16 Kanäle.
Eine Port-/Kanalkombination darf nur einem Musiker gehören.

- **Nur intern**: wie bisher, ohne MIDI-Ausgabe.
- **Intern + MIDI**: der interne Klang und das externe Instrument spielen.
- **Nur MIDI**: MainStage ersetzt den internen Klang. Ist der gewählte
  virtuelle Ausgang nicht verfügbar, bleibt der interne Klang an.
- Routen gelten für die laufende Sitzung bis zum nächsten Projektwechsel.
  Sie stehen nicht in der Projektdatei und sind beim Öffnen zunächst aus.

Die virtuellen Quellen geben Noten und deren Anschlagstärke aus, kein
Audio, keine VMP-Kontextdaten und keine MIDI-Clock. Notenlänge und Einsatz
folgen der Begleitung; auch Vorhören nutzt die gewählte Route. Stumm und Solo
wirken auch auf diese Noten; Pegel,
Panorama und Klangbearbeitung betreffen nur den internen Klang. Keine
MainStage-Rückleitung auf einen Virtualogic-Eingang legen. Die beiden
eigenen Bandquellen sind aus der Eingangszuordnung ausgeschlossen.

Bei Stopp, Panik, Clock-Verlust, Geräte-Stopp oder einer Routenänderung
werden bereits gespielte MIDI-Noten am bisherigen Ausgang beendet und
noch ausstehende Noten verworfen. Ein Presetwechsel im externen Host ist
kein Routenwechsel der App: dort vor dem Umschalten den Transport stoppen.
