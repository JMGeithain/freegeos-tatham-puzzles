# Testbericht Tatham Puzzles PC/GEOS 0.4

Datum: 19. Dezember 2026. Grundlage: PC/GEOS-Fassung 0.3 von
Daniel Nesbitt, Originalrätsel von Simon Tatham und Mitwirkenden
(20260923.616da16, MIT-Lizenz). Gebaut und getestet in Basebox
(FreeGEOS/ISUI, 800x600 und 640x480) auf einem stark belasteten
Host (parallele Agenten); Erzeugungszeiten hier sind deshalb
keine Aussage über Johannes' System. Nichts davon ersetzt
Johannes' Retest auf seinem System.

## Reproduzierte Abstürze in 0.3

1. **Galaxies, Benutzerdefiniert 200x15, Anwenden** (DE-Original
   in Basebox): SysNotify „Ein Rätselfeld überschreitet 32 KB /
   Ungespeicherte Züge gehen verloren …“, Programm beendet,
   laufendes Spiel verloren. Ursache im Code: Die Engines lassen
   fast beliebig große Felder zu; einzelne Speicheranforderungen
   über 32.752 Byte (Arena-Allocator in `geos/alloc.c`) oder
   Speichermangel führen in `fatal()` (`geos/errors.c`), das die
   App beendet. Betrifft grundsätzlich alle Spiele über
   Benutzerdefiniert, Spiel-ID/Zufallsstartwert und große
   Löserläufe, z. B. Solo 9x9 (81x81-Brett), Mosaic 100x100,
   Untangle 100 Punkte, Map mit riesiger Gebietszahl.
2. **Listen-Dialoge unter ISUI** (Vorgaben, Benutzerdefiniert):
   Die Feld-/Vorgabenliste rendert ohne lesbare Beschriftungen
   (riesige orange Auswahlzeile, nur ein Eintrag sichtbar).
   Bedienung per Tastatur/Klick bleibt möglich, aber schlecht
   lesbar. In 0.4 **nicht behoben** (echte GenDynamicList mit
   echtem Rollbalken bleibt; Ursache im ISUI-Rendering nicht
   abschließend geklärt) – bitte auf Johannes' UI gegenprüfen.
3. **Schwarzes Rechteck** unten im Spielfeld nach
   Wiederherstellen/Maximieren unter Last, heilt nach wenigen
   Sekunden bzw. Klick (Expose-/Neuaufbau-Artefakt, auch in 0.4
   einmal gesehen). Kein Absturz.
4. Lange Erzeugung großer Vorgaben (z. B. Galaxies 15x15,
   Mines) wirkt wie ein Hang; unter Host-Last hier Minuten.
   Das ist Erzeugungszeit, kein Absturz, kann auf langsamer
   Hardware aber ebenso aussehen.

Nicht reproduziert: ein Absturz beim bloßen Öffnen/Spielen der
Vorgaben. Welche Spiele bei Johannes abgestürzt sind, ist noch
offen; bitte Spiel, Vorgabe/Größe, Aktion und Meldung melden.

## Fixes in 0.4

- **Größenwache** (`geos/puzzle.goc`, Grenzen je Spiel in
  `tools/build.pl`): Vor Benutzerdefiniert, Vorgaben, Spiel-ID/
  Zufallsstartwert und Lösen werden die kodierten Parameter
  geprüft (Dimensionen, Zellen, weitere Zahlen wie Gebiets-/
  Minenzahl; Solo-Jigsaw „9j“ gesondert). Zu große Felder werden
  mit Meldung abgelehnt, das laufende Spiel bleibt unverändert.
  Grenzen aus Host-Messung aller 329 Vorgaben (Erzeugung +
  Lösen) und Skalierung auf ca. doppelte Zellenzahl: Wo das
  schon langsam war oder Einzelanforderungen Richtung 32 KB
  gingen (Galaxies, Pearl, Solo, Rectangles, Mosaic, Pattern,
  Tents …), Grenze = größte Vorgabe; sonst ca. doppelte bis
  vierfache Zellenzahl. Alle 329 Vorgaben kommen durch die
  Wache (Host-Test `guard_test.py`, 329/329 plus Grenzfälle).
