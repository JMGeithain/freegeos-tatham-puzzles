# Testbericht Tatham Puzzles 0.11 (22. Dezember 2026)

Johannes hat 0.10 auf seinem System bestätigt: „Alles
funktioniert prima 1 bis 5.“ (Fifteen-Infobox, Net,
Signpost, Bridges/Cube/Galaxies/Black Box, Typ >
Vorgaben, Einstellungen, Flackern; Screenshot Slant mit
Vorgaben-Untermenü, Spiel 33). Danke! Neuer Auftrag:
Menüs PC/GEOS-like wie bei „Snake“ oder „Vier“ im SDK,
abschaltbarer Startbildschirm „Kurzanleitung“ statt
Hilfe, auch im Spiel-Menü; Präzisierung: Kurzanleitung
ersetzt die Hilfe, kein Fragezeichen-Knopf, nur wo
größere Erklärungen nötig sind eine Hilfe vorsehen, die
Johannes in GeoWrite baut.

## Vorbilder Snake und Vier

Gefunden im FreeGEOS-Quellbaum: Snake
(`Appl/Breadbox/snake/snake.goc`) und Vier = Four in a
Row (`Appl/Breadbox/EntPak/Row4/row4.goc`, deutscher
Name „Vier (in einer Reihe)“ in der Übersetzung).
Beide: kein Hilfe-Menü, kein Fragezeichen-Knopf
(`HINT_PRIMARY_NO_HELP_BUTTON`), Spiel-Menü als
Datei-Menü der Oberfläche (`GIGT_FILE_MENU`, System
hängt Beenden/Info selbst an), Optionen-Menü mit
echten Auswahlgruppen (Klänge/Geschwindigkeit/Level als
Radioknöpfe in Untermenüs). Vier hat zusätzlich den
abschaltbaren Startbildschirm „Quick Tips“: modaler
Dialog beim Start, Häkchen „Show this Dialog box when
Four in a Row starts“, INI-Schlüssel `showTips`, im
Spiel-Menü wieder aufrufbar. Genau diese Bauart hat
0.11 übernommen.

## Neue Menüstruktur (alle 40 Spiele DE+EN)

- **Spiel**: Neu/Öffnen/Speichern (Dokumentsteuerung),
  Neu starten, Spiel-ID, Zufallsstartwert,
  Kurzanleitung, (nur bei sieben Spielen: Hilfe),
  Info über <Spiel>, Beenden.
- **Bearbeiten**: Rückgängig, Wiederholen, Lösen.
- **Typ**: Vorgaben als echtes Untermenü mit Rollbalken
  und Häkchen (Loopy 45 Vorgaben), Benutzerdefiniert.
- **Optionen**: Einstellungen, Vollbild ein/aus (F11),
  Häkchen „Kurzanleitung beim Start anzeigen“.
- Kein Hilfe-Menü, kein Fragezeichen-Knopf. Hotkeys
  unterstrichen, echte Umlaute, „...“ hängt die
  Oberfläche selbst an.
- **Einstellungen/Benutzerdefiniert**: Alle Einträge
  stehen gleichzeitig als echte Zeilen im Dialog –
  Beschriftung links, daneben Textfeld für Zahlen,
  Häkchen-Knopf für Ja/Nein, Auswahl-Liste für
  Auswahlwerte (wie die Klang-Knöpfe in Vier).
  Anwenden/Abbrechen als echte Knöpfe nebeneinander,
  ESC bricht ab. Keine Einstellungs-Liste und keine
  blauen Ein-Zeilen-Listen mehr. Acht Zeilen reichen
  für alle Spiele (höchstens sechs Einträge).
- **Kurzanleitung**: Startbildschirm wie „Quick Tips“
  in Vier, erscheint beim Start, Häkchen „Beim Start
  anzeigen“ (INI `showTips` je Spiel, sofort
  gespeichert), im Spiel-Menü und mit F1 wieder
  aufrufbar, ESC oder OK schließt. Inhalt erklärt Ziel,
  Bedienung und wichtigste Regeln (Anleitung ohne
  Parameter-Abschnitt, höchstens 2400 Zeichen plus
  Menü-Fußzeile), Berkeley 12, echter Rollbalken.

## Spiele mit vorgesehener GeoWrite-Hilfe

