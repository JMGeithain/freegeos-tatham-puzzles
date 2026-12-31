Simon Tathams Rätselsammlung für PC/GEOS
Version 0.14.5

Neu in 0.14.5: Weniger Speicherverbrauch je Spiel
(KR-16 beim vierten Spiel gleichzeitig behoben);
kleinerer Stapel und Puffer, Zugverlauf haelt 24
volle Zustaende.

Neu in 0.14.4: Hilfe-Kontext der Neu/Öffnen-Box
(dbDCBig) und alle weiteren Dialog-Kontexte der
Dokumentsteuerung in den sieben Hilfen ergänzt
(HP-02 bei Unequal behoben, Johannes 30.12.2026).

Neu in 0.14.3: Echte PC/GEOS-Hilfe für Solo, Bridges,
Black Box, Mines, Undead, Unequal und Loopy (F1,
Fragezeichen-Knopf, Spiel > Hilfe). Installation: nur
eine Sprache, Deutsch/WORLD/PUZZLES nach WORLD\PUZZLES
und Deutsch/USERDATA/HELP nach USERDATA\HELP; alte
Hilfedateien mit denselben Langnamen vorher löschen.
Info-Fenster wie Skat, ohne Scrollbalken-Textfeld.

Neu in 0.14.2: KR-16 beim Speichern eines großen, gelösten
Net-Feldes behoben. Der Zugverlauf hält nur noch die
letzten 64 Spielzustände voll im Speicher; ältere werden
bei Rückgängig/Wiederholen aus der Zugliste rekonstruiert.
Speicherdateien bleiben gültig. Testpaket, nichts
hochgeladen.

Neu in 0.14.1: Die Infobox aller 40 Spiele sagt zusätzlich
„Programmiert mit Hilfe von KI (Muse, ChatGPT und
Claude)“. Credit für Simon Tatham/Daniel Nesbitt und
MIT-Lizenz unverändert; keine Funktionsänderung zu 0.14.

