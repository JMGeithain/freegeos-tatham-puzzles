# Testbericht Tatham Puzzles 0.14.5

31. Dezember 2026. Nichts hochgeladen; Johannes' Retest
und Upload-Freigabe stehen aus.

## Anlass

Johannes, 31. Dezember 2026 (Screenshot): KR-16
„Hauptspeicher (unterhalb 640 K) ist voll“ beim Testen
des vierten Spiels gleichzeitig. Offen: GeoManager,
Solo („Ungespeichertes Spiel 26“, weißes Fenster),
Bridges, Black Box, Mines.

## Messung

- Je Spiel resident: DGROUP initialisiert etwa
  8–9 KB (Mines/Loopy mit HAT-Tabellen 33–35 KB
  fixed), uninitialisierte DGROUP mit Stapel
  22214 Byte, dazu Oberflächen-Objektblöcke
  (Interface 2396, Dialogs 3792, AppResource
  etwa 840 Byte), Engine-Arenen (gesperrt,
  HF_SHARABLE) und Hilfe-Fenster.
- In Basebox (800×600, 2 MB) nachgestellt: 0.14.4
  Solo+Bridges+Black Box+Mines gleichzeitig offen
  (je Kurzanleitung, Neu/Öffnen-Box, Box-Hilfe,
  Info, F1-Hilfe), das fünfte Spiel (Undead) kam
  mit FM-33 nicht mehr auf.

## Fix

- Stapel 12000 statt 16000 Byte (Filling/Range
  weiter 20000; gemessene Rekursion der meisten
  Spiele unter 6 KB, Solo etwa 3,9 KB).
- Kein dauerhafter 4-KB-editBuffer mehr in der
  DGROUP; der Puffer wird nur für Einstellungen,
  Spiel-ID und Preferences angefordert und gleich
  wieder freigegeben.
- Preset-Arrays 160 auf 64 Einträge (größte Liste
  Loopy mit 45).
- Arenen 1024 statt 2048 Byte, weniger Verschnitt
  in den gesperrten Arenen.
- Zugverlauf hält 24 statt 64 volle Zustände;
  ältere werden per Zug-Wiedergabe rekonstruiert,
  Rückgängig bleibt bis zum Anfang möglich,
  Speicherdateien bleiben gültig.
- Uninitialisierte DGROUP je Spiel: 22214 auf
  13540 Byte (minus 8674 Byte je offenem Spiel).
- Heapspace-Anmeldung bleibt ehrlich 64k/96k.
  Ein Versuch mit 48k/72k endete in Basebox beim
  zweiten Spiel mit KR-05; die Anmeldung wird
  offenbar gebraucht und nicht gesenkt.
- Deutsche Kommentare an allen Änderungen.
  Hilfe-Kontexte (dbDCBig und alle Dialog-Kontexte),
  Info-Fenster wie Skat ohne Scrollbalken, exakte
  KI-Zeile, Credits Simon Tatham/Daniel Nesbitt
  unverändert.

## Basebox-Tests (800×600, 2 MB, Screenshots geprüft)

- Deutsch, sieben Hilfespiele nacheinander geöffnet
  und offen gelassen, je Kurzanleitung ESC,
  Box-F1-Hilfe (dbDCBig), Box Neu, Info ESC,
  F1-Hilfe: Solo, Bridges, Black Box, Mines,
  Undead und Unequal gleichzeitig offen (sechs
  Spiele, vorher vier). Loopy als siebtes kam bei
  2 MB nicht mehr auf – ehrliche Grenze dieser
  knappen Umgebung, kein KR-16/KR-05.
- Info über Mines zeigt Version 0.14.5, Logo,
  Credits und KI-Zeile ohne Scrollbalken.
- Net: viele Züge, Rückgängig/Wiederholen über
  die 24er-Grenze, Speichern (KR-16-Gegenprobe
  aus 0.14.2). Ergebnis siehe unten.
- Englisch: alle 40 Spiele gebaut, „Version
  0.14.5“ in allen 80 .geo geprüft.

## Ehrliche Grenzen

- Basebox ist nicht Johannes' ISUI-System bei
  1280×1024; ob bei ihm alle sieben gleichzeitig
  gehen, entscheidet sein Retest. Vier Spiele wie
  auf seinem Screenshot sind das erste Ziel.
- Loopy und Mines bleiben die schwersten Spiele
  (feste HAT-Tabellen 17 KB); wer sie zuletzt
  öffnet, trifft die Grenze am ehesten.
