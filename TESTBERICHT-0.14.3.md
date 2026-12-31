# Testbericht Tatham Puzzles 0.14.3

30. Dezember 2026. Nichts hochgeladen; Johannes' Retest
und Upload-Freigabe stehen aus.

## Anlass

Johannes, 30. Dezember 2026: „Bitte erstelle für die
Apps, die echte Hilfe-Fragezeichen-Knöpfe haben die
echten PC/GEOS.Help-Dateien“ (Solo, Bridges, Black Box,
Mines, Undead, Unequal, Loopy) und „Das Info-Fenster
sollte aussehen wie in meinen anderen Apps z.B. im
Skat, nicht mit diesen Scrollbalken am Rand!“

## Hilfe

- Erwartete Hilfedatei je Spiel ist der Spieltitel
  (`ATTR_GEN_HELP_FILE` = Titel, DE und EN gleich),
  Kontext `TOC` (F1, ?-Knopf, Spiel > Hilfe,
  Neu/Öffnen-Box).
- Erzeugt mit `hilfe-generator/hilfe_erzeugen.py` aus
  den Hilfe-Texten, vollständig (Wortabgleich), echte
  Umlaute, Berkeley, Themenliste mit blauen
  Grafik-Dreiecken und Einzug, Überschrift nur unterer
  Rahmenrand 2 Pt. Kontexte: TOC, Spielziel, Steuerung,
  Parameter, ggf. Einstellungen, Bedienung (EN: Goal,
  Controls, Parameters, Preferences, Interface).
- Dateien DE und EN je: SOLOH.000, BRIDGEH.000,
  BLACKBH.000, MINESH.000, UNDEADH.000, UNEQUALH.000,
  LOOPYH.000 nach `USERDATA\HELP`. Nur eine Sprache;
  alte Hilfen mit denselben Langnamen vorher löschen,
  sonst HP-02. Änderbare Quellen im Paket unter
  `Hilfe-Quellen/`; `.000` nicht direkt ändern.
- Veralteter Satz „F1 öffnet die Kurzanleitung“ in den
  sieben Hilfen korrigiert (F1/?/Spiel > Hilfe öffnen
  die Hilfe).

## Info-Fenster

- Alle 40 Spiele DE+EN wie Skat: „Info über <Spiel>“,
  Spielname, Version 0.14.3, JME-Logo, zentrierte
  Zeilen ohne Textfeld und ohne Scrollbalken: Simon
  Tathams Portable Puzzle Collection, Originalrätsel
  von Simon Tatham und Mitwirkenden, PC/GEOS-Fassung
  von Daniel Nesbitt, MIT-Lizenz, exakt „Programmiert
  mit Hilfe von KI (Muse, ChatGPT und Claude)“
  (EN entsprechend). OK mit `@VMO_CANCEL`, kein
  zusätzliches ESC-Kürzel; ESC schließt nur die Info.
- Logo transparent (`BMT_MASK`); fehlendes
  `GSEndString()` am Ende der Logo-GString ergänzt
  (bewiesene Schraffur-Ursache anderer Apps).

## Bau

DE und EN je 40 Spiele, Exit 0, alle „Version 0.14.3“.
KR-16-Korrektur aus 0.14.2 enthalten.

## Basebox-Test (800×600, 4 MB, Screenshots geprüft)

- Deutsch, alle sieben: Start, Kurzanleitung ESC,
  Neu/Öffnen-Box Neu, Info ohne Scrollbalken, ESC,
  erneut, OK (Return), F1 öffnet Hilfe-TOC mit
  Dreiecken (kein HP-01/HP-02), Thema anklicken,
  Go Back, ?-Knopf öffnet Hilfe, Spiel > Hilfe
  öffnet Hilfe. Solo, Bridges, Black Box, Mines in
  einem Lauf, Undead, Unequal, Loopy in einem zweiten
  (schlanker Ordner nur mit den acht Testspielen).
- Fifteen: Info wie Skat, ESC/erneut/OK, kein
  ?-Knopf, F1 öffnet Kurzanleitung.
- Englisch Stichprobe Solo: About Solo ohne
  Scrollbalken, F1 öffnet „Solo - Help“ mit Themen.
- Ehrliche Grenzen: ? in der Neu/Öffnen-Box nicht
  separat angeklickt (gleiche Datei/Kontext TOC wie
  F1/?/Menü); EN übrige sechs nur erzeugt, nicht
  einzeln geöffnet; 640×480 nur geometrisch (Info
  ca. 360×230, passt); Johannes' ISUI-System und
  1280×1024 entscheidet der Retest.