Maßstab Länge und Komplexität der Anleitung. Nur diese
sieben haben zusätzlich „Hilfe“ im Spiel-Menü, das die
von Johannes in GeoWrite gebaute Hilfedatei öffnen wird
(`USERDATA\HELP`, Dateiname = Spieltitel); solange sie
fehlt, meldet das System ehrlich „help file not found“
(HP-01) statt Fake-Hilfe:

- Solo (6043 Byte Anleitung, Sudoku-Varianten)
- Bridges (5673, Insel-/Brückenregeln)
- Black Box (5583, Strahlengang)
- Mines (4629, viele Optionen)
- Undead (4456) und Unequal (4438, Sudoku-artig mit
  Zusatzregeln)
- Loopy (3968, viele Gittertypen und Optionen)

Die Textdateien genau dieser sieben Spiele sind im
Paket als Vorlage für den GeoWrite-Bau gekennzeichnet
(`Hilfe-Texte/LIESMICH.TXT`). Alle übrigen Spiele
erklärt die Kurzanleitung; ihre Texte bleiben nur als
Handbücher bei, keine benötigte Hilfe.

## Erhalten

Infobox „Info über <Spiel>“ mit JME-Logo und allen
Inhalten, ganzzahlige Rechnung (keine sqrt/Trig in
Neu-/Erstbild-/Spielzug-Pfaden), flackerfreies
Teilneuzeichnen, F11/ESC, Größenwache, deutsch
kommentiert.

## Bau

DE 40 `.geo` gesamt 7.389.900 Byte (Fifteen DE
145.350), EN 40 `.geo` gesamt 7.361.916 Byte (Fifteen
EN 146.102). Alle 80 enthalten „Version 0.11“, keine
Diagnose-Texte.

## Basebox-Tests (800×600, 50.000 Zyklen/ms, 4 MB)

- Fifteen DE vollständig: Kurzanleitung beim Start mit
  gesetztem Häkchen, ESC schließt, Neu erzeugt Feld,
  Menüs Spiel/Typ/Optionen als Screenshots geprüft
  (Hotkeys unterstrichen, Häkchen in Optionen),
  Benutzerdefiniert (Breite/Höhe als Textfelder,
  Anwenden/Abbrechen), Einstellungen (Häkchen „Ja“ und
  Auswahl-Liste „Plättchen bewegen/Lücke bewegen“),
  F11/ESC, Schließen.
- Alle 40 deutschen Spiele einzeln in vier Blöcken zu
  zehn (frische Sitzung je Block): öffnen,
  Kurzanleitung erscheint, ESC, Neu erzeugt Feld, F1
  (Kurzanleitung bzw. bei den sieben Hilfe-Spielen die
  ehrliche Systemmeldung zur fehlenden Hilfedatei),
  ESC, schließen – **40/40 OK**, je drei Screenshots.
  Darunter Net, Signpost, Slant, Loopy und Solo.
- Solo DE: Spiel-Menü zeigt zusätzlich „Hilfe“;
  Benutzerdefiniert mit allen sieben Einträgen
  (2 Textfelder, 3 Häkchen, 2 Auswahl-Listen) ohne
  Überlappung langer Beschriftungen.
- Fifteen EN: „Quick Start“ beim Start mit Häkchen
  „Show on Startup“, ESC schließt.

## Ehrliche Grenzen

- Noch nicht auf Johannes' System getestet; sein
  Retest und seine Upload-Freigabe stehen aus. Nichts
  hochgeladen.
- EN nur Fifteen einzeln geprüft, übrige EN-Spiele nur
  gebaut (gleiche Oberfläche, lokalisierte Texte).
- Echte 640×480-Auflösung hier nicht prüfbar (Basebox
  skaliert das 800×600-Bild); Kurzanleitung
  (ca. 470×330) und Dialoge passen geometrisch in
  640×480, Text rollt.
- Bei den sieben Hilfe-Spielen öffnet F1/Hilfe bis zum
  GeoWrite-Bau ein leeres Hilfefenster mit der
  Systemmeldung HP-01; das ist ehrlich, aber noch
  keine Hilfe.
- Aus 0.10 bekannt: Nach etwa 7–10 Spielen in einer
  4-MB-Sitzung kann die Infobox unter Speicherdruck mit
  KR-09 aussteigen; frischer Start fehlerfrei. Deshalb
  Blöcke zu zehn mit frischer Sitzung.
