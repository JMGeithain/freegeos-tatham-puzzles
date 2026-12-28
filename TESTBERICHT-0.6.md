# Tatham Puzzles 0.6 – Testbericht

Datum: 20. Dezember 2026 (Nacht 19./20.)
Grundlage: Simon Tathams Portable Puzzle Collection
(https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.
Vielen Dank an Johannes für die genauen Absturzmeldungen zu 0.5
(Fifteen KR-07/KR-06 bei „Neu“, Bridges KR-07 bei „Neu“,
Net KR-09 im Spiel, Cube eingefroren mit Grafikstreifen).

## Stapel in 0.5 verifiziert

Ja. `tools/build.pl` schreibt `stack 24000` in die .gp-Datei;
das Glue-Protokoll von fifteen (DE) zeigt uninitialisierte
Daten/Stapel 29.922 Byte in 0.5 gegenüber 13.922 Byte in 0.4,
also genau +16.000 Byte. Die fifteen.geo im 0.5-Paket ist
hashgleich mit der getesteten Datei
(SHA-256 6a2a779a15bb7ddc58b12bf9594ad8b887efe9ab4750b1e0149b163d57b58162).
Die Stapel-Hypothese ist damit widerlegt: Der größere Stapel
war wirksam und hat bei Johannes nicht geholfen.

## Leerstart nachgestellt

Ja, auf zwei Wegen:

1. Frischer Start ohne gespeicherten Zustand: Das Spiel öffnet
   leer („Mit Neu ein Rätsel beginnen.“) mit dem
   New/Open-Dialog der Dokumentsteuerung. Erst „New“ im Dialog
   (oder Werkzeug-„Neu“) erzeugt das Rätsel. So liefen hier
   Fifteen, Bridges, Cube, Black Box u. a. über Dialog-„New“
   plus zweimal Werkzeug-„Neu“.
2. Mit `DCO_BYPASS_BIG_DIALOG` (docControlOptions +32768) legt
   die Steuerung beim Erststart automatisch ein unbenanntes
   Dokument an; nach Wiederherstellung aus gespeichertem
   Zustand (GDCT_NONE, kein Dokumentkind) bleibt das Fenster
   leer und dialoglos – Johannes' Bild. Quellenbeleg:
   `Library/SpecUI/CommonUI/CMain/cmainUIDocumentControl.asm`,
   OLDocumentControlAttach.

„Ungespeichertes Spiel N“ zählt alle gleichnamigen
unbenannten Dateien in DOCUMENT spielübergreifend; Abstürze
lassen solche Dateien zurück, darum steigt die Nummer.

## Absturz reproduziert?

Nur einmal und nicht wiederholbar: Fifteen leer, Dialog-„New“
nach Absturz-Wiederherstellung („Start Normally“) ergab KR-09
(Screenshot gesichert). In frischem ENSEMBLE lief derselbe Weg
danach mehrfach fehlerfrei – auch mit ISUI statt Motif,
normalem CPU-Kern statt dynamic, 4 MB Speicher, 26
unbenannten Altdateien in DOCUMENT und 60 zufälligen
Links/Rechts-Klicks in Net (kleines Fenster). ISUI plus
Bypass-Option ließ hier sogar ENSEMBLE selbst mit KR-09
booten; das ist nicht Johannes' Weg (sein System bootet).

Ehrlich: Die Ursache auf Johannes' GLOBALPC ist nicht
bewiesen. Bewiesen ist nur, dass der Fehler im gemeinsamen
Frontend/Dokumentpfad sitzt (alle Spiele, fast immer bei
„Neu“, dazu Net im Spiel und Cube mit Grafikstreifen) und
nicht an Stapelgröße, Spielstand oder einzelner Engine.

## Fix in 0.6 (strukturell, gemeinsame Stellen)

- Code-Ressourcen fest (fixed) statt beweglich deklariert
  (`tools/build.pl`): Direkte Far-Aufrufe zwischen Ressourcen
  (midend_new, smalloc, Zeichnen) laufen nicht über die
  ProcCallFixedOrMovable-Brücke; nur Funktionszeiger tun das.
  Beweglicher Code ist in GEOS verwerfbar – unter Heap-Druck
  beim Allokationsschub von „Neu“ kann eine Ressource
  verschwinden, eingetragene Segmentwerte und
  Rücksprungadressen zeigen dann ins Leere (KR-06/KR-07/
  KR-09, Einfrieren). Erklärt Absturz bei trivialer
  Fifteen-Generierung, Net-Absturz im Spiel und warum hier
  mit reichlich RAM nichts passiert. Stärkster Verdacht aus
  dem Code-Audit (Objektcode-Disassembly: rohe Far-Calls,
  18 bewegliche Code-Ressourcen bei Fifteen), aber ohne
  Johannes' Retest kein Beweis.

- Kein doppeltes Erzeugen: INITIALIZE erzeugte bisher das
  Rätsel und speicherte es; ATTACH zerstörte die Engine sofort,
  erzeugte sie neu und lud aus der Datei. Jetzt bleibt die
  frisch erzeugte Engine erhalten (`initializedFile`).
- Kein Zeichnen synchron im Dokument-Attach/Detach, solange
  der New/Open-Dialog modal sein kann; Einpassen/Neuzeichnen
  als eigene Nachricht danach (`MSG_PZ_DEFERRED_FIT`).
- Kein verschachteltes Zeichnen auf demselben GState
  (Timer/Expose während eines Zeichenlaufs wird verworfen).
- Blitter versteckt den Zeiger über ImSetPtrFlags statt per
  direktem Sprung in die Video-Treiber-Strategie
  (Grafikstreifen-Verdacht).
- Arena-Blöcke 4-Byte-ausgerichtet; srealloc prüft Blockkopf.
- Statuszeilen-Text längenbegrenzt.
- Alle Änderungen verständlich deutsch kommentiert.
  Infobox mit JME-Logo, Hilfe-Absätze, F11/ESC, Größenwache,
  Verweis Simon Tatham/Daniel Nesbitt bleiben.

## Tests

Build DE+EN je 40 .geo (DE 6.739.980 Byte, EN 6.721.996 Byte).
In Basebox (50.000 Zyklen/ms, ENSEMBLE, installierte
Dateien hashgleich zu den gebauten) im Leerstart, je Spiel
Dialog-„New“ plus zweimal Werkzeug-„Neu“, sauber geschlossen:
Fifteen, Bridges, Cube, Galaxies, Mines, Loopy, Pearl,
Black Box, Net (13 von 14 Ziellisten-Spielen; Untangle war
im Test-Harness wegen Scroll-Position nicht erreichbar, kein
Programmfehler) sowie Gegenprobe Dominosa, Filling, Flip,
Solo – alle ohne Absturz. Dazu Net mit 60 zufälligen
Links/Rechts-Klicks im kleinen Fenster ohne Absturz.
Infobox/Hilfe/F11 wurden in 0.5 geprüft und in 0.6 nicht
verändert außer Versionsnummer.

Grenzen: Kein GLOBALPC, kein Johannes-System; EN nur gebaut
und stichprobenartig gestartet; Lokalisierungs-Prüfskript lag
im Arbeitsbaum nicht vor. Ob 0.6 bei Johannes läuft,
entscheidet sein Retest. Nichts hochgeladen, kein Release.