Originalrätsel von Simon Tatham und Mitwirkenden (MIT-Lizenz).
PC/GEOS-Fassung 0.3 von Daniel Nesbitt; Version 0.4 brachte Vollbild
(F11), Schutz vor Abstürzen bei zu großen Rätseln, Systemschriften
auf dem Spielfeld und ESC in allen Dialogen. Version 0.5 härtet den
Neu-/Erzeugungspfad gegen die von Johannes gemeldeten Abstürze
und bringt eine Infobox mit Logo und ein breiteres
Hilfefenster. Version 0.6 erklärte die Code-Ressourcen für
fest (fixed); diese Annahme ist widerlegt, Version 0.7 macht sie
wieder beweglich wie in Daniel Nesbitts Original 0.3. Johannes'
Diagnose-Fifteen (0.7) fror bei ihm bei „Diag 5: erstes
Zeichnen“ mit weißer Spielfläche ein. Alle zehn bei ihm
fehlerhaften Spiele zeichnen beim ersten Bild Polygone
und/oder Kreise, alle vier laufenden nur Rechtecke, Linien
und Text. Version 0.8 rasterisiert Polygone und Kreise
deshalb selbst (Füllung als Rechteck-Streifen, Umriss als
Linien) und benutzt die Polygon-/Ellipsen-Aufrufe des
Grafiksystems nicht mehr. Die 0.8 scheiterte bei Johannes
ebenfalls; die Diagnose-Fifteen 3 stürzte mit KR-09 bei
„Diag 5b1: vor Farben“ ab, also im Farben-Pfad mit
sqrt (double). Neun der zehn fehlerhaften Spiele führen
beim „Neu“ oder Erstbild sqrt/Trigonometrie aus, keines
der vier laufenden. Version 0.9 rechnet den Farben-Pfad
deshalb ganzzahlig und ersetzt die sqrt-/Trig-Aufrufe im
„Neu“- und Erstbild-Ablauf (Galaxies, Cube, Untangle,
Net, Standardgitter) durch ganzzahlige Rechnung und
Tabellen; außerdem ist „library math“ jetzt ausdrücklich
deklariert. Fifteen 0.9 stürzt bei Johannes bei „Neu“
erstmals nicht mehr ab; dafür zeigte das Info-Fenster bei
ihm nur Titel, Version und Logo und fror danach ein.
Version 0.10 baut die Infobox in der bewährten Bauart
seiner anderen Programme neu (Textobjekt mit Rollbalken
statt langer Glyph-Zeilen, OK mit ESC-Kürzel und
Tastatur-Suchpfad) und nennt sie „Info über <Spiel>“.
Net 0.9 läuft bei Johannes sogar gelöst; Typ > Vorgaben
ist jetzt ein echtes Untermenü, die blauen Ein-Zeilen-
Listen in Einstellungen/Benutzerdefiniert sind behoben,
der Bildaufbau flackert nicht mehr durch mehrfaches
Neuzeichnen. Signpost 0.9 fror beim Erstbild ein (Pfeile
mit sin/cos in double); 0.10 ersetzt diese und alle
übrigen erreichbaren sqrt/Trig-Stellen aller 40 Spiele
ganzzahlig. Die Hilfe-Texte aller Spiele liegen als
Textdateien (CP850, CR+LF) im Ordner Hilfe-Texte und
als hilfe-texte.zip für den eigenen GeoWrite-Hilfe-Bau.
Johannes hat 0.10 auf seinem System bestätigt („Alles
funktioniert prima 1 bis 5.“). Version 0.11 baut die
Menüs aller Spiele PC/GEOS-like wie bei Snake und Vier
im SDK um: Spiel-Menü mit Kurzanleitung und Info über
<Spiel>, Optionen mit echten Knöpfen und Häkchen,
Typ > Vorgaben als echtes Untermenü, Einstellungen und
Benutzerdefiniert mit allen Einträgen gleichzeitig als
echte Zeilen (Textfeld, Häkchen-Knopf, Auswahl-Liste).
Der abschaltbare Startbildschirm „Kurzanleitung“ ersetzt
die Hilfe; kein Hilfe-Menü, kein Fragezeichen-Knopf. Nur
Solo, Bridges, Black Box, Mines, Undead, Unequal und
Loopy bekommen zusätzlich „Hilfe“ im Spiel-Menü für die
von Johannes in GeoWrite zu bauende Hilfedatei; ihre
Textdateien liegen als Vorlage im Paket. Version 0.12
entfernt die Neu/Öffnen-Box beim Start aus allen
Spielen außer den sieben mit vorgesehener GeoWrite-
Hilfe: Die Box (der „big dialog“ der Dokumentsteuerung)
zeigte ein Fragezeichen, weil sie die Hilfe-Datei der
Anwendung übernimmt; dadurch hätte jedes Spiel eine
Hilfedatei gebraucht. Die anderen 33 Spiele starten
jetzt direkt mit einem neuen Rätsel, ohne Dialog und
ohne Fragezeichen; Öffnen und Speichern bleibt im
Spiel-Menü. Johannes hat bestätigt, dass die anderen
33 Spiele wie gewünscht ohne Neu/Öffnen-Fenster
starten; bei den sieben Hilfe-Spielen fehlte aber der
Hilfeknopf oben rechts im Hauptfenster, und die
Infobox enthielt zu viele unnötige Infos. Version 0.13
gibt Solo, Bridges, Black Box, Mines, Undead, Unequal
und Loopy den echten Hilfeknopf der Oberfläche oben
rechts (öffnet dieselbe Hilfe wie Spiel > Hilfe und
F1) und entschlackt die Infobox auf Spielname,
Version, Logo, Simon Tatham, Daniel Nesbitt und
MIT-Lizenz. Solo klappte bei Johannes unter Punkt 1
(Box, Neu, Hilfeknopf); beim Start mehrerer Spiele
gleichzeitig kam aber KR-16 „Hauptspeicher (unterhalb
640 K) ist voll“. Ursache: In den Baudaten stand
„heapspace 16000“ ohne k; der Kernel liest die Zahl
als Paragraphen, also meldete jedes Spiel 250 K
Heap-Bedarf, obwohl es wirklich nur etwa 45 bis
72 KB braucht. Version 0.14 meldet ehrliche 64k
(Loopy, Mines und Pearl 96k), senkt den Stapel auf
das gemessene Maß und gibt den Text von
Kurzanleitung und Infobox beim Schließen frei.
Einzelheiten in CHANGELOG.md.

INSTALLATION (genau so)

