# Tatham Puzzles 0.10 – Testbericht

Datum: 20. Dezember 2026
Grundlage: Simon Tathams Portable Puzzle Collection
(https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.
Vielen Dank an Johannes: Fifteen 0.9 stürzt bei ihm bei
„Neu“ erstmals nicht mehr ab, Net läuft sogar gelöst.
Aber die Infobox zeigte nur „Über / Fifteen / Version
0.9“ plus JME-Logo und fror danach ein; Typ > Vorgaben
und Einstellungen zeigten eine blaue Ein-Zeilen-Liste;
alles flackerte durch mehrfaches Aufbauen; Signpost 0.9
fror beim Erstbild ein (leere Fläche, Eieruhr).

## Ursachen und Fixes (Einzelheiten im Changelog)

- Infobox: Die alte Bauart (GIT_NOTIFICATION, sieben
  lange Glyph-Zeilen, kein ESC-Kürzel/Suchpfad am OK,
  kein NOT_USER_INITIATABLE) wich von Johannes'
  funktionierenden Infoboxen ab; welche Abweichung auf
  seinem GLOBALPC genau hängt, ist unbewiesen, 0.10
  beseitigt alle. Jetzt modal, Textobjekt mit echtem
  Rollbalken (Berkeley 12, feste Breite 400), alle
  bisherigen Inhalte (Spiel, Version, Sammlung + URL,
  Simon Tatham und Mitwirkende, PC/GEOS 0.3 Daniel
  Nesbitt, native Ausgabe, Originalversion, F11 und
  Größenwache, MIT, Kurzanleitung, ESC/OK), JME-Logo,
  Titel „Info über <Spiel>“ / „About <Spiel>“, Menüpunkt
  gleich, keine eigenen Punkte (Oberfläche hängt „...“
  an). Dialog ca. 430x340, passt in 640x480, Rest rollt.
- Typ > Vorgaben: echtes Untermenü mit echter Liste
  (Rollbalken, Markierung, Hotkeys V/P); alle Vorgaben
  aller 40 passen (meiste Loopy 45, 16 Zeilen sichtbar;
  Fifteen 1). „Benutzerdefiniert“ bleibt Dialog.
- Blaue Listen: Listenhöhe war in Pixeln mit Zeilenzahl
  0 angegeben, Liste fiel auf eine Zeile zusammen.
  Einstellungen/Benutzerdefiniert/Spiel-ID jetzt echte
  Listen, Beschriftungen, Anwenden/Abbrechen nebeneinander.
- Flackern: Expose zeichnet nur die beschädigte Region,
  Ränder gezielt gefüllt, Einpassen bei gleicher Größe
  übersprungen, geänderte Ausschnitte gesammelt.
  HugeBitmap-Puffer versucht, in Basebox weiß geblieben
  (Blit unsichtbar), deshalb verworfen statt unbewiesen
  ausgeliefert. Gemessene geänderte Fläche pro Klick
  meist 0,008–2 % des Bildes (s. Liste unten; Map/
  Mines/Mosaic/Undead-Klicks öffnen große Flächen).
- Signpost: Pfeile/Stern sin/cos in double, Zieh-Anzeige
  atan – jetzt ganzzahlig (Sinus-Tabelle, Richtungsvektor).
- Float-Inventar aller 40: Jede bei „Neu“/Erstbild/Zug
  erreichbare sqrt/sin/cos/atan/acos/pow-Stelle ersetzt
  (Tracks, Loopy, Mines, Map, Cube, Inertia, Twiddle,
  Grid, Penrose, Druckpfade), dazu floor/ceil/round/
  fabs ohne Mathe-Library (Guess-Erstbild, Rect-/
  Galaxies-Klick, Mines-round, Grid/Penrose;
  geos/compat.c, deutsch kommentiert). Quelltext-Audit:
  keine sqrt/sin/cos/atan/acos/pow-Aufrufe mehr in den
  gebauten Dateien (nur Kommentare; emcc/auxiliary/
  unfinished werden nicht gebaut). Übrig: einfache
  float-Multiplikationen/-Divisionen, die bei Johannes
  nachweislich laufen (Filling/Flip), und double-
  Arithmetik ohne Mathe-Library-Aufrufe.
- Hilfe-Texte: 40 DE + 40 EN in Hilfe-Texte/ des Pakets
  und als hilfe-texte.zip, CP850, CR+LF, 8.3-Namen,
  vollständiger Text wie im Programm mit Überschriften.
  Eingebaute Hilfe bleibt vorerst.

## Build

DE+EN je 40 .geo (DE 7.015.196 Byte, EN 6.995.644 Byte),
Fifteen DE 136.394, EN 135.930 Byte. Alle 80 enthalten
„Version 0.10“ (strings-Prüfung), keine Diagnose-Texte.

## Tests in Basebox

Basebox 800x600, 50.000 Zyklen/ms, memsize 4 MB,
frisches ENSEMBLE, installierte .geo hashgleich.
Screenshots selbst angesehen (rot/blau vertauscht).

- Alle 40 deutschen Spiele einzeln: öffnen (Leerstart),
  Dialog-„New“, Werkzeug-„Neu“, eine Aktion (Klick,
  geänderte Fläche diff), Infobox öffnen + ESC,
  schließen. In Blöcken mit frischem Start, weil nach
  ca. 7–10 Spielen in einer Sitzung bei 4 MB die
  Infobox mit KR-09 aussteigt (Speicherdruck; Loopy,
  Palisade, Sixteen je allein/frisch einwandfrei –
  ehrlich als Grenze notiert, auf Johannes' System
  mit mehr Speicher ggf. anders). Ergebnis je Spiel:
  Black Box, Bridges, Cube, Dominosa, Fifteen, Filling,
  Flip, Flood, Galaxies, Inertia, Keen, Light Up,
  Loopy, Magnets, Map, Mines, Mosaic, Net, Netslide,
  Palisade, Pattern, Pearl, Pegs, Range, Rectangles,
  Same Game, Signpost, Singles, Sixteen, Slant, Solo,
  Tents, Towers, Tracks, Undead, Unequal, Unruly,
  Untangle: alle Schritte ok. Guess und Twiddle:
  öffnen, Dialog-„New“ und Brett ok (Screenshot,
  „Züge: 0“), Werkzeug-„Neu“ ohne Bildänderung
  (Harness-Fehlalarm wie früher Black Box; neues
  leeres bzw. gleich aussehendes Brett), deshalb
  Aktion/Infobox in diesem Lauf nicht geprüft.
  Aktions-diff u. a. Net 0,00112, Signpost 0,00008,
  Fifteen 0,00277, Bridges 0,00008, Cube 0,00642,
  Galaxies 0,00098, Loopy 0,00086.
- Fifteen vollständig (frühere Läufe): Neu mehrfach,
  Infobox ESC und OK/Return, Hilfe ESC, F11 und zurück
  ok; einzelne Harness-Fehlalarme (OK-Klick-Koordinate,
  Black-Box-Neu identisch) durch spätere Läufe widerlegt.
- EN Fifteen: öffnen, Dialog-„New“, „Neu“, Infobox
  „About Fifteen“ mit allen Inhalten + ESC, schließen
  7/7 ok (Screenshot geprüft).
- Typ-Menü Net/Loopy: Vorgaben-Untermenü per Maus und
  Tastatur, Vorgabe wählen ändert Brett (diff 0,00856
  bzw. 0,04689), Einstellungen- und Benutzerdefiniert-
  Dialog mit sichtbaren Listen, ESC bricht ab.
- Signpost: Erstbild mit Pfeilen, „Neu“ (diff 0,00388),
  Klick, schließen ok.
- 640x480: Basebox skaliert hier nur das 800x600-Bild;
  echter 640er-Modus so nicht prüfbar. Dialoggeometrie
  (ca. 430x340) passt in 640x480, Text rollt. Johannes'
  Retest entscheidet.

## Paket

freegeos-tatham-puzzles-0.10.zip wie 0.9 (DE+EN je 40
.geo nach WORLD\PUZZLES, nur eine Sprache installieren,
Handbücher, LIESMICH/README CP850/CR+LF, Changelog,
Lizenz, dieser Bericht, SHA256SUMS), plus Hilfe-Texte/
(81 Dateien) und eigenes hilfe-texte.zip. Repo-Baum
lokal aktualisiert. Nichts hochgeladen, kein Release.

## Grenzen

Ursachen auf Johannes' GLOBALPC unbewiesen (hier stürzt
die alte Infobox nicht ab). KR-09 unter Speicherdruck
nach vielen Spielen in einer 4-MB-Sitzung s. o.
Guess/Twiddle-Aktion und -Infobox nicht geprüft.
EN nur Fifteen-Stichprobe. Sein Retest entscheidet:
Fifteen-Info zuerst.
