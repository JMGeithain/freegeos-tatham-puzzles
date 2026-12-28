# Tatham Puzzles 0.5 – Testbericht

Datum: 19. Dezember 2026. Grundlage: Johannes' Retest der 0.4 auf
seinem System (`C:\GLOBALPC\WORLD\PUZZLES`, LOADER.EXE,
50000 Zyklen/ms, ISUI). Vielen Dank für die genauen Meldungen mit
Screenshots!

## Johannes' Bilanz zu 0.4

OK: Dominosa (maximiert, „Spiel 10“), Filling („Spiel 11“, Start
relativ lang, Fenster springt nach dem Start), Flip (startet,
Fenster springt ebenfalls), Solo (funktioniert, Spielfeld wird
beim Aufbau dreimal hintereinander neu gezeichnet).

Fehler, alle deutsch, meist kleines Fenster, leere Spielfläche,
Status „Mit Neu ein Rätsel beginnen.“:

- Net: KR-09 im Spiel (maximiert, 5×5, „Spiel 6“, „Aktiv: 3/25“)
- Black Box: Einfrieren nach dem Start (Sanduhr)
- Bridges: KR-07 unmittelbar nach „Neu“
- Cube: KR-07 bei „Neu“, Spielfeld schon teilweise gezeichnet
- Fifteen: KR-09 bei jedem Klick auf „Neu“, noch nie spielbar
- Galaxies: KR-09 bei „Neu“, zweiter Versuch friert bei „Neu“ ein
- Mines: KR-07
- Loopy: KR-06
- Pearl: KR-09 bei „Neu“

Fehlercodes aus den FreeGEOS-Quellen
(`Library/Kernel/Boot/bootStrings.asm`): KR-06 =
KS_TE_BREAKPOINT (Breakpoint/INT3), KR-07 = KS_TIE_ILLEGAL_INST
(illegale Instruktion), KR-09 = KS_ILLEGAL_HANDLE (ungültiges
Handle). Absturz und Einfrieren bei derselben Aktion („Neu“) und
drei verschiedene Codes sprechen für einen nichtdeterministischen
Speicher-/Handle-Fehler im gemeinsamen Neu-/Erzeugungspfad.

## „Spiel 10“, „Spiel 11“ – woher kommt die Nummer?

Das Frontend setzt nur den Namen „Ungespeichertes Spiel“; die
Nummer hängt die GEOS-Dokumentsteuerung an, damit unbenannte
Dokumente nicht kollidieren. Sie zählt über Spielstarts und
Sitzungen hinweg weiter (Dominosa 10, danach Filling 11), auch
über Abstürze hinweg. Sie ist kein Hinweis auf nicht freigegebene
Dokumente oder Handles, sondern nur ein Zähler der bisher
angelegten unbenannten Dokumente.

## Reproduktionsversuche (Basebox, deutsche 0.4)

Keiner der neun Fehler ließ sich hier reproduzieren:

- Bridges: 6× „Neu“ bei 50000 Zyklen, 4× bei 4 MB – OK.
- Cube: 4× „Neu“ bei 50000 Zyklen – OK.
- Black Box: zwei Kaltstarts mit Warten und „Neu“ – OK, Feld
  erschien jeweils vollständig (hier öffnet das Spiel direkt mit
  Dokument, bei Johannes erst nach „Neu“).
- Lange Sitzung bei 50000 Zyklen: Bridges, Cube, Black Box,
  Dominosa, Net je Öffnen/„Neu“/Schließen, danach Fifteen
  4× „Neu“ – alles OK.
- 0.4 war vorher schon mit allen 40 Spielen einzeln geprüft
  (Öffnen, Neu, Aktion, F11 an/aus, Schließen: 40/40 OK).

Die Ursache ist damit **nicht bewiesen**. Die Unterschiede zu
Johannes' Umgebung (GLOBALPC-Installation, INI-Zustand,
Dokumentsteuerung, CPU-Tempo, Speicher) konnten hier nicht
vollständig nachgebaut werden.

## Härtungen in 0.5 (gemeinsames Frontend, alle 40 Spiele)

- Stapel 8000 → 24000 Byte (`tools/build.pl`): Erzeugung, Löser
  und Zeichnen laufen verschachtelt; ein Stapelüberlauf
  beschädigt Rücksprungadressen und Handles und erklärt KR-06,
  KR-07, KR-09 und Einfrieren gleichermaßen. Hauptverdacht.
- Arena-Speicher (`geos/alloc.c`): Zeiger-, Grenzen- und
  Blockkopf-Prüfung; ungültige/doppelte Freigaben werden
  ignoriert statt `fatal()` oder Arena-Beschädigung;
  `MemLock`-Ergebnis geprüft.
