# Git-Übergabe

Die App heißt **Virtualogic**. Das dafür bereitgestellte öffentliche Repository
[XLeathnex/VirtualLogic](https://github.com/XLeathnex/VirtualLogic/tree/feature/live-band)
hat ein zusätzliches L. Der Prüfstand liegt auf `feature/live-band`. Der Ausgangsstand
auf `main` enthält die Lizenz. Für die App den Entwicklungszweig verwenden.

```sh
git clone -b feature/live-band https://github.com/XLeathnex/VirtualLogic.git Virtualogic
cd Virtualogic
git fsck --full
```

[Anleitung zum Bauen](../README.md). Der gemeinsam genutzte Vertrag VMP 1.0 liegt
in diesem Repository unter `docs/protocol`. Der [Gegenentwurf für VioLogic](https://github.com/XLeathnex/VioLogic/pull/1)
enthält den gleichen Stand. Für die optionale Integrationsprüfung VioLogic auf
`feature/vmp-routing` als Nachbarverzeichnis auschecken und `tools/interop.sh ../VioLogic` starten.

Wer ein vollständiges Offline-Bundle erhalten hat, kann es stattdessen mit
`git clone -b feature/live-band Virtualogic.bundle Virtualogic` auschecken.
