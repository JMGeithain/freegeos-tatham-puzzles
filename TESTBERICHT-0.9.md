# Tatham Puzzles 0.9 – Testbericht

Datum: 20. Dezember 2026
Grundlage: Simon Tathams Portable Puzzle Collection
(https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.
Vielen Dank an Johannes für die Diagnose-Läufe:
Diagnose-Fifteen 2 stürzte bei ihm mit KR-07 zwischen
„Diag 5b: Kachel 54, Feld 270x270“ und dem ersten Polygon
ab, Diagnose-Fifteen 3 mit KR-09 bei „Diag 5b1: vor
Farben“ (133 KB, WORLD-Wurzel). Die 0.8 ist damit
ebenfalls gescheitert; der Absturz sitzt im Farben-Pfad,
vor jeder Polygon-Arbeit.

## Befund: sqrt/Trig trennt fast perfekt (Audit)

- Neun der zehn fehlerhaften Spiele führen beim „Neu“
  oder Erstbild sqrt/Trigonometrie aus: Black Box,
  Bridges, Fifteen, Galaxies, Pearl, Untangle über
  game_mkhighlight (sqrt in double, misc.c), Cube
  cos/sin(0) plus floor im Erstbild, Mines und Loopy
  über grid_find_incentre (sqrt, double-Matrizen),
  Galaxies und Untangle zusätzlich in der Generierung
  (sqrt bzw. sin/cos).
- Keines der vier laufenden Spiele (Dominosa, Filling,
  Flip, Solo) führt dort sqrt/Trig aus. Einfache
  float-Multiplikationen/-Divisionen in game_colours
  laufen bei Johannes nachweislich (Filling, Flip).
- Einzige Bruchstelle: Net stürzte mitten im Spiel ab,
  also beim Drehen einer Kachel (cos/sin), nicht beim
  Erstbild (dort kein sqrt/Trig/double im Standardfall).
- Technik: -fpc erzeugt keine 8087-Befehle, sondern
  Aufrufe in die watcomc-Library, die auf den
  Float-Stapel der GEOS-math-Library delegiert; ob dort
  Emulation oder echte FPU rechnet, entscheidet die
  math-Library beim Laden (Coprozessor-Erkennung, sonst
  Emulation; fehlender Coprozessor ist der Normalfall).
  KR-09 (illegal handle) passt mechanisch zu einem
  fehlenden FP-Stapel-Handle (FloatEnter -> MemLock).
  Präzedenzfall Ti84: Derselbe Pfad lieferte auf
  Johannes' System falsche Ergebnisse (1+1 = 0 statt 2,
  ERR:OVERFLOW), Basebox-Emulation rechnete korrekt;
  Lösung dort war eigene ganzzahlige Arithmetik.
- Die Puzzles deklarierten „library math“ bisher nicht
  ausdrücklich (nur transitiv über watcomc/ansic), alle
  Referenz-Apps (WatcomCFloat, GeoCalc, GrafCalc) tun es.

## Änderungen in 0.9 (deutsch kommentiert)

- game_mkhighlight (misc.c) rechnet ganzzahlig in
  Byte-Farben: Abstand per ganzzahliger Wurzel, Mischung
  als Bruchrechnung, Umwandlung float/Byte über das
  IEEE-754-Bitbild, keine Gleitkomma-Operation.
  Host-Simulation gegen das Original: Standardgrau
  191/234/148 statt 191/234/149; bei extremen
  Hintergrundfarben (nur Unruly, nicht betroffen)
  Abweichungen bis wenige Byte-Schritte.
- Farbkanal-Umwandlung (draw.c channel) und
  Bereichsprüfung (midend.c) ohne Gleitkomma.
- Galaxies: Wurzel ganzzahlig (Generierung, Pfeil).
- Cube: kein cos/sin bei Winkel 0, floor ganzzahlig.
- Untangle: Kreis-Punkte aus Sinus-Tabelle statt sin/cos.
- Net: Drehmatrix aus Sinus-Tabelle statt cos/sin.
- grid_find_incentre: achsenparalleles Rechteck
  (Standard-Quadratgitter Mines/Loopy) ganzzahlig,
  iradius als double-Bitbild ohne Gleitkomma-Operation;
  andere Gitterformen weiter allgemein (sqrt/double).
