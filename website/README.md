# ThinkCad Website

Statische Produktseite für ThinkCad (HTML, CSS, JavaScript – kein Build-Schritt).

```
website/
├── index.html
└── assets/
    ├── css/styles.css
    ├── js/main.js
    └── img/          # Screenshots (WebP), Logo, Nyra, Favicons
```

## Lokal ansehen

```sh
cd website
python3 -m http.server 8000
# http://localhost:8000
```

## Vor dem Veröffentlichen

- **Kontakt:** In `assets/js/main.js` die Konstante `CONTACT_EMAIL` setzen, dann zeigen alle „Lizenz anfragen“-Buttons auf eine E-Mail.
- **Impressum & Datenschutz:** Für eine öffentliche Seite in Deutschland Pflicht – Seiten ergänzen und im Footer verlinken.
- **Neue Version:** Versionsnummer und Download-Links (`v1.3.8`) in `index.html` anpassen, Neuigkeiten-Karten aktualisieren.

## Hosting

Der Ordner kann direkt über GitHub Pages, Netlify oder Cloudflare Pages ausgeliefert werden.
