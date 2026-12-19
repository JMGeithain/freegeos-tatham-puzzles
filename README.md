# Tatham Puzzles für PC/GEOS (FreeGEOS)

Alle 40 Rätsel aus **Simon Tathams Portable Puzzle Collection** als
native PC/GEOS-Programme, deutsch und englisch.

- Originalrätsel: **Simon Tatham und Mitwirkende**
  (https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
  Originalversion 20260923.616da16, MIT-Lizenz (siehe `LICENSE`).
- PC/GEOS-Fassung 0.3: **Daniel Nesbitt** – native Oberfläche mit
  Menüs, Dialogen, Hilfe, eigenen Symbolen und Dokumentanbindung.
  Vielen Dank dafür!
- Version 0.4 (19. Dezember 2026): Vollbild per F11, Schutz vor
  Abstürzen bei zu großen Rätseln, Systemschriften (Berkeley/
  University) auf dem Spielfeld, ESC in allen Dialogen.
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.4.md`.

## Installation

1. PC/GEOS beenden.
2. Nur eine Sprache installieren (Deutsch **oder** English; gleiche
   Kennungen und Spielstände).
3. `fertig/Deutsch/WORLD/PUZZLES` (oder `fertig/English/...`) in den
   `WORLD`-Ordner der GEOS-Installation kopieren, sodass die 40
   `.GEO`-Dateien in `WORLD\PUZZLES` liegen. Eine 0.3-Installation
   wird damit ersetzt; alte und neue Dateien nicht mischen.
4. GEOS starten, World → Puzzles öffnen, Spiel doppelklicken,
   mit **Neu** ein Rätsel beginnen.

Alternativ enthält das Release-Paket
`freegeos-tatham-puzzles-0.4.zip` dieselben Dateien mit
`LIESMICH.TXT`, Handbüchern und `SHA256SUMS`. Das ursprüngliche
0.3-Archiv von Daniel Nesbitt liegt als Release-Asset bei.

## Bedienung

- **F11**: Vollbild ein/aus (Ansicht-Menü), **ESC**: Vollbild
  verlassen / Dialog schließen
- **F1**: Spielanleitung, **F3**: Beenden
- Strg+N/O/S, Strg+Umschalt+S, Strg+Z/Y, Strg+Q wie üblich
- Fenster frei vergrößerbar; das Spielfeld wächst mit.
- Zu große benutzerdefinierte Felder oder Spiel-IDs werden mit
  einer Meldung abgelehnt, statt das Spiel zu beenden (in 0.3
  stürzte z. B. Galaxies 200x15 mit „Ein Rätselfeld überschreitet
  32 KB“ ab). Alle Vorgaben bleiben spielbar.

Regeln aller 40 Spiele: Hilfe im Spiel und `Handbuecher/`.

## Inhalt dieses Repositorys

- `fertig/` – die 40 `.geo` je Sprache unter `WORLD/PUZZLES`
- `Handbuecher/` – Spielanleitungen DE/EN (CP850, CR+LF, 8.3)
- `Source/` – Quellcode: `upstream/` Original-Engines,
  `geos/` gemeinsame PC/GEOS-Oberfläche, `localization/`,
  `icons/`, `tools/` Bauskripte, `docs/` Anleitungen und
  Bauanleitung (`docs/BUILD.txt`), `tests/` Prüfskripte
- `Screenshots/`, `CHANGELOG.md`, `TESTBERICHT-0.4.md`, `LICENSE`

Nicht enthalten (Begründung im Testbericht): die
Verification-Rohdaten und Debug-`.sym` der 0.3 sowie die
Test-Ergebnisartefakte (zusammen über 200 MB) und das
Originalarchiv (Release-Asset).

## Bauen

Perl, GOC, Open Watcom und Glue aus dem PC/GEOS-SDK; genaue
Versionen und Kommandos stehen in `Source/docs/BUILD.txt`.
Gebaut wurde 0.4 mit dem lokalen SDK-Checkout f0d0740dff1c
(2026-12-05) statt der in BUILD.txt gepinnten Version; die
Abweichung ist im Testbericht vermerkt.
