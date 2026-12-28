# Tatham Puzzles 0.8 – Testbericht

Datum: 20. Dezember 2026
Grundlage: Simon Tathams Portable Puzzle Collection
(https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.
Vielen Dank an Johannes für den Diagnose-Lauf mit der
Diagnose-Fifteen aus 0.7: Fifteen fror bei ihm bei
„Diag 5: erstes Zeichnen“ mit weißer Spielfläche ein,
ohne Fehlercode.

## Befund: Polygon/Kreis trennt perfekt (Audit)

- Alle zehn bei Johannes fehlerhaften Spiele (Fifteen,
  Bridges, Cube, Galaxies, Mines, Loopy, Pearl,
  Black Box, Untangle, Net) rufen beim allerersten Bild
  draw_polygon und/oder draw_circle auf, also in
  geos/draw.c die Polygon-/Ellipsen-Aufrufe des
  Grafiksystems, unter Verschiebung, Clip-Rechteck,
  Dither-Farbabbildung und runden Linienenden.
- Alle vier laufenden Spiele (Dominosa, Filling, Flip,
  Solo) zeichnen beim ersten Bild nur Rechtecke, Linien,
  Text und Clip; ihre Polygon-/Kreisaufrufe kommen erst
  später (Animation, Bleistift-Hervorhebung, gesetzte
  Dominosteine, anfangs leeres Feld).
- Font-Hypothese widerlegt: Beide Gruppen nutzen
  University 24, fünf fehlerhafte Spiele zeichnen beim
  ersten Bild gar keinen Text. Kachelgröße trennt
  ebenfalls nicht.
- Reproduktion in Basebox negativ: 1280×1024 ISUI 64K,
  Fenster 545×465 und maximiert, 1/2/4 MB, Motif,
  256 Farben und TrueColor – kein Einfrieren, alles bis
  „Diag 6: fertig“. Ursache ist also starker Verdacht,
  nicht bewiesen; Johannes' Retest entscheidet.

## Änderung in 0.8

- geos/draw.c rasterisiert Polygone und Kreise selbst
  statt über die Polygon-/Ellipsen-Aufrufe des
  Grafiksystems: Füllung zeilenweise (Scanline,
  Even-Odd-Regel wie bisher ODD_EVEN) als gefüllte
  Rechteck-Streifen (GrFillRect), Polygon-Umriss als
  Linienzug (GrDrawLine je Kante), Kreis-Füllung als
  Rechteck-Streifen aus der Kreisgleichung, Kreis-Umriss
  als Liniensegmente (Sinus-Tabelle, kein Gleitkomma).
  Deutsch kommentiert (warum: Trennung fehlerhaft/
  laufend, Diag-5-Einfrieren; wie: Scanline-Schritte).
  Verschiebung/Clip bleiben im GState, Farben über
  colour(). Koordinaten werden geklemmt, Schnittpunkte
  in 32 Bit (long) gerechnet, alle Schleifen begrenzt
  (Höhenbereich, Punktzahl, feste Schnittpunkt-Obergrenze,
  Segmentzahl 12–72). Kein Speicheranforderungs-fatal()
  im Zeichenpfad (fester Puffer).
- Nachweis: Kein GrFillPolygon/GrDrawPolygon/
  GrFillEllipse/GrDrawEllipse mehr in Source/geos/
  (grep ohne Treffer, auch nicht in Kommentaren) und
  keine solchen Symbole in draw.obj (DE, EN und
  Diagnose-Bau geprüft, je 0 Treffer; in 0.7 standen
  alle vier in draw.obj). Die .geo-Importe nennen nur
  Bibliotheken (geos/ui/ansic/watcomc), keine
  Routinennamen, darum ist draw.obj der Binärnachweis.
- Härtung: MSG_META_EXPOSED hat jetzt denselben
  fe.draw.gs-Guard wie Repaint (puzzle.goc): Ein Expose
  während eines Zeichenlaufs wird verworfen, statt
  fe.draw.gs zu überschreiben und den Guard zu öffnen.
  Deutsch kommentiert.
- Version 0.8 durchgängig: Infobox mit JME-Logo und
  bisherigem Inhalt (Simon Tatham / Daniel Nesbitt,
  „0.4-0.8“-Zeile), Hilfe unverändert breit mit echten
  Absätzen, README/LIESMICH, Changelog ehrlich
  (Polygon/Kreis-Verdacht, nicht bewiesen, Dank an
  Johannes).

## Build und Verifikation an den Dateien

Build DE+EN je 40 .geo (DE 6.873.932 Byte,
EN 6.855.964 Byte). Fifteen DE 0.8 (132.908 Byte,
SHA-256
471725b5e6aada2a7b4fb40b34e26fd86cbfc5e9e68e006cee72997a1ea01e3d,
Token PZ04): 17 Code-Ressourcen, Flags alle 0x0A72
(beweglich wie 0.3/0.7), 465 GRT_CALL-Relocationen,
Fixed-Summe 7.264 Byte. Alle 80 .geo geprüft:
„Version 0.8“ enthalten, Code-Flags durchgängig
0x0A72, Token DE=EN (PZ00–PZ39). Normale Fassung
enthält keine Diag-Texte (strings-Prüfung).

Host-Gegenprobe der Scanline-Logik (Python-Spiegel):
Dreieck, Rechteck (genau 10×10), Raute, abwärts
zeigendes Dreieck, konkaves Polygon und
selbstüberschneidendes Polygon (Even-Odd) liefern die
erwarteten Zeilenbreiten; Kreis-Zeilenbreiten für
r = 1, 2, 3, 5, 10, 25 symmetrisch.

## Tests in Basebox

Basebox 800×600, 50.000 Zyklen/ms, memsize 4 MB,
frisches ENSEMBLE, installierte .geo hashgleich zu den
gebauten (Harness work-0.8/testdrive/test08.py,
Screenshots shots08/, Logs main.log/diag.log/en.log).
Screenshots selbst angesehen; Farben in den Aufnahmen
sind rot/blau vertauscht (bekannter Basebox-Effekt),
Formen sind der Prüfgegenstand.

Hauptlauf DE 43/45 Prüfungen ok:

- Fifteen Leerstart, Dialog-„New“, danach 3×
  Werkzeug-„Neu“, jedes Mal Bildänderung nach ~1,6 s,
  stabil ~3,5 s. Dreiecks-Fasen der Kacheln sauber
  (hell oben/links, dunkel unten/rechts), Zahlen da,
  keine Artefakte. Infobox Datei > Über: „Fifteen /
  Version 0.8“, JME-Logo, Simon Tatham, Daniel
  Nesbitt 0.3, „0.4-0.8“-Zeile; ESC schließt.
- Bridges, Cube, Galaxies, Black Box, Net je
  Leerstart + Dialog-„New“ + Werkzeug-„Neu“, sauber
  geschlossen. Optik gegen 0.7: Bridges-Inseln runde
  Kreise mit Zahlen, Cube-Flächen und Würfel-Umriss
  korrekt, Galaxies-Punkte runde Kreise, Black-Box-
  Raster und Net-Leitungen/Quadrate wie bisher, keine
  Streifen, Löcher oder Nahtpixel.
- Gegenprobe Dominosa und Solo je Dialog-„New“ +
  Werkzeug-„Neu“: laufen, Zahlen/Raster korrekt.
- Mines und Loopy je Leerstart + Dialog-„New“ +
  Werkzeug-„Neu“ gedrückt, aber: Ihre Generierung
  dauert in Basebox bei 50.000 Zyklen/ms Minuten
  (weiße/graue Fläche, Status „Mit Neu ein Rätsel
  beginnen.“). Nach 240 s Polling noch kein Brett;
  dieselbe weiße Fläche zeigt die 0.7-Mines unter
  gleichen Bedingungen nach 120 s (Vergleichslauf),
  also Altverhalten der Generierung, keine
  0.8-Regression. Darum sind mines-schliessen und
  loopy-schliessen im Harness „ok=False“ (F3 wartet
  hinter der Generierung). Das Brett selbst war in
  diesem Lauf nicht zu sehen; ihr Zeichenpfad
  (Bevel-Polygone wie Fifteen, Kreise wie Bridges/
  Galaxies) ist über die anderen Spiele abgedeckt.
  Ein früherer Lauf mit Mines/Loopy in der Mitte
  erzeugte zusätzlich KR-16 (konventioneller Speicher
  voll), weil beide Schwergewichte gleichzeitig
  generierten und Black Box dazu kam; mit
  Mines/Loopy zuletzt lief alles andere sauber durch.

EN-Stichprobe Fifteen: Leerstart, Dialog-„New“,
Werkzeug-„Neu“, Infobox „Version 0.8“ mit JME-Logo,
ESC, Schließen – 7/7 ok (Screenshot).

## Diagnose-Fifteen 2

Einzelne deutsche fifteen.geo auf 0.8-Basis (Bau mit
PUZZLES_DIAGNOSE=1, Define nur für diese Fassung),
133.896 Byte, SHA-256
70445bb02707c90c76140f6e702e1eb0be14883af1da314fa6e2aff91f00432c,
Token PZ04, Code-Flags 0x0A72, 468 GRT_CALL,
Fixed-Summe 7.584 Byte. Infobox „Fifteen Diagnose 2“ /
„Version 0.8 Diagnose 2“ (Screenshot). Feine Marken
zwischen 5 und 6, jede sofort sichtbar (VUM_NOW) und
~0,3 s gehalten:

- 5a vor dem Einpassen (midend_size), 5b danach mit
  Kachelgröße und Feldgröße („Diag 5b: Kachel 54,
  Feld 270x270“ im Test), 5c vor erstem Polygon bzw.
  Kreis, 5d danach, 5e vor erstem Text, 5f nach
  letztem Text/Zeichenlauf, dann 6 fertig. Marken
  1–4 wie bisher.
- 5c–5f entstehen in geos/draw.c und rufen über die
  Beweglich-Code-Bruecke (ProcCallFixedOrMovable)
  DiagDrawMark in puzzle.goc; scharf geschaltet nur
  für das erste Zeichnen nach „Neu“
  (PuzzleDrawDiagArm/Disarm), normale 0.8 setzt den
  Haken nie.
- Im ersten Diagnose-Test fehlte 5f (Abschalten vor
  dem Zeigen der Marke); behoben, neu gebaut und
  erneut getestet: Dialog-„New“ Marken 2, 3, 4, 5,
  5a, 5b, 5c, 5d, 5e, 5f, 6 der Reihe nach im
  Schnell-Screenshot-Polling eingefangen (Montage
  shots08/diag-marken-dialognew.png), Werkzeug-„Neu“
  ebenso mit Marke 1 davor. Danach Feldklick (Status
  normal), weiteres „Neu“, Infobox, ESC, Schließen –
  8/8 ok.

Paket diagnose-fifteen-2.zip (fifteen.geo +
LIESMICH.TXT CP850/CR+LF, Warnung: nur eine
fifteen.geo in WORLD\PUZZLES, gleicher Token PZ04)
und Ordner diagnose-fifteen-2/ daneben. Nur nötig,
falls die normale 0.8 bei Johannes weiter einfriert.

## Paket und Repo

Paket freegeos-tatham-puzzles-0.8.zip wie 0.7:
166 Dateien (DE+EN je 40 .geo + Handbücher,
LIESMICH.TXT/README.TXT CP850/CR+LF, Changelog,
Lizenz, dieser Testbericht, SHA256SUMS geprüft,
.geo hashgleich zu den getesteten). Repo-Baum
~/workspace/tatham-puzzles/repo lokal auf 0.8
aktualisiert (fertig/, Source/geos/draw.c, draw.h,
puzzle.goc, tools/build.pl, localization,
README/CHANGELOG, TESTBERICHT-0.8.md). Nichts
hochgeladen, kein Release.

## Grenzen

Ursache auf Johannes' GLOBALPC weiter unbewiesen:
Hier fror nichts ein, weder 0.7 in der Reproduktion
noch 0.8 im Test. 0.8 beseitigt nachweislich den
einzigen Pfad, der fehlerhafte und laufende Spiele
ausnahmslos trennt; ob „Neu“ bei Johannes jetzt läuft,
entscheidet sein Retest. Friert es weiter, zeigt die
Diagnose-Fifteen 2 die letzte Marke zwischen 5a und
5f. Kein GLOBALPC hier, EN nur Stichprobe, übrige
Spiele nur gebaut und dateiseitig geprüft
(Flags/Version/Token), Mines/Loopy-Brett wegen
minutenlanger Generierung in Basebox nicht gesehen
(0.7-Vergleich gleiches Bild).