1. PC/GEOS beenden, bevor vorhandene Programmdateien ersetzt werden.
2. Nur eine Sprache installieren: entweder Deutsch oder English.
   Beide Fassungen haben dieselben Kennungen und Spielstände;
   ein Sprachwechsel ist ohne Umwandlung möglich.
3. Aus dem Paket den Ordner Deutsch/WORLD/PUZZLES (oder
   English/WORLD/PUZZLES) in den WORLD-Ordner der GEOS-Installation
   kopieren, sodass die 40 .GEO-Dateien danach in
   WORLD\PUZZLES liegen, zum Beispiel WORLD\PUZZLES\GALAXIES.GEO.
   Eine vorhandene Installation (0.3 bis 0.9) im selben Ordner
   wird dabei vollständig ersetzt; alte und neue Dateien
   nicht mischen, nur eine Sprache in WORLD\PUZZLES.
4. PC/GEOS starten, World und dann Puzzles öffnen und ein Spiel
   mit Doppelklick starten. Mit Neu ein Rätsel beginnen oder mit
   Öffnen einen Spielstand laden.
5. Falls noch alte Symbole angezeigt werden: Ordner schließen und
   erneut öffnen oder GEOS neu starten.

Die .GEO-Dateien sind native PC/GEOS-Programme und werden nur
innerhalb von GEOS gestartet, nicht am DOS-Prompt. Python, Java
oder GTK sind nicht nötig. Die eigene GEOS.INI nicht durch
Testdateien ersetzen.

BEDIENUNG

Datei: Neu, Öffnen, Speichern, Neustart, Spiel-ID,
Zufallsstartwert, Info über das Spiel, Beenden.
Bearbeiten: Rückgängig, Wiederholen, Lösen.
Typ: Vorgaben, Benutzerdefiniert, Einstellungen.
Ansicht: Vollbild ein/aus.
Hilfe: Spielanleitung (F1).

F11: Vollbild ein/aus (maximiertes Fenster, Spielfeld wächst mit)
ESC: Vollbild verlassen; in Dialogen den Dialog schließen
F1: Spielanleitung
F3: Beenden (mit Speicherabfrage, wenn nötig)
Strg+N: Neues Spiel
Strg+O: Spielstand öffnen
Strg+S: Speichern
Strg+Umschalt+S: Speichern unter
Strg+Z / Strg+Y: Rückgängig / Wiederholen
Strg+Q: Beenden

Das Fenster kann frei vergrößert und maximiert werden; das
Spielfeld passt sich unter Beibehaltung seiner Proportionen an.
Die ausführlichen Regeln aller 40 Spiele stehen unter Hilfe und
im Ordner Handbuecher/Deutsch (englische Fassung:
Handbuecher/English).

ZU GROSSE RÄTSEL (ABSTURZSCHUTZ)

Sehr große benutzerdefinierte Felder oder Spiel-IDs lehnt 0.4 mit
einer Meldung ab, statt sich wie 0.3 zu beenden und ungespeicherte
Züge zu verlieren. Alle Vorgaben bleiben spielbar. Große Vorgaben
brauchen trotzdem viel Speicher und Zeit; bei Speichermangel
kleinere Vorgabe wählen und andere Programme schließen.

TESTSCHRITTE FÜR JOHANNES (0.14, begrenzt)

Vorher: 0.13 in WORLD\PUZZLES vollständig durch 0.14
ersetzen (nur eine Sprache), PC/GEOS neu starten.

1. Mehrere Spiele nacheinander starten und offen
   lassen, wie auf dem Screenshot: Bridges, Black Box
   und Mines, dazu GeoWecker daneben. Kein KR-16 darf
   kommen. Stopp-Punkt: Kommt KR-16 doch, bitte
   Screenshot mit der Zahl der offenen Programme
   melden und hier stoppen.
2. Fifteen und Net dazu öffnen, je ein Zug.
3. Solo: Box, „Neu“, Hilfeknopf oben rechts;
   Info über Fifteen zeigt Version 0.14, ESC.

QUELLCODE UND LIZENZ

Der Quellcode liegt im Repository (Source mit Original-Engines,
PC/GEOS-Oberfläche, Textkatalogen, Symbolen und Bauskripten;
Bauanleitung in Source/docs/BUILD.txt). Die Spiele stehen unter
der MIT-Lizenz (LICENSE). PC/GEOS, SDK und Open Watcom sind
eigenständige Produkte und nicht Teil dieses Pakets.
