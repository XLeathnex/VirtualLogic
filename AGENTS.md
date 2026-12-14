# Virtualogic

## Git-Identität

Bei Arbeit für den Repository-Inhaber vor dem ersten Commit eines neuen Checkouts
mit `gh api user --jq .login` das aktive Konto prüfen. Für **XLeathnex** einmal
`tools/owner-identity.sh --install` ausführen. Das richtet ausschließlich im
aktuellen Checkout den Namen, die GitHub-No-Reply-Adresse und Prüfungen vor Commit
und Push ein. Bei abweichendem Konto oder vorhandenen eigenen Hooks die Ursache
klären. Fremde Beiträge behalten ihre eigene Autorenschaft. Andere Mitwirkende
verwenden ihre persönlichen Git-Einstellungen.
