# Git-Übergabe

Die Entwicklung liegt auf `feature/live-band`. `main` enthält den initialen Lizenzstand.
Beide Referenzen sind im vollständigen Git-Bundle enthalten. Das Quellcode-ZIP entspricht
der Spitze des Entwicklungsbranches und enthält keine Git-Metadaten.

## Aus dem Bundle klonen

Im Verzeichnis der heruntergeladenen Datei ausführen.

```sh
git clone -b feature/live-band Virtualogic.bundle Virtualogic
cd Virtualogic
git branch main origin/main
git fsck --full
git log --oneline --all
```

Der lokale Checkout, in dem das Bundle erzeugt wurde, besitzt bereits beide Branches.
Die Schritte zum Klonen sind dort nicht erforderlich.

## In ein leeres GitHub-Repository übertragen

Nur für ein bestätigtes privates, leeres Repository des vorgesehenen Kontos.
Bei vorhandener Historie zuerst die Änderungen vergleichen und auf einen eigenen
Branch übertragen. Die folgenden Befehle gelten für einen frischen Bundle-Klon.

```sh
git remote rename origin bundle
git remote add origin https://github.com/XLeathnex/Virtualogic.git
git ls-remote origin
```

Bei leerer Ausgabe und erfolgreicher Verbindung zuerst den Startstand übertragen.
Dann den Entwicklungsbranch hochladen und einen Entwurf gegen main öffnen.

```sh
git push -u origin main
git push -u origin feature/live-band
gh pr create --draft --base main --head feature/live-band \
  --title "Virtualogic 0.9 · Eigenständige Band mit VMP 1.0" \
  --body "Siehe docs/IMPLEMENTATION_STATUS.md und https://github.com/XLeathnex/VioLogic/pull/1. Geräte- und Bühnenabnahme ausstehend."
```

Den Gegenverweis im VioLogic-Entwurf erst ergänzen, sobald der zweite PR existiert.
Keine Zugangsdaten ins Repository übernehmen.