- **Vollbild**: Ansicht-Menü „Vollbild ein/aus (F11)“ wie bei
  Johannes' anderen FreeGEOS-Apps (Hauptfenster maximieren/
  wiederherstellen), F11 nur bei erstem Tastendruck, ESC
  verlässt das Vollbild. Spielfeld skaliert über das vorhandene
  `FitPuzzle()` mit; Fenster frei vergrößerbar wie bisher.
- **Systemschriften**: Spielfeld-Text in Berkeley (Bitmap-
  Größen 9/10/12/14/18 gerundet), über 18 Punkt University 24,
  statt URW Sans/Mono. Kein `GrFontMetrics` mehr (Grundlinie
  fest abgeleitet), Schrift wird nur bei Größenwechsel gesetzt.
- **ESC** schließt Infobox, Hilfe und alle Dialoge.
- **Infobox 0.4** mit Simon Tatham und Daniel Nesbitt; Hilfe-
  Texte aller 40 Spiele (DE/EN) um F11/ESC/Größenwache ergänzt.
- Deutsche Kommentare an allen geänderten Stellen.

## Build

- DE: 40 `.geo`, gesamt 6.589.452 Byte (größte mines 373.970,
  loopy 335.228, pearl 329.534; kleinste fifteen 125.792).
- EN: 40 `.geo`, gesamt 6.570.460 Byte (mines 373.890,
  loopy 334.668, pearl 328.750; fifteen 125.328).
- Toolchain wie `Source/docs/BUILD.txt`, aber SDK-Checkout
  f0d0740dff1c (2026-12-05) statt gepinntem 01c7a017
  (SDK 2026-11-15); Watcom-Snapshot hashgleich zur BUILD.txt.
  Größen weichen deshalb leicht von 0.3 ab (DE gesamt 0.3:
  6.489.340 Byte).
- Lokalisierung: `check-localization.pl` PASS (752 Übersetzungen,
  Menü-Hotkeys inkl. Ansicht/Vollbild geprüft).
- Host-Checks: Allocator PASS (30.000 Iterationen), Hat-Tabellen
  PASS, Save-Selbsttest PASS, Zahlenformat PASS.
- Host-Sonde: alle 329 Vorgaben erzeugt und gelöst
  (Ergebnisse in `Source/tests/groessen-sonde/`); langsamste
  Erzeugung Pearl 10x10, größte Speicherwerte bei
  Mines/Loopy-Hat-Kacheln und Rectangles (Host-Strukturgrößen,
  nicht 1:1 GEOS).

## Laufzeittests in Basebox (Screenshots angesehen)

800x600, DE (finale Dateien): PUZZLES-Ordner mit 40 Symbolen;
Galaxies neu, Zug, Typ > Benutzerdefiniert Breite 200 >
Anwenden → Meldung „Dieses Rätsel ist für dieses System zu
groß …“, Spiel bleibt erhalten (0.3 stürzte hier ab);
F11 Vollbild und ESC zurück; Fifteen neu, Vollbild mit
University-Zahlen, ESC, F3 mit Speicherabfrage, Schließen;
Mines neu (Erzeugung unter Last langsam), Zellen geöffnet,
farbige Berkeley-Zahlen, Timer läuft, Schließen/Wiederöffnen.
EN (finale Dateien): Fifteen mit View-Menü, Neu, F11, ESC.
640x480, DE: Desktop, World, PUZZLES, Fifteen Neu, F11
Vollbild, ESC zurück – alles vollständig sichtbar.
Dialog-ESC am Zufallsstartwert-Dialog geprüft.