- „library math“ ausdrücklich in der .gp deklariert
  (tools/build.pl); Importe Fifteen: geos, ui, ansic,
  math 7.000, watcomc 1.001.
- Version 0.9 durchgängig: Infobox mit JME-Logo und
  bisherigem Inhalt (Simon Tatham / Daniel Nesbitt,
  „0.4-0.9“-Zeile), Hilfe unverändert, README/LIESMICH,
  Changelog ehrlich mit Dank an Johannes.
- Nachweis: misc.obj, galaxies.obj, untangle.obj,
  net.obj ohne SQRT/SIN/COS-Symbole (0.8 hatte sie);
  misc.obj auch ohne double-Symbole (__FD*/__ED*).
  Verblieben, inventarisiert: Mines sqrtf in der
  Kachel-Fase und Rim-Rechnung, Cube cos/sin/atan2/acos
  in Roll-Animation und bei Dreieckskörpern, andere
  Gitterformen im Incentre, Druckpfade (Bridges/Loopy
  sqrt nur in game_print), colour_mix (nur Tracks).

## Build und Verifikation an den Dateien

Build DE+EN je 40 .geo (DE 6.905.520 Byte,
EN 6.887.664 Byte), Fifteen DE 133.602 Byte.
Alle 80 .geo enthalten „Version 0.9“, keine Diag-Texte
in der normalen Fassung (strings-Prüfung).

## Tests in Basebox

Basebox 800×600, 50.000 Zyklen/ms, memsize 4 MB,
frisches ENSEMBLE, installierte .geo hashgleich
(sha256sum in setup.sh), Harness work-0.9/testdrive/
test09.py, Screenshots shots09/ selbst angesehen
(Farben rot/blau vertauscht, bekannter Basebox-Effekt).

- Hauptlauf 1: Boot, Ordner, Fifteen Leerstart,
  Dialog-„New“ + 3× Werkzeug-„Neu“, Infobox 0.9/ESC,
  Bridges/Cube/Galaxies je Dialog-„New“ + „Neu“,
  Black Box Dialog-„New“ – 23/25 ok. Black-Box-
  Werkzeug-„Neu“ ohne Bildänderung (neues Spiel mit
  versteckten Kugeln sieht gleich aus, Screenshot
  zeigt gezeichnetes Feld „Kugeln markiert: 0/5“),
  Harness-Fehlalarm, kein Absturz.
- Hauptlauf 2: Fifteen erneut komplett, Net, Dominosa,
  Solo je Dialog-„New“ + „Neu“ – 21/21 ok.
- EN-Stichprobe Fifteen: Leerstart, Dialog-„New“,
  „Neu“, Infobox/ESC, Schließen – 7/7 ok.
- Fifteen-Feld und Infobox optisch geprüft: Kacheln,
  Zahlen, Fasen sauber, Farben wie bisher (Grauwerte
  191/234/148), JME-Logo, Version 0.9.

## Paket und Repo

Paket freegeos-tatham-puzzles-0.9.zip wie 0.8:
166 Dateien (DE+EN je 40 .geo + Handbücher,
LIESMICH.TXT/README.TXT CP850/CR+LF, Changelog,
Lizenz, dieser Testbericht, SHA256SUMS geprüft,
.geo hashgleich zu den getesteten). Repo-Baum
~/workspace/tatham-puzzles/repo lokal auf 0.9
aktualisiert. Nichts hochgeladen, kein Release.
Keine Diagnose-Fifteen 4: Das Float-Audit erklärt die
Trennung (9/10 gegen 0/4, Net über die Drehung), die
0.9 ist das Testpaket, Fifteen zuerst.

## Grenzen

Ursache auf Johannes' GLOBALPC weiter unbewiesen:
Hier stürzt nichts ab, auch nicht mit 0.8. Ob „Neu“
bei ihm jetzt läuft, entscheidet sein Retest.
Diskriminierende Zusatztests, falls 0.9 weiter
stürzt: [math] coprocessor = none in seiner GEOS.INI
(Hardware-Pfad gegen Emulation trennen) und die
WatcomCFloat-Test-App auf seinem System. Kein
GLOBALPC hier, EN nur Stichprobe, übrige Spiele nur
gebaut und dateiseitig geprüft, Mines/Loopy-Brett
wegen minutenlanger Generierung in Basebox nicht
gesehen (Altverhalten wie 0.7/0.8).
