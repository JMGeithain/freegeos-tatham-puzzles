# Tatham Puzzles 0.7 – Testbericht

Datum: 20. Dezember 2026
Grundlage: Simon Tathams Portable Puzzle Collection
(https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.
Vielen Dank an Johannes für die Meldung zu 0.6: Fifteen
stürzte bei ihm bei „Neu“ weiter ab, diesmal KR-03
(KS_TE_BOUND, Folgesymptom wilder Ausführung; einen
Bounds-Check gibt es im Code nicht). Zuvor: 0.4 KR-09,
0.5 KR-07/KR-06 bei Fifteen/„Neu“.

## 0.6-Fixed-Annahme widerlegt (Audit, belegt)

- Die direkten Far-Aufrufe zwischen Code-Ressourcen sind
  in 0.3/0.4/0.5 als GRT_CALL-Relocationen (Info-Byte
  0x24 = GRS_RESOURCE + GRT_CALL) eingetragen, bei
  Fifteen 471 Stück in Daniels Original 0.3 (hier an der
  Originaldatei nachgezählt), 465 in 0.5. Der Kernel
  ersetzt sie durch ein INT-Trampolin, das die
  Zielressource lädt und sperrt. Funktionszeiger laufen
  über ProcCallFixedOrMovable (geos/calls.h). Beweglicher
  Code war also korrekt verdrahtet; die 0.6-Prämisse
  („direkte Aufrufe laufen nicht über eine Brücke, Code
  kann verschwinden“) war falsch.
- `fixed` in 0.6 kostete: Fixed-Summe Fifteen 7.248
  (0.3) → 111.684 Byte (0.6), 104.468 Byte Code sofort
  resident, nie verwerfbar. Alle 40 DE-Spiele zusammen:
  Fixed-Summe 6.038.470 Byte in 0.6 (Mines allein
  351.448).
- Nebenbefund Basebox (Repro-Läufe, siehe
  work-0.7-repro/REPRO-BERICHT.md): Eine zweite
  Tatham-App öffnete in 0.6 bei keiner memsize
  (1–16 MB) neben einer offenen (FM-33), GeoWrite
  (beweglicher Code) dagegen schon. Reproduktion des
  „Neu“-Absturzes unter Speicherdruck (memsize 1–16 MB,
  Heap-Füller, 24× „Neu“) negativ.
- Echte GEOS-Programme (Sokoban, PDFViewer) nutzen
  beweglichen Code, `fixed` nur für kleine residente
  Teile.
- Token DE/EN identisch PZ00–PZ39, auch 0.3–0.5 gleiche
  Token; Infobox zeigt die Version (0.6 nachgewiesen).
  Spiele schreiben nur [Tatham<spiel>] preferences in
  die INI; Leerstart kommt von feldweitem
  docControlOptions plus gespeichertem Zustand.

## Änderung in 0.7

Nur eine: Code-Ressourcen wieder beweglich wie im
Original (`code read-only shared` statt
`code fixed read-only shared` in tools/build.pl, mit
verständlichem deutschen Kommentar inkl. GRT_CALL-
Beleg, Heap-Kosten und FM-33). Alle übrigen
0.6-Härtungen bleiben: kein Doppel-Erzeugen
(initializedFile), MSG_PZ_DEFERRED_FIT statt Zeichnen
synchron im Attach, kein verschachteltes Zeichnen,
Blitter über ImSetPtrFlags, Arena 4-Byte-Ausrichtung
mit Blockkopfprüfung, Status-Längenbegrenzung.
Version 0.7 durchgängig: Infobox mit JME-Logo und
bisherigem Inhalt (Simon Tatham / Daniel Nesbitt),
Hilfe-Absätze, README/LIESMICH, Changelog mit Dank an
Johannes und ehrlichem Eintrag (Fixed-Annahme
widerlegt, Ursache weiter unbewiesen).

## Build und Verifikation an den Dateien

Build DE+EN je 40 .geo (DE 6.739.980 Byte,
EN 6.721.996 Byte). Eigener Geode-Parser
(work-0.7/geoanalyse.py, Format nach pcgeos
Tools/include/geode.h und Tools/glue/geo.c), an
0.3/0.5/0.6 gegen die Audit-Zahlen validiert
(7.248 / 111.684 / 104.468 / 471 exakt reproduziert).

Fifteen DE 0.7 (129.548 Byte, SHA-256
9a33101a3a8fdbd383d98375a5507c546f4df6ae54f460f678896d1ba611c63a,
Token PZ04):

- 17 Code-Ressourcen, Flags alle 0x0A72
  (read-only + code + shared + discardable + swapable
  + discarded = beweglich/verwerfbar, wie 0.3/0.5;
  0.6: 0x0AC0 fixed).
- GRT_CALL-Ressourcen-Relocationen wieder vorhanden:
  465 (0.6: 0, dafür 601 GRT_SEGMENT; 0.7: 136).
- Fixed-Summe wieder klein: 7.216 Byte (0.6: 111.684;
  Glue-Protokoll „Fixed size: 7216 bytes“ bestätigt).
  Alle 40 DE: Fixed-Summe 415.592 Byte (0.6:
  6.038.470), größtes Mines 36.984 (0.6: 351.448).
- Versionsstring „Version 0.7“ in der Datei, deutsche
  Infobox-Zeile „0.4-0.7: Vollbild (F11),
  Größenwache, Korrekturen.“ Alle 80 .geo geprüft:
  Code-Flags durchgängig 0x0A72, „Version 0.7“
  enthalten, GRT_CALL je Spiel 465–1.597, Token DE=EN
  (PZ00–PZ39).

## Tests in Basebox

Basebox (50.000 Zyklen/ms, memsize 4 MB, ENSEMBLE
frisch aus ENSEMBLE-pristine, installierte .geo
hashgleich zu den gebauten; Harness
work-0.7/testdrive/test07.py, Screenshots shots07/,
Logs main.log/diag3.log/en3.log). Hauptlauf DE
42/42 Prüfungen ok:

- Leerstart Fifteen: „Mit Neu ein Rätsel beginnen.“
  mit New/Open-Dialog (Screenshot), Dialog-„New“
  erzeugt Rätsel, danach 6× Werkzeug-„Neu“, jedes Mal
  Bildänderung nach ~1,7 s, stabil ~3,7 s, kein
  Absturz, kein Fehlerdialog.
- Infobox Datei > Über: „Fifteen / Version 0.7“,
  JME-Logo, Simon Tatham, Daniel Nesbitt 0.3,
  0.4-0.7-Zeile; ESC schließt, Spiel bleibt.
- Hilfe F1: breites Fenster, echte Absätze, deutscher
  Text; ESC schließt. F11 Vollbild (Neu-Knopf oben
  links, Spielfeld groß), ESC zurück auf Normalgröße.
- Entscheidend, FM-33-Regressionstest: Fifteen offen
  lassen, Solo zusätzlich öffnen – geht wieder:
  Solo Leerstart, Dialog-„New“, Werkzeug-„Neu“,
  beide Apps gleichzeitig offen (Screenshot, zwei
  Taskleisten-Einträge). Solo sauber geschlossen,
  Fifteen danach noch da und ein weiteres
  Werkzeug-„Neu“ ok, dann geschlossen. In 0.6 war
  genau das bei jeder memsize FM-33.
- Bridges, Cube, Black Box, Net je Leerstart +
  Dialog-„New“ + Werkzeug-„Neu“, sauber geschlossen;
  Gegenprobe Dominosa und Solo (oben) ebenso.
- EN-Stichprobe: Fifteen Leerstart, Dialog-„New“,
  Werkzeug-„Neu“, Infobox „Version 0.7“, ESC,
  Schließen – 7/7 ok (Screenshot).

## Diagnose-Fifteen

Einzelne deutsche fifteen.geo auf 0.7-Codebasis
(Bau mit PUZZLES_DIAGNOSE=1, Define nur für diese
Fassung; normale 0.7 enthält die Marken nicht),
130.116 Byte, SHA-256
8331a86de802879dfd52954e3be8f96744e8765de95d34d34fc561ea50397814,
Token PZ04, Code-Flags 0x0A72, 465 GRT_CALL,
Fixed-Summe 7.392 Byte. Sichtbare Prüfmarken in der
Statuszeile, jede wird mit VUM_NOW sofort gezeichnet
und ~0,3 s gehalten, bevor der nächste Schritt läuft:

1. „Diag 1: Neu gedrueckt“ – danach altes Dokument
   schließen / neues anlegen (nur Werkzeug-/Menü-„Neu“;
   beim Dialog-„New“ beginnt es mit Marke 2).
2. „Diag 2: Dokument erzeugt“ – danach Engine
   erzeugen (StartEngine/midend_new).
3. „Diag 3: Engine erzeugt“ – danach Vorgaben und
   Rätsel generieren (midend_new_game).
4. „Diag 4: Raetsel generiert“ – danach in die
   Dokumentdatei speichern und ATTACH.
5. „Diag 5: erstes Zeichnen“ – danach Einpassen und
   erstes Zeichnen (FitPuzzle).
6. „Diag 6: fertig“ – danach läuft das Spiel normal;
   Marke bleibt stehen, bis ins Feld geklickt oder
   eine Taste gedrückt wird.

Infobox zeigt „Fifteen Diagnose“ und „Version 0.7
Diagnose“, damit sie von der normalen 0.7
unterscheidbar ist. Warnung: gleicher Token PZ04, nur
eine fifteen.geo gleichzeitig in WORLD\PUZZLES.

Basebox-Test (installierte Datei hashgleich):
Dialog-„New“ Marken 2–6 der Reihe nach im
Schnell-Screenshot-Polling eingefangen,
Werkzeug-„Neu“ Marken 1–6 ohne Zwischentext
(DETACH überschreibt Marke 1 nicht), danach Feldklick
(Status normal), weiteres „Neu“, Infobox mit
„Diagnose“, ESC, Schließen – 8/8 ok. Spiel läuft
danach normal.

## Paket und Repo

Paket freegeos-tatham-puzzles-0.7.zip wie 0.6:
166 Dateien (DE+EN je 40 .geo + Handbücher,
LIESMICH.TXT/README.TXT CP850/CR+LF, Changelog,
Lizenz, dieser Testbericht, SHA256SUMS geprüft,
.geo hashgleich zu den getesteten). Repo-Baum
~/workspace/tatham-puzzles/repo lokal auf 0.7
aktualisiert. Diagnose-Paket diagnose-fifteen.zip
(fifteen.geo + LIESMICH.TXT CP850/CR+LF) daneben in
~/workspace/tatham-puzzles/diagnose-fifteen/.
Nichts hochgeladen, kein Release.

## Grenzen

Ursache auf Johannes' GLOBALPC weiter unbewiesen:
Hier stürzt nichts ab, weder 0.6 unter Speicherdruck
noch 0.7 im Normaltest. 0.7 stellt den Original-
Zustand beim Code wieder her und behebt nachweislich
den FM-33-Schaden aus 0.6; ob „Neu“ bei Johannes
jetzt läuft, entscheidet sein Retest. Stürzt es
weiter, zeigt die Diagnose-Fifteen die letzte
erreichte Marke. Kein GLOBALPC hier, EN nur
Stichprobe, übrige 33 Spiele nur gebaut und
dateiseitig geprüft (Flags/Version/Token), nicht
einzeln gestartet.