Grenzen dieser Tests: Nicht alle 40 Spiele wurden einzeln in
der echten Fensteroberfläche geöffnet/gespielt (Host-Erzeugung
und -Lösen aller Vorgaben plus Stichproben oben); andere
UI-Stile (CUA) und knapper Speicher (640 KB) wurden für 0.4
nicht erneut geprüft (0.3-Bericht dazu bleibt Grundlage);
Animation/Timer nur stichprobenartig; Resize während
Animation/Drag nicht geprüft; Listen-Dialoge unter ISUI
weiterhin schlecht lesbar (siehe oben); Basebox-Screenshot-
Farben können Rot/Blau vertauschen und sind kein Farb-Beweis;
Flackern ist in Basebox kaum beurteilbar.

## Paket und Repository

- Paket `freegeos-tatham-puzzles-0.4.zip`: `LIESMICH.TXT`/
  `README.TXT` (CP850, CR+LF) mit exakter Installation,
  `Deutsch/WORLD/PUZZLES` und `English/WORLD/PUZZLES` je
  40 `.geo`, `Handbuecher/Deutsch|English` je 40 Anleitungen
  (CP850, CR+LF, 8.3-Namen), `CHANGELOG.md`, `LICENSE.txt`,
  dieser Testbericht, `SHA256SUMS`. Ausgelieferte `.geo` sind
  hashgleich mit den gebauten/getesteten Dateien.
- Repository `repo/`: README mit Attribution, CHANGELOG,
  LICENSE, TESTBERICHT, `fertig/` (DE/EN), `Handbuecher/`,
  `Source/` (Engines, Oberfläche, Lokalisierung, Symbole,
  Bauskripte, Doku, Testskripte inkl. Größen-Sonde),
  neue Screenshots.
- Auslassungen mit Begründung: Verification-Rohdaten der 0.3
  (ca. 200 MB Ergebnisartefakte), Debug-`.sym` (80 Dateien,
  nur zum Debuggen), Test-Ergebnisordner und Bau-Zwischenstände
  (reproduzierbar), Originalarchiv 0.3 (wird Release-Asset,
  nicht ins Repo). Der GitHub-Upload erfolgt durch den
  Koordinator, nicht aus diesem Testlauf.

## Offene Punkte für Johannes' Retest

1. Galaxies Benutzerdefiniert 200: Meldung statt Absturz?
2. F11/ESC und Fensterziehen in mehreren Spielen; Zahlen in
   Fifteen/Solo maximiert (University) lesbar genug?
3. Größte Vorgaben der schweren Spiele (Galaxies, Mines,
   Loopy, Bridges, Black Box, Pearl) inkl. Lösen, Schließen,
   Wiederöffnen auf deinem System.
4. Listen-Dialoge (Vorgaben/Benutzerdefiniert) in deiner UI:
   lesbar oder wie hier unter ISUI kaputt?
5. Welche Spiele sind in 0.3 bei dir abgestürzt (Spiel, Größe,
   Aktion, Meldung)? Nur damit lässt sich genau das gegenprüfen.
6. Ein gespeichertes Spiel mit Feld über der neuen Grenze kann
   beim Öffnen weiterhin an der Speichergrenze scheitern.

## Nacharbeit: alle 40 Spiele in der Fensteroberfläche (19. Dezember 2026, abends)

