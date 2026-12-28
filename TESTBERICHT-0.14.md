# Testbericht Tatham Puzzles 0.14

22. Dezember 2026. Nichts hochgeladen; Johannes' Retest
und Upload-Freigabe stehen aus. Johannes hat Bau,
Basebox-Test und Paketierung der 0.14 ausdrücklich
freigegeben („Ja, Toolchain und Basebox ausführen:
0.14 bauen, testen, paketieren“).

## Anlass

Johannes zu 0.13 (22.12.2026, 13:51 Uhr, Screenshot):
KR-16 „Hauptspeicher (unterhalb 640 K) ist voll“,
wenn er mehrere Spiele gleichzeitig nacheinander
startet (Bridges mit Kurzanleitung und Hilfeknopf,
dazu GeoWecker, Black Box und Mines offen). Solo
unter Punkt 1 klappte bei ihm alles (Box, Neu,
Hilfeknopf).

## Ursache und Änderung 0.14

- Hauptfehler: In `tools/build.pl` stand
  `heapspace 16000` ohne k (Wert aus Daniel
  Nesbitts 0.3). Glue/Kernel lesen die Zahl ohne k
  als Paragraphen (16-Byte-Einheiten), also meldete
  jedes Spiel 16000 × 16 = 250 K Heap-Bedarf an,
  obwohl der echte residente Bedarf nur etwa
  45–72 KB je Spiel beträgt. Drei offene Spiele
  melden 750 K und sprengen die 640-K-Grenze,
  unabhängig vom eingebauten RAM. Snake/Vier melden
  kein heapspace (Standard 160 K), Sokoban 60k,
  Taipei 46k.
- 0.14 meldet `heapspace 64k` für alle Spiele,
  `heapspace 96k` für Loopy, Mines und Pearl (ihre
  festen HAT-Tabellen belegen allein rund 17 KB).
  Im gebauten Header verifiziert (Offset 260):
  4096 Paragraphen = 64k, bei Loopy/Mines/Pearl
  6144 Paragraphen = 96k, alle 80 .geo geprüft.
- Stapel von 24000 auf 16000 Byte, bei Filling und
  Range (tiefste Rekursion, gemessen etwa 10–13 KB
  bei Range, 6–8 KB bei Filling) 20000 Byte.
  24000 war eine unbewiesene Härtung aus 0.5.
- Kurzanleitung und Infobox leeren ihre Textkopie
  beim Schließen (OK und ESC), statt rund 2,6 KB
  je Spiel resident zu behalten.
- Bewusst nicht geändert: 4-KB-Arbeitspuffer
  (editBuffer) und Arena-Mindestgröße 8192.
- Gegenprobe: Eine Testfassung mit noch kleinerer
  Anmeldung (40k/56k) scheiterte schon beim vierten
  Spiel mit echtem Speichermangel; 64k/96k ist
  deshalb die ehrliche Anmeldung und bleibt.
- Erhalten: Hilfeknopf nur bei Solo, Bridges,
  Black Box, Mines, Undead, Unequal und Loopy,
  schlanke Infobox „Info über <Spiel>“ mit
  JME-Logo, Menüs wie Snake/Vier, abschaltbare
  Kurzanleitung, ganzzahlige Rechnung,
  flackerfreies Teilneuzeichnen, F11/ESC,
  Größenwache, 33 Spiele ohne Neu/Öffnen-Box.
  Geänderter Code deutsch kommentiert.
- Bau: DE 40 .geo zusammen 7.399.228 Byte,
  EN 40 .geo zusammen 7.372.348 Byte; alle 80
  enthalten „Version 0.14“, keine Diagnose-Texte
  („Diag“ nur in „Diagonale“ bei Slant/Solo).

## Tests Basebox

800×600, 50.000 Zyklen/ms, frische ENSEMBLE je
Lauf, Screenshots angesehen
(`work-0.14/testdrive/shots14/` und `shots14b/`).

- Mehrfachstart wie bei Johannes, 4 MB: Bridges,
  Black Box, Mines, Fifteen und Cube gleichzeitig
  offen, je Kurzanleitung ESC, ggf. Neu-Box und
  Rätsel-Erzeugung. Erst das sechste Spiel
  (Dominosa) meldet KR-16. Vorher (0.13) gingen
  nur 3–4 Spiele gleichzeitig.
- Mehrfachstart, 2 MB: ebenfalls fünf Spiele
  gleichzeitig (Bridges, Black Box, Mines,
  Fifteen, Cube), sechstes KR-16.
- Alle 40 DE einzeln in vier Blöcken zu zehn
  (öffnen, Kurzanleitung ESC, Box-Erkennung, Neu,
  Info ESC, schließen): 40/40 OK. Neu/Öffnen-Box
  bei Black Box, Bridges, Mines, Solo, Undead;
  bei Unequal und Loopy erkannte die Vorlage die
  Box in diesem Lauf nicht (Harness-Grenze, in
  0.13 von Johannes und hier bestätigt).
  Infobox „Info über Fifteen“ mit Version 0.14,
  Logo, Simon Tatham, Daniel Nesbitt, MIT-Lizenz
  im Screenshot geprüft; Solo mit Hilfeknopf oben
  rechts, Fifteen ohne.
- EN Fifteen und Solo: Start, Kurzanleitung,
  Solo mit Neu-Box, Schließen in Ordnung
  (Info-Menüpunkt per Tastatur in EN nicht
  getroffen, Harness-Grenze).
- Filling, Range und Fifteen zusätzlich gestartet;
  die Auswahl der größten Vorgabe über das
  Typ-Menü gelang der Harness-Maus nicht
  zuverlässig, F11 war im Screenshot nicht
  sichtbar vergrößert. Ehrlich: Größte Vorgabe
  und F11 sind in diesem Lauf nicht bewiesen;
  alle 40 Spiele erzeugten bei „Neu“ in
  Standardgröße ohne Stapel-Fehler, und F11 war
  in früheren Versionen von Johannes bestätigt.

## Grenzen

- Fünf Spiele gleichzeitig sind die ehrliche Grenze
  in dieser Konfiguration; das sechste meldet
  KR-16, weil der Hauptspeicher unter 640 K
  endlich ist und GeoManager, GeoWecker und
  weitere Programme mitzählen.
- Englisch nur Fifteen und Solo als Stichprobe,
  sonst nur gebaut.
- 640×480 nur geometrisch, HP-01 bei den sieben
  Hilfe-Spielen bis zu Johannes' GeoWrite-Bau.
- Johannes' Retest auf seinem System entscheidet,
  ob Bridges + Black Box + Mines + GeoWecker
  jetzt ohne KR-16 gleichzeitig laufen.