- Zeichenpfad (`geos/puzzle.goc`): GState-/Fenster-Handles vor
  jedem Zeichnen geprüft; nachträgliche Expose-Nachrichten für
  geschlossene Fenster verworfen; Animations-Timer stoppt beim
  Schließen des Fensters.
- Programmende gibt nichts mehr frei, damit wartende Nachrichten
  nicht auf freigegebene Blöcke zugreifen (KR-09-Muster wie bei
  Notensatz 1.4; der Kern räumt selbst ab).
- Blitter (`geos/draw.c`): Speichermangel bei der
  Zieh-Momentaufnahme beendet das Programm nicht mehr.

## Infobox, Hilfe, Fenster

- Neue Infobox mit Johannes' JME-Logo, Spielname, Version 0.5,
  Simon Tathams Portable Puzzle Collection mit Original-URL,
  Originalrätsel von Simon Tatham und Mitwirkenden,
  PC/GEOS-Ausgabe 0.3 von Daniel Nesbitt, native PC/GEOS-Ausgabe,
  Originalversion 20260923.616da16, 0.4/0.5 Vollbild F11 und
  Größenwache, MIT-Lizenz, Kurzanleitung. ESC und OK schließen.
  In Basebox angesehen (Fifteen deutsch): Logo, alle Zeilen mit
  Leerzeichen, sauber zentriert.
- Hilfefenster 520×320, Berkeley 12, echter Rollbalken. Ursache
  des Klebens gefunden: GEOS-Text kennt `\r` als Absatzende,
  `\n` verschwand spurlos – die Bau-Skripte (`tools/build.pl`,
  `tools/localize.pl`) erzeugen jetzt echte Absätze. In Basebox
  angesehen: Absätze und Leerzeichen stimmen.
- Echte PC/GEOS-Hilfe: ehrlich nein in dieser Runde. Hilfe-Dateien
  (`USERDATA\HELP`) werden in GeoWrite erstellt; ein
  Help-Compiler liegt dem SDK nicht bei (nur das HelpSamp-
  Beispiel). Das verbesserte Hilfefenster enthält den
  vollständigen Handbuchtext; keine Attrappe als „echte Hilfe“.
- Fenster-Springen: `HINT_CENTER_WINDOW` wie bei Johannes'
  anderen Programmen, damit das Fenster gleich an der
  endgültigen Position öffnet. Ob das Springen bei ihm ganz weg
  ist, muss sein Retest zeigen – hier war es im schnellen Test
  nicht sichtbar. Das dreifache Neuzeichnen bei Solo hängt
  vermutlich mit denselben Resize-/Redraw-Runden zusammen;
  ehrlich: nicht bewiesen behoben, bitte gegenprüfen.
- Startdauer: Filling-Start bei Johannes relativ lang. Hier bei
  50000 Zyklen: Öffnen ca. 8–10 s (inkl. Harness-Wartezeit),
  „Neu“ ca. 5 s je Spiel (Fifteen, Galaxies). Die Zeit geht in
  Erzeugung/Löser und erstes Zeichnen; eine Sanduhr zeigt das
  System bereits. Keine künstliche Beschleunigung auf Kosten der
  Korrektheit.

## Tests 0.5 (Basebox, 50000 Zyklen, deutsch)

- Vollbuild DE+EN: je 40 `.geo` (DE gesamt ca. 6,73 MB,
  EN ca. 6,71 MB), Lokalisierungsprüfung bestanden
  (759 Übersetzungen).
- Fifteen: Öffnen, 3× „Neu“, Datei-Menü, Infobox (ESC zu),
  Hilfe per F1 (ESC zu), F11/ESC, Schließen – OK, Screenshots
  angesehen.
- Galaxies 3× „Neu“, Mines 2× „Neu“, Pattern 3× „Neu“ – OK.
- Nicht erneut alle 40 einzeln wie bei 0.4; EN nur Build.

## Grenzen und Retest-Wünsche an Johannes

- Nichts ist als behoben bewiesen, was nur hier läuft. Bitte
  zuerst Fifteen (Start, „Neu“), dann Bridges, Cube, Galaxies,
  Mines, Loopy, Pearl, Black Box und Net maximiert prüfen und
  je Spiel Ergebnis + Fehlercode melden.
- Bitte auch prüfen: Infobox (Logo, ESC/OK), Hilfe (Absätze),
  Fenster-Springen bei Filling/Flip, dreifaches Zeichnen bei
  Solo, Startdauer Filling.
- Paket nur Testpaket, nichts hochgeladen. Upload erst nach
  Johannes' Retest und Freigabe.