Die oben genannte Lücke ist geschlossen. Alle 40 deutschen
`.geo` der finalen 0.4 (hashgleich mit `Source/bin-de`, in
`WORLD/PUZZLES` der Testinstallation) wurden in Basebox/
FreeGEOS (ISUI, 800x600) einzeln in der echten
Fensteroberfläche durchlaufen: aus dem PUZZLES-Ordner
geöffnet (Erststart-Dialog New/Open, wo er kam), mit „Neu“
ein neues Spiel der Standardvorgabe erzeugt
(Speicherabfrage ggf. mit „Delete it“ beantwortet),
Mausklick in die Feldmitte plus Cursortasten Rechts/Runter
als typische Aktion, F11 Vollbild ein, F11 wieder aus,
Schließen per F3 (Speicherabfrage mit „Delete it“).
Je Spiel liegen zwei Screenshots vor (Normalfenster nach
der Aktion und Vollbild; `work-0.4/testdrive/shots40/`,
Kontaktbögen `kontakt-a-spiel-1/2.png` und
`kontakt-b-f11-1/2.png`, alle angesehen; Rot/Blau-Tausch
der Basebox-Screenshots beachtet). Ergebnis: 40/40 OK,
kein Absturz, kein Hänger, kein SysNotify.

| Nr. | Spiel | Ergebnis | Nr. | Spiel | Ergebnis |
|---:|---|---|---:|---|---|
| 1 | Black Box | OK | 21 | Palisade | OK |
| 2 | Bridges | OK | 22 | Pattern | OK |
| 3 | Cube | OK | 23 | Pearl | OK |
| 4 | Dominosa | OK | 24 | Pegs | OK |
| 5 | Fifteen | OK | 25 | Range | OK |
| 6 | Filling | OK | 26 | Rectangles | OK |
| 7 | Flip | OK | 27 | Same Game | OK |
| 8 | Flood | OK | 28 | Signpost | OK |
| 9 | Galaxies | OK | 29 | Singles | OK |
| 10 | Guess | OK | 30 | Sixteen | OK |
| 11 | Inertia | OK | 31 | Slant | OK |
| 12 | Keen | OK | 32 | Solo | OK |
| 13 | Light Up | OK | 33 | Tents | OK |
| 14 | Loopy | OK | 34 | Towers | OK |
| 15 | Magnets | OK | 35 | Tracks | OK |
| 16 | Map | OK | 36 | Twiddle | OK |
| 17 | Mines | OK | 37 | Undead | OK |
| 18 | Mosaic | OK | 38 | Unequal | OK |
| 19 | Net | OK | 39 | Unruly | OK |
| 20 | Netslide | OK | 40 | Untangle | OK |

Anmerkungen aus dem Lauf:

- Mines und Pearl erzeugen die Standardvorgabe unter
  Host-Last langsam (hier ca. 12–17 s; das Feld wird
  gezeichnet, bevor Eingaben angenommen werden). Ein zu
  früh gesendetes F11 ging dabei verloren; mit Warten
  bzw. Wiederholung schaltet F11 bei beiden sauber um.
  Das ist Erzeugungszeit, kein Absturz, kann auf
  langsamer Hardware aber wie ein Hänger aussehen.
- Mehrere Läufe wurden durch den stark belasteten Host
  gestört (Basebox-Prozess beendet, Klicks verloren,
  einmal VM-Neustart); betroffene Spiele wurden
  vollständig wiederholt. Das waren keine Spielfehler.
- Die Fenster kaskadieren bei jedem Spiel um ca.
  31/20 Pixel nach rechts unten (Oberflächenverhalten,
  auch nach F11-aus); nach Neustart der Oberfläche
  beginnt die Kaskade wieder oben links.

Grenzen auch dieser Nacharbeit: Nur die deutschen
Fassungen wurden alle 40 einzeln geprüft, die englischen
nur stichprobenartig (Fifteen, siehe oben). Andere
UI-Stile (CUA) und knapper Speicher (640 KB) wurden für
0.4 nicht erneut geprüft. Die Listen-Dialoge
(Vorgaben/Benutzerdefiniert) sind unter ISUI weiterhin
schlecht lesbar (siehe oben, in 0.4 nicht behoben).
Geprüft wurde je Spiel die Standardvorgabe mit einer
Aktion, nicht alle Vorgaben, Lösen, Speichern/Laden oder
langes Spielen; Johannes’ Retest auf seinem System
bleibt der Maßstab.
