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
- Version 0.8 (20. Dezember 2026): Polygone und Kreise werden
  selbst rasterisiert (Füllung als Rechteck-Streifen, Umriss
  als Linien) statt über die Polygon-/Ellipsen-Aufrufe des
  Grafiksystems, nachdem Johannes' Diagnose-Fifteen (0.7) bei
  „Diag 5: erstes Zeichnen“ einfror und alle fehlerhaften
  Spiele beim ersten Bild Polygone/Kreise zeichnen, alle
  laufenden nur Rechtecke, Linien und Text. Starker Verdacht,
  nicht bewiesen (in Basebox nicht reproduziert).
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.8.md`.
- Version 0.9 (20. Dezember 2026): Farben-Pfad ganzzahlig
  statt sqrt/double (Diagnose-Fifteen 3: KR-09 bei
  „Diag 5b1: vor Farben“), sqrt/Trig im Neu-/Erstbild-
  Pfad durch ganzzahlige Rechnung und Tabellen ersetzt,
  „library math“ ausdrücklich deklariert. Ursache
  unbewiesen, Retest auf dem GLOBALPC steht aus.
- Version 0.10 (20. Dezember 2026): Fifteen 0.9 stürzt bei
  Johannes bei „Neu“ erstmals nicht mehr ab, Net läuft
  sogar gelöst; Infobox neu in bewährter Bauart („Info
  über <Spiel>“, Textobjekt mit Rollbalken, ESC/OK),
  Typ > Vorgaben als echtes Untermenü, blaue Ein-Zeilen-
  Listen behoben, flackerfreier Bildaufbau, Signpost und
  alle übrigen erreichbaren sqrt/Trig-Stellen aller 40
  Spiele ganzzahlig, Hilfe-Texte als Textdateien
  (Hilfe-Texte/, hilfe-texte.zip). Nichts hochgeladen;
  Retest steht aus. Einzelheiten in `CHANGELOG.md`,
  Testergebnisse in `TESTBERICHT-0.10.md`.
- Version 0.11 (22. Dezember 2026): Johannes hat 0.10
  bestätigt („Alles funktioniert prima 1 bis 5.“). Menüs
  aller Spiele PC/GEOS-like wie Snake/Vier im SDK:
  Spiel-Menü mit Kurzanleitung und Info über <Spiel>,
  Optionen mit echten Knöpfen/Häkchen, Einstellungen und
  Benutzerdefiniert mit allen Einträgen als echten
  Zeilen, abschaltbarer Startbildschirm „Kurzanleitung“
  statt Hilfe (kein Hilfe-Menü, kein Fragezeichen-Knopf).
  Nur Solo, Bridges, Black Box, Mines, Undead, Unequal
  und Loopy haben zusätzlich „Hilfe“ im Spiel-Menü für
  die in GeoWrite zu bauende Hilfedatei. Nichts
  hochgeladen; Retest steht aus. Einzelheiten in
  `CHANGELOG.md`, Testergebnisse in `TESTBERICHT-0.11.md`.
- Version 0.12 (22. Dezember 2026): Neu/Oeffnen-Box nur
  noch bei Solo, Bridges, Black Box, Mines, Undead,
  Unequal und Loopy (die sieben mit vorgesehener
  GeoWrite-Hilfe); die anderen 33 Spiele starten direkt
  mit einem neuen Raetsel ohne Box und ohne
  Fragezeichen. Neu und Oeffnen als eigene Punkte im
  Spiel-Menue. Nichts hochgeladen; Retest steht aus.
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.12.md`.
- Version 0.13 (22. Dezember 2026): Hilfeknopf oben
  rechts im Hauptfenster fuer Solo, Bridges, Black Box,
  Mines, Undead, Unequal und Loopy (die sieben mit
  vorgesehener GeoWrite-Hilfe); die anderen 33 Spiele
  unveraendert ohne Neu/Oeffnen-Fenster und ohne
  Hilfeknopf. Infobox entschlackt auf Spielname,
  Version, Logo, Simon Tatham, Daniel Nesbitt und
  MIT-Lizenz. Nichts hochgeladen; Retest steht aus.
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.13.md`.
- Version 0.14 (22. Dezember 2026): Speicher-
  Anmeldung korrigiert. Bis 0.13 meldete jedes Spiel
  250 K Heap-Bedarf an (heapspace 16000 ohne k wurde
  als Paragraphen gelesen), obwohl es nur etwa
  45-72 KB braucht; mehrere Spiele gleichzeitig
  gaben KR-16. Jetzt ehrliche 64k, Loopy/Mines/Pearl
  96k, kleinerer Stapel, Kurzanleitung/Infobox-Text
  wird beim Schliessen freigegeben. In Basebox gehen
  fuenf Spiele gleichzeitig (vorher drei bis vier).
  Nichts hochgeladen; Retest steht aus.
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.14.md`.
- Version 0.14.5 (31. Dezember 2026): KI-Zeile in
  allen Infoboxen (0.14.1), KR-16 beim Speichern
  eines grossen geloesten Net-Feldes behoben
  (0.14.2), echte PC/GEOS-Hilfe fuer Solo, Bridges,
  Black Box, Mines, Undead, Unequal und Loopy nach
  USERDATA\HELP und Info-Fenster wie Skat ohne
  Scrollbalken-Textfeld (0.14.3), alle Dialog-
  Hilfe-Kontexte der Neu/Oeffnen-Box ergaenzt,
  HP-02 behoben (0.14.4), weniger Speicher je Spiel,
  mehrere Spiele gleichzeitig ohne KR-16 (0.14.5).
  Einzelheiten in `CHANGELOG.md`, Testergebnisse in
  `TESTBERICHT-0.14.5.md`.

## Installation

1. PC/GEOS beenden.
2. Nur eine Sprache installieren (Deutsch **oder** English; gleiche
   Kennungen und Spielstände).
3. `fertig/Deutsch/WORLD/PUZZLES` (oder `fertig/English/...`) in den
   `WORLD`-Ordner der GEOS-Installation kopieren, sodass die 40
   `.GEO`-Dateien in `WORLD\PUZZLES` liegen. Eine ältere Installation
   wird damit ersetzt; alte und neue Dateien nicht mischen.
4. Die sieben Hilfedateien aus `fertig/Deutsch/USERDATA/HELP`
   (oder `fertig/English/...`) nach `USERDATA\HELP` kopieren;
   ältere Hilfedateien mit denselben Langnamen vorher löschen.
5. GEOS starten, World → Puzzles öffnen, Spiel doppelklicken,
   mit **Neu** ein Rätsel beginnen.

Alternativ enthält das Release-Paket
`freegeos-tatham-puzzles-0.14.5.zip` dieselben Dateien mit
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
  und die sieben Hilfedateien je Sprache unter `USERDATA/HELP`
- `Hilfe-Quellen/` – änderbare Quellen der sieben Hilfen DE/EN
- `Hilfe-Texte/` – Anleitungen aller 40 Spiele als Textdateien
- `Handbuecher/` – Spielanleitungen DE/EN (CP850, CR+LF, 8.3)
- `Source/` – Quellcode: `upstream/` Original-Engines,
  `geos/` gemeinsame PC/GEOS-Oberfläche, `localization/`,
  `icons/`, `tools/` Bauskripte, `docs/` Anleitungen und
  Bauanleitung (`docs/BUILD.txt`), `tests/` Prüfskripte
- `Screenshots/`, `CHANGELOG.md`, `TESTBERICHT-*.md`, `LICENSE`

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
