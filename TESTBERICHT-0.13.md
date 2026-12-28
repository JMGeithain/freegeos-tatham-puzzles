# Testbericht Tatham Puzzles 0.13

22. Dezember 2026. Nichts hochgeladen; Johannes' Retest
steht aus.

## Anlass

Johannes zu 0.12 (22.12.2026, 12:51 Uhr): „Bei Solo
fehlt der Hilfeknopf im Hauptspielfeld oben rechts. bei
Bridges und Black Box und bei Mines und Undead und
Unequal bei Loopy auch. Die anderen starten wie
gewünscht ohne neu/öffen-fenster. In dem Info über sind
zu viele Infos, die dort unnötig sind und noch entfernt
werden können.“

## Änderung 0.13

- Hilfeknopf oben rechts im Hauptfenster für genau die
  sieben Spiele mit vorgesehener GeoWrite-Hilfe: Solo,
  Bridges, Black Box, Mines, Undead, Unequal, Loopy.
  Es ist der echte Hilfe-Knopf der Oberfläche
  (Fragezeichen in der Titelleiste). Technisch:
  `ATTR_GEN_HELP_CONTEXT = "TOC"` auf dem Hauptfenster
  löst ihn aus (gPrimC.def: der Knopf wird automatisch
  gesetzt, wenn ein Hilfe-Kontext auf einem Objekt
  steht), und der bisherige
  `HINT_PRIMARY_NO_HELP_BUTTON` wird bei diesen sieben
  vom Bauskript entfernt. Der Knopf öffnet dieselbe
  Hilfedatei (`ATTR_GEN_HELP_FILE`) wie Spiel > Hilfe
  und F1; bis Johannes die Hilfe in GeoWrite gebaut
  hat, meldet das System ehrlich HP-01 („The help file
  ... was not found“).
- Die anderen 33 Spiele unverändert wie 0.12: kein
  Hilfeknopf, kein Hilfe-Menü, kein Neu/Öffnen-Fenster,
  direkter Start mit Rätsel, Kurzanleitung als
  Hilfe-Ersatz. Geprüft im Bau: je Sprache genau 33
  Spiele mit No-Help-Hint, genau 7 mit Hilfe-Kontext
  und Hilfedatei (Solo, Bridges, Black Box, Mines,
  Undead, Unequal, Loopy).
- Infobox „Info über <Spiel>“ / „About <Game>“
  entschlackt. Bleibt: Spielname, Version 0.13,
  JME-Logo, „Simon Tathams Portable Puzzle
  Collection“, Originalrätsel von Simon Tatham und
  Mitwirkenden, PC/GEOS-Fassung von Daniel Nesbitt,
  MIT-Lizenz kurz. Entfernt: URL,
  Originalversionsnummer, Vollbild-/Größenwache-
  Hinweise, Kurzanleitungstext. ESC und OK schließen,
  kein Einfrieren, Textfeld niedriger (100 statt 185
  Pixel), 640×480-tauglich.
- Erhalten: Menüs wie Snake/Vier, abschaltbare
  Kurzanleitung, ganzzahlige Rechnung, flackerfreies
  Teilneuzeichnen, F11/ESC, Größenwache. Geänderter
  Code deutsch kommentiert. Version 0.13 durchgängig
  DE+EN.
- Bau: DE 40 `.geo` zusammen 7.390.828 Byte (Fifteen
  145.354, Solo 210.102), EN 40 `.geo` zusammen
  7.364.060 Byte (Fifteen 146.170, Solo 209.366);
  alle 80 enthalten „Version 0.13“, keine URL und
  keine Originalversionsnummer mehr in der Infobox.

## Tests Basebox

800×600, 50.000 Zyklen/ms, 4 MB, frische ENSEMBLE je
Lauf, Screenshots angesehen
(`work-0.13/testdrive/shots13/`).

- Solo DE: Neu/Öffnen-Box bleibt, „Neu“ startet,
  Fragezeichen oben rechts in der Titelleiste sichtbar,
  Klick öffnet Hilfe-Fenster mit HP-01-Meldung
  („The help file "Solo" was not found. Help is
  unavailable for the topic "TOC". Error Code:
  HP-01“), OK schließt. Infobox „Info über Solo“
  schlank, ESC.
- Bridges, Black Box, Mines, Undead DE in einem Lauf,
  Unequal und Loopy je einzeln frisch: alle mit
  Fragezeichen oben rechts, Klick jeweils HP-01,
  schließen in Ordnung.
- Fifteen und Net DE: direkter Start mit Rätsel ohne
  Neu/Öffnen-Box und ohne Hilfeknopf, Neu, Infobox
  „Info über Fifteen“ nur mit Spielname, Version 0.13,
  JME-Logo, Sammlung, Simon Tatham/Mitwirkende,
  Daniel Nesbitt, MIT-Lizenz; ESC schließt.
- Alle 40 DE in vier Blöcken zu zehn mit frischer
  Sitzung (öffnen, Kurzanleitung ESC, Box-Erkennung,
  Neu, Info ESC, schließen): alle durchgelaufen.
  Ehrlich: Im Block 10–20 blieb die Harness-Auswahl
  auf Keen hängen und im Block 30–40 wurden zuletzt
  zweimal Unequal statt Unruly/Untangle geöffnet;
  die fehlenden Spiele (Light Up, Loopy, Magnets,
  Map, Mines, Mosaic, Netslide, Unruly, Untangle)
  wurden einzeln frisch nachgetestet, alle in
  Ordnung, Fragezeichen nur bei Loopy und Mines.
- Fifteen EN: direkter Start ohne Box und ohne
  Hilfeknopf. Solo EN: Box bleibt, Fragezeichen oben
  rechts, Klick HP-01, schließen in Ordnung.

## Grenzen

- Englisch nur Fifteen und Solo als Stichprobe, sonst
  nur gebaut.
- Echte 640×480 hier nicht prüfbar; Dialoge passen
  geometrisch.
- Die sieben Hilfe-Spiele zeigen bei Hilfeknopf,
  „Hilfe“ und F1 bis zum GeoWrite-Bau die ehrliche
  Systemmeldung HP-01.
- Bekannt seit 0.10: Nach mehreren Spielen in einer
  4-MB-Sitzung kann die Infobox unter Speicherdruck
  mit KR-09 aussteigen; frisch gestartet einwandfrei.
- Nichts hochgeladen. Upload erst nach Johannes'
  Retest und ausdrücklicher Freigabe.
