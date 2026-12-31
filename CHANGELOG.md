# Änderungen / Changelog

## 0.14.5 (31. Dezember 2026)

- KR-16 beim vierten Spiel gleichzeitig (Johannes:
  Solo, Bridges, Black Box und Mines offen, dann
  „Hauptspeicher (unterhalb 640 K) ist voll“).
  Speicherverbrauch je Spiel gesenkt: Stapel 12000
  statt 16000 Byte (Filling/Range weiter 20000),
  kein dauerhafter 4-KB-editBuffer mehr in der
  DGROUP (wird nur bei Benutzung angefordert),
  Preset-Arrays kleiner, Arenen 1024 statt 2048
  Byte, Zugverlauf hält 24 statt 64 volle
  Zustände (ältere per Wiedergabe rekonstruiert,
  Rückgängig weiter bis zum Anfang). Uninitialisierte
  DGROUP je Spiel von 22214 auf 13540 Byte.
  Heapspace-Anmeldung bleibt 64k/96k (48k/72k
  endete in Basebox mit KR-05). Hilfe-Kontexte
  (dbDCBig u. a.), Info wie Skat, KI-Zeile und
  Credits Simon Tatham/Daniel Nesbitt unverändert.
  Nichts hochgeladen, Testpaket.

## 0.14.4 (30. Dezember 2026)

- HP-02 behoben (Johannes: Unequal, Hilfe-Fehler
  „Konnte den Abschnitt dbDCBig in der Hilfe-Datei
  Unequal nicht finden“, alles andere ging). Die
  Neu/Öffnen-Box fordert den Kontext dbDCBig an,
  nicht TOC. Alle Dialog-Kontexte der
  Dokumentsteuerung (dbDCBig, dbDCNew, dbDCOpen,
  dbDCSaveAs, dbDCTemp, dbDCSaveAT, dbDCCopy,
  dbDCMove, dbDCRen, dbDCNote, dbDCType,
  dbDCSetPass, dbDCGetPass; Systemquelle
  cmainUIDocumentControl.ui) in allen sieben
  Hilfen DE+EN ergänzt, Quellen geändert und .000
  neu erzeugt. Info-Fenster wie Skat und
  KR-16-Korrektur aus 0.14.2/0.14.3 enthalten.
  Nichts hochgeladen, Testpaket.

## 0.14.3 (30. Dezember 2026)

- Echte PC/GEOS-Hilfedateien für die sieben Spiele mit
  Hilfe-Fragezeichen-Knopf (Solo, Bridges, Black Box,
  Mines, Undead, Unequal, Loopy), Deutsch und Englisch,
  nach USERDATA\HELP. F1, ?-Knopf, Neu/Öffnen-Box und
  Spiel > Hilfe öffnen die Themenliste mit blauen
  Grafik-Dreiecken; kein HP-01 mehr. Nur eine Sprache
  installieren, alte gleichnamige Hilfen vorher löschen.
- Info-Fenster aller 40 Spiele wie Skat (Johannes:
  "nicht mit diesen Scrollbalken am Rand"): zentrierte
  Textzeilen statt Textfeld mit Rollbalken, Spielname,
  Version, JME-Logo, Sammlung, Simon Tatham, Daniel
  Nesbitt, MIT-Lizenz, KI-Zeile, OK/ESC schließen nur
  die Info. Logo-GString mit GSEndString() geschlossen.
- KR-16-Korrektur aus 0.14.2 enthalten. Nichts
  hochgeladen, Testpaket.

## 0.14.2 (30. Dezember 2026)

- KR-16 beim Speichern behoben (Johannes: großes Net-Feld
  gelöst, Speichern-Dialog, „Hauptspeicher ist voll“).
  Der Zugverlauf hält jetzt nur noch die letzten 64
  Spielzustände voll im Speicher; ältere Zustände werden
  bei Rückgängig/Wiederholen aus der Zugliste
  rekonstruiert, wie beim Laden. Speicherdateien bleiben
  gültig. Arenen kleiner (2048 statt 8192 Byte).
- KI-Zeile und Credits (Simon Tatham, Daniel Nesbitt)
  wie 0.14.1. Nichts hochgeladen, Testpaket.

## 0.14.1 (28. Dezember 2026)

- Infobox aller 40 Spiele: zusätzlich „Programmiert mit
  Hilfe von KI (Muse, ChatGPT und Claude)“ (englisch
  „Programmed with the help of AI (Muse, ChatGPT and
  Claude)“), eine gemeinsame Quelle in `tools/build.pl`.
  Credit für Simon Tatham/Daniel Nesbitt und MIT-Lizenz
  unverändert, Infobox bleibt entschlackt.
  Keine Funktionsänderung gegenüber 0.14.

## 0.14 (22. Dezember 2026)

Johannes meldete zu 0.13 KR-16 „Hauptspeicher
unterhalb 640 K ist voll“, wenn er mehrere Spiele
gleichzeitig startet (Bridges, Black Box, Mines und
GeoWecker). Danke für die genaue Meldung mit
Screenshot; sie hat die Ursache gefunden!

Ursache: Die Spiele meldeten je 250 K Speicher an,
obwohl sie wirklich nur etwa 45–72 KB brauchen. Im
Bauskript stand `heapspace 16000` ohne k; der Kernel
liest die Zahl ohne k als Paragraphen
(16000 × 16 Byte = 250 K). Drei Spiele melden damit
schon 750 K an und sprengen die 640-K-Grenze, egal
wie viel RAM eingebaut ist. Der Wert stammte aus
Daniel Nesbitts 0.3.

0.14 ändert:

- Speicheranmeldung `heapspace 64k` für alle Spiele,
  `heapspace 96k` für Loopy, Mines und Pearl (ihre
  festen Tabellen belegen allein rund 17 KB).
- Stapel von 24000 auf 16000 Byte, bei Filling und
  Range (tiefste Rekursion) 20000 Byte. 24000 war
  eine unbewiesene Härtung aus 0.5; gemessen braucht
  die tiefste Rekursion etwa 10–13 KB (Range).
- Kurzanleitung und Infobox leeren ihre Textkopie
  beim Schließen, statt rund 2,6 KB je Spiel resident
  zu behalten.
- Bewusst nicht geändert: Der 4-KB-Arbeitspuffer
  (editBuffer) und die Arena-Mindestgröße bleiben,
  weil sie in Speicher-, Einstellungs- und
  Engine-Pfade eingreifen und der Hauptfehler oben
  um ein Vielfaches größer war; erst soll der
  Mehrfachstart mit dieser einen Änderung geprüft
  werden.
- Erhalten: Hilfeknopf nur bei Solo, Bridges, Black
  Box, Mines, Undead, Unequal und Loopy, schlanke
  Infobox „Info über <Spiel>“ mit JME-Logo, Menüs wie
  Snake/Vier, abschaltbare Kurzanleitung,
  ganzzahlige Rechnung, flackerfreies
  Teilneuzeichnen, F11/ESC, Größenwache, 33 Spiele
  ohne Neu/Öffnen-Box. Geänderter Code deutsch
  kommentiert. Version 0.14 durchgängig DE+EN.
  Nichts hochgeladen; Johannes' Retest und
  Upload-Freigabe stehen aus.

## 0.13 (22. Dezember 2026)

Johannes' Rückmeldung zu 0.12 wörtlich: „Bei Solo fehlt
der Hilfeknopf im Hauptspielfeld oben rechts. bei
Bridges und Black Box und bei Mines und Undead und
Unequal bei Loopy auch. Die anderen starten wie
gewünscht ohne neu/öffen-fenster. In dem Info über sind
zu viele Infos, die dort unnötig sind und noch entfernt
werden können.“ Danke für die Bestätigung der 33 Spiele
ohne Neu/Öffnen-Fenster und für den genauen Hinweis!

0.13 ändert:

- Hilfeknopf oben rechts im Hauptfenster für genau die
  sieben Spiele mit vorgesehener GeoWrite-Hilfe (Solo,
  Bridges, Black Box, Mines, Undead, Unequal, Loopy).
  Es ist der echte Hilfe-Knopf der Oberfläche
  (Fragezeichen); er öffnet dieselbe Hilfedatei wie
  Spiel > Hilfe und F1, bis zum GeoWrite-Bau mit der
  ehrlichen Systemmeldung HP-01. Technisch entfernt
  das Bauskript bei diesen sieben den
  HINT_PRIMARY_NO_HELP_BUTTON, der den Knopf bisher
  unterdrückt hat. Bei den anderen 33 Spielen bleibt
  alles wie in 0.12: kein Hilfeknopf, kein Hilfe-Menü,
  kein Neu/Öffnen-Fenster, die Kurzanleitung ersetzt
  die Hilfe.
- Infobox „Info über <Spiel>“ entschlackt: Bleibt nur
  Spielname, Version, JME-Logo, Simon Tathams
  Portable Puzzle Collection, Originalrätsel von
  Simon Tatham und Mitwirkenden, PC/GEOS-Fassung von
  Daniel Nesbitt und die MIT-Lizenz kurz. Entfernt:
  URL, Originalversionsnummer, Vollbild- und
  Größenwache-Hinweise und der Kurzanleitungstext.
  ESC und OK schließen, kein Einfrieren.
- Erhalten: Menüs wie Snake/Vier, abschaltbare
  Kurzanleitung, ganzzahlige Rechnung, flackerfreies
  Teilneuzeichnen, F11/ESC, Größenwache. Geänderter
  Code deutsch kommentiert. Version 0.13
  durchgängig DE+EN. Nichts hochgeladen; Johannes'
  Retest und Upload-Freigabe stehen aus.

## 0.12 (22. Dezember 2026)

Johannes' Rückmeldung zu 0.11 wörtlich: „Bei Solo ist
nur in der neu /Öfnnen-Box am Anfang mal ein
Fragezeichen da. Und dadurch bräuchten alle Spiele eine
Hilfe. Das ist nicht nötig. diese Boxen könnten aus
allen Programmen entfernt werden. Die sieben oben
genannten Programme könnten ja die Neu/Öffen-Box
behalten, wenn sie eine echte Hilfe bekommen sollen. Die
Apps selber haben noch kein vorbereitetes Hilfe
Fragezeichen oben rechts im Programm.“ Danke für den
genauen Hinweis!

Herkunft der Box: Es ist der „big dialog“ der
Dokumentsteuerung der Oberfläche. Beim Leerstart (kein
Dokument offen) zeigt sie ihn mit Neu/Öffnen, solange
die GEOS.INI das nicht abschaltet (docControlOptions,
DCO_BYPASS_BIG_DIALOG - eine Einstellung der ganzen
Oberfläche, nicht je Programm). Die Box übernimmt die
Hilfe-Datei der Anwendung (ATTR_GEN_HELP_FILE) und
zeigt deshalb ein Fragezeichen, das diese Hilfedatei
öffnen würde.

0.12 ändert:

- Die Neu/Öffnen-Box erscheint nur noch bei den sieben
  Spielen mit vorgesehener GeoWrite-Hilfe (Solo,
  Bridges, Black Box, Mines, Undead, Unequal, Loopy).
  Alle anderen 33 Spiele starten direkt mit einem neuen
  Rätsel, ohne Dialog und ohne Fragezeichen; Öffnen und
  Speichern bleibt über das Spiel-Menü. Technisch fängt
  eine eigene Dokumentsteuerungs-Klasse die
  Anzeige-Nachricht der Box ab und erzeugt stattdessen
  ein neues Rätsel (mit Schutz gegen Schleifen und
  gegen Erzeugen beim Beenden).
- Die Hilfe-Datei ist nur noch bei den sieben Spielen
  eingetragen. Kein Spiel hat ein Hilfe-Fragezeichen oben
  rechts im Programmfenster; die Kurzanleitung bleibt
  der Hilfe-Ersatz, „Hilfe“ steht nur bei den sieben
  im Spiel-Menü.
- Erhalten: Menüs wie 0.11, Kurzanleitung abschaltbar,
  Infobox „Info über <Spiel>“ mit JME-Logo und allen
  Inhalten, ganzzahlige Rechnung, flackerfreies
  Teilneuzeichnen, F11/ESC, Größenwache.

Noch nicht von Johannes getestet, nichts hochgeladen.
Einzelheiten und Testgrenzen in TESTBERICHT-0.12.md.

## 0.11 (22. Dezember 2026)

Johannes hat 0.10 auf seinem System bestätigt: „Alles
funktioniert prima 1 bis 5.“ (Screenshot Slant mit
Vorgaben-Untermenü, Spiel 33). Danke dafür! Neuer Wunsch
wörtlich: „Allerdings solche Menüs wie Typ - Vorgaben -
Benutzerdefiniert und Einstellungen sind nicht
PC/GEOS-like. Es müsste in allen Puzzle-Spielen umgebaut
werden. Baue es am besten auf, wie bei "Snake" oder "Vier"
im SDK. Dort hat man auch statt der Hilfe einen
Startbildschirm, den man abschalten kann, als
"Kurzanleitung", die dann auch im Spiel-Menü wieder
auftaucht. Und die Menüs dort sind GEOS-like wie in
Optionen in Vier dort Klänge diese Knöpfe....“ Und als
Präzisierung: „wenn die "Kurzanleitung" kommt, ersetzt das
ja eine mögliche Hilfe. So dass es keine weiteren texte
für Hilfe braucht. Es sind ja keine Hilfe Fragezeichen
Knöpfe oben rechts da. Nur dort, wo es größere
Erklärungen braucht müsste eine Hilfe vorgesehen werden,
die dann in GeoWrite von mir noch gebaut werden müsste.“

Vorbilder im SDK: Snake (Appl/Breadbox/snake) und Vier
(Four in a Row, Appl/Breadbox/EntPak/Row4). Beide haben
kein Hilfe-Menü und keinen Fragezeichen-Knopf
(HINT_PRIMARY_NO_HELP_BUTTON), ein Spiel-Menü als
Datei-Menü der Oberfläche, ein Optionen-Menü mit echten
Auswahlgruppen (Klänge/Geschwindigkeit/Level als
Radioknöpfe in Untermenüs) und Vier zusätzlich den
abschaltbaren Startbildschirm „Quick Tips“ mit Häkchen
„Show this Dialog box when Four in a Row starts“,
gespeichert in der INI (showTips) und im Spiel-Menü
wieder aufrufbar.

0.11 baut alle 40 Spiele DE+EN so um:

- Menüs wie Snake/Vier: Spiel (Neu/Öffnen/Speichern,
  Neu starten, Spiel-ID, Zufallsstartwert, Kurzanleitung,
  Info über <Spiel>, Beenden), Bearbeiten (Rückgängig,
  Wiederholen, Lösen), Typ (Vorgaben als echtes Untermenü
  mit Rollbalken und Häkchen, Benutzerdefiniert),
  Optionen (Einstellungen, Vollbild ein/aus (F11),
  Häkchen „Kurzanleitung beim Start anzeigen“). Kein
  Hilfe-Menü, kein Fragezeichen-Knopf. Hotkeys
  unterstrichen, echte Umlaute, „...“ hängt die
  Oberfläche selbst an.
- Startbildschirm „Kurzanleitung“ je Spiel wie „Quick
  Tips“ in Vier: erscheint beim Start, Häkchen „Beim Start
  anzeigen“ schaltet ihn ab (INI-Schlüssel showTips je
  Spiel, sofort gespeichert), im Spiel-Menü und mit F1
  wieder aufrufbar, ESC oder OK schließt. Inhalt erklärt
  Ziel, Bedienung und wichtigste Regeln (aus der
  Spielanleitung, ohne Parameter-Abschnitt), Berkeley 12
  als Systemschrift, echter Rollbalken.
- Einstellungen und Benutzerdefiniert als echte
  PC/GEOS-Dialoge: Alle Einträge stehen gleichzeitig als
  Zeilen im Dialog - Beschriftung links, daneben Textfeld
  für Zahlen, Häkchen-Knopf für Ja/Nein und
  Auswahl-Liste für Auswahlwerte, wie die Klang-Knöpfe in
  Vier. Anwenden/Abbrechen als echte Knöpfe
  nebeneinander, ESC bricht ab. Keine Einstellungs-Liste
  mehr, in der man erst einen Eintrag anwählen muss, und
  keine blauen Ein-Zeilen-Listen.
- Die Kurzanleitung ersetzt die eingebaute Hilfe als
  Regelfall. Nur sieben Spiele mit größeren Erklärungen
  bekommen zusätzlich den Menüpunkt „Hilfe“ im
  Spiel-Menü, der die von Johannes in GeoWrite gebaute
  Hilfedatei öffnen wird (USERDATA\HELP); solange sie
  fehlt, meldet das System das ehrlich statt Fake-Hilfe.
  Maßstab Länge und Komplexität der Anleitung: Solo
  (Sudoku-Varianten, längste Anleitung), Bridges
  (Insel-/Brückenregeln), Black Box (Strahlengang),
  Mines (viele Optionen), Undead und Unequal
  (Sudoku-artig mit Zusatzregeln) und Loopy (viele
  Gittertypen und Optionen). Die Textdateien genau dieser
  sieben Spiele liegen im Paket als Vorlage für seinen
  GeoWrite-Bau; die übrigen Hilfe-Texte bleiben nur als
  Handbücher bei und sind keine benötigte Hilfe.
- Erhalten: Infobox „Info über <Spiel>“ mit JME-Logo und
  allen Inhalten, ganzzahlige Rechnung (keine sqrt/Trig
  in Neu-/Erstbild-/Spielzug-Pfaden), flackerfreies
  Teilneuzeichnen, F11/ESC, Größenwache.

Noch nicht von Johannes getestet, nichts hochgeladen.
Einzelheiten und Testgrenzen in TESTBERICHT-0.11.md.

## 0.10 (20. Dezember 2026)

Durchbruch und neuer Fehler bei Johannes: Fifteen 0.9
stürzt bei „Neu“ auf seinem System erstmals nicht mehr ab
(„Ungespeichertes Spiel 31“, Status „Züge: 0“) – die
ganzzahlige Rechnung statt sqrt/Trig in 0.9 war also der
richtige Weg. Aber das Info-Fenster zeigte bei ihm nur
„Über / Fifteen / Version 0.9“ und das JME-Logo, darunter
eine große leere graue Fläche, und danach fror alles ein.
In Basebox war dieselbe Infobox vollständig; der Fehler
tritt nur in seiner Umgebung (GLOBALPC, seine Oberfläche)
auf. Johannes wörtlich: „Das Info-Fenster hat nichts von
den anderen Inhalten übernommen. Aber es friert dann alles
ein. Und es heisst noch "Über... " Es sollte "Info über
Ffiteen" heissen.“

Die alte Infobox (0.5) wich in mehreren Punkten von den
funktionierenden Infoboxen seiner anderen Programme
(GeoLemminge, Ti84, GTSFree) ab: Dialogtyp
GIT_NOTIFICATION, sieben lange Glyph-Zeilen (bis 57
Zeichen; die Dialogbreite kam aus der längsten Zeile),
kein Tastatur-Suchpfad und kein ESC-Kürzel am OK-Knopf,
kein NOT_USER_INITIATABLE am Dialog selbst. Bleibt die
Geometrie oder das Zeichnen der langen Zeilen in seiner
Oberfläche hängen, steht ein modaler Dialog ohne
erreichbares OK und ohne ESC-Weg – das wirkt wie ein
Einfrieren des ganzen Systems. Welche dieser Abweichungen
genau die Ursache ist, ist nicht bewiesen; 0.10 beseitigt
sie alle:

- Infobox in der bewährten Bauart seiner anderen
  Programme: modal, NOT_USER_INITIATABLE, OK mit
  Tastatur-Suchpfad, ESC-Kürzel und Standardaktion.
- Der Infotext steht jetzt in einem echten Textobjekt
  wie im Hilfefenster (Berkeley 12 als Systemschrift,
  echter Rollbalken der Oberfläche, feste Anfangsbreite
  400 statt Breite aus der längsten Zeile), mit allen
  bisherigen Inhalten: Spielname, Version, Sammlung und
  URL, Original von Simon Tatham und Mitwirkenden,
  PC/GEOS 0.3 von Daniel Nesbitt, native PC/GEOS-Ausgabe,
  Originalversion, Vollbild (F11) und Größenwache,
  MIT-Lizenz, Kurzanleitung, ESC/OK. JME-Logo bleibt.
  Höhe auch auf 640 x 480 vollständig sichtbar, Rest
  über den Rollbalken.
- Dialogtitel und Menüpunkt heißen deutsch „Info über
  <Spiel>“ (z. B. „Info über Fifteen“), englisch „About
  <Spiel>“; keine eigenen Punkte im Namen, die Oberfläche
  hängt „...“ selbst an. Hotkey deutsch „n“ (iNfo), weil
  „I“ schon die Spiel-ID hat.
Zwei weitere Befunde von Johannes am selben Abend:
Net 0.9 funktioniert bei ihm, sogar gelöst („GELÖST!“,
maximiert). Aber Typ > Vorgaben und die Einstellungen
zeigten eine große blaue Liste, in der nur ein Eintrag
sichtbar war, und „alles wird mehrfach aufgebaut und
flackert etwas“. Signpost 0.9 fror beim Erstbild ein
(leere weiße Spielfläche, Eieruhr); Signpost gehörte
nicht zu den ursprünglichen zehn Spielen.

0.10 nimmt das alles auf:

- Typ > Vorgaben ist jetzt ein echtes PC/GEOS-Untermenü
  mit der Vorgabenliste (echte Liste der Oberfläche mit
  Rollbalken, aktuelle Vorgabe markiert, Hotkey „V“ /
  englisch „P“). Alle Vorgaben aller 40 Spiele passen
  hinein (meiste: Loopy 45, Liste zeigt 16 Zeilen und
  rollt; Fifteen hat 1). „Benutzerdefiniert“ und
  „Einstellungen“ bleiben Dialoge.
- Ursache der blauen Ein-Zeilen-Listen: Die Listenhöhe
  war in Pixeln mit Zeilenzahl 0 angegeben, die Liste
  fiel auf eine sichtbare Zeile zusammen. Einstellungen,
  Benutzerdefiniert und Spiel-ID haben jetzt echte
  Listen mit sichtbaren Zeilen, Beschriftungen
  (Einstellung/Wert) und Anwenden/Abbrechen als echte
  Knöpfe nebeneinander, ESC bricht ab.
- Flackerfreier Bildaufbau: Die Ansicht wird nicht mehr
  erst gelöscht und dann neu aufgebaut. Expose zeichnet
  nur die beschädigte Region, die Ränder um das
  zentrierte Feld werden gezielt gefüllt, Einpassen bei
  unveränderter Fenstergröße übersprungen. Ein
  HugeBitmap-Puffer wurde versucht, blieb in Basebox
  aber weiß (Inhalt nachweislich im Puffer, Blit
  unsichtbar) und wurde deshalb verworfen statt
  unbewiesen ausgeliefert.
- Signpost: Jeder Pfeil wurde mit sin/cos in double
  gezeichnet, der Stern ebenso, die Zieh-Anzeige mit
  atan – genau der Pfad, der bei Johannes einfriert.
  Pfeile, Stern und Zieh-Anzeige rechnen jetzt
  ganzzahlig (Sinus-Tabelle, normierter Richtungsvektor).
- Vollständiges Float-Inventar aller 40 Spiele: Jede
  verbliebene sqrt/sin/cos/atan/acos/pow-Stelle, die bei
  „Neu“, Erstbild oder normalem Zug erreichbar ist, ist
  ersetzt (Tracks-Kurven, Loopy-Linien, Mines-Fase und
  -Rand, Map-Abstand, Cube Roll-Animation/Klick/acos,
  Inertia Klick/Animation, Twiddle Drehung/Animation,
  Grid Klickabstand und Incentre, Penrose-Erzeugung,
  dazu Druckpfade). Auch floor/ceil/round/fabs laufen
  nicht mehr über die Mathe-Library (Guess-Erstbild,
  Rect/Galaxies-Klick, Mines-round, Grid/Penrose;
  geos/compat.c). Zentrale Ganzzahl-Helfer in misc.c.
  Übrig bleiben einfache float-Multiplikationen und
  -Divisionen, die bei Johannes nachweislich laufen
  (Filling/Flip), und double-Arithmetik in
  Grid-Incentre/Penrose ohne Mathe-Library-Aufrufe.
- Hilfe-Texte für Johannes' eigenen GeoWrite-Hilfe-Bau:
  je Spiel eine Textdatei Deutsch und Englisch
  (40 + 40, CP850, CR+LF, 8.3-Namen, vollständiger Text
  wie im Programm mit Überschriften) im Ordner
  Hilfe-Texte des Pakets und zusätzlich als eigenes
  hilfe-texte.zip. Die eingebaute Hilfe bleibt vorerst.

- Version 0.10 durchgängig. Nichts hochgeladen; Johannes'
  Retest entscheidet, Fifteen-Info zuerst.

## 0.9 (20. Dezember 2026)

Vielen Dank an Johannes für die Diagnose-Läufe mit der
Diagnose-Fifteen 2 und 3: Die 0.8 scheiterte bei ihm
ebenfalls, Diagnose 2 stürzte mit KR-07 zwischen
„Diag 5b: Kachel 54, Feld 270x270“ und dem ersten Polygon
ab, Diagnose 3 mit KR-09 bei „Diag 5b1: vor Farben“.
Damit sitzt der Absturz im Farben-Pfad, vor jeder
Polygon-Arbeit: sfree, midend_colours, game_colours mit
game_mkhighlight (sqrt in double), PuzzleDrawPrepareColours.

Das Float-Audit trennt fast perfekt: Neun der zehn
fehlerhaften Spiele führen beim „Neu“ oder Erstbild
sqrt/Trigonometrie aus (sechs über game_mkhighlight,
Cube cos/sin(0), Mines und Loopy über grid_find_incentre
mit sqrt/double-Matrizen, Galaxies und Untangle zusätzlich
in der Generierung), keines der vier laufenden Spiele
(Dominosa, Filling, Flip, Solo) tut das. Einfache
float-Multiplikationen und -Divisionen in game_colours
laufen bei Johannes nachweislich (Filling, Flip). Einzige
Bruchstelle ist Net: Es stürzte mitten im Spiel ab, also
beim Drehen einer Kachel (cos/sin), nicht beim Erstbild.

Technisch: Der Compiler (-fpc) erzeugt keine 8087-Befehle,
sondern Aufrufe in die watcomc-Library, die auf den
Float-Stapel der GEOS-math-Library delegiert; ob dort
Emulation oder echte FPU rechnet, entscheidet die
math-Library beim Laden (Coprozessor-Erkennung, sonst
Emulation). KR-09 (illegal handle) passt mechanisch zu
einem fehlenden FP-Stapel-Handle. Bei Ti84 lieferte
derselbe Pfad auf Johannes' System falsche Ergebnisse
(1+1 = 0), während Basebox korrekt rechnete; die Lösung
dort war eigene ganzzahlige Arithmetik.

0.9 umgeht den Pfad im „Neu“- und Erstbild-Ablauf:
- game_mkhighlight rechnet ganzzahlig in Byte-Farben
  (Abstand per ganzzahliger Wurzel, Mischung als Bruch,
  Umwandlung float/Byte über das Bitbild). Ergebnis für
  das Standardgrau 191/234/148 statt 191/234/149.
- Farbkanal-Umwandlung und Bereichsprüfung ohne
  Gleitkomma-Operationen.
- Galaxies: Wurzel ganzzahlig in Generierung und Pfeil.
- Cube: kein cos/sin bei Winkel 0, floor ganzzahlig.
- Untangle: Kreis-Punkte aus Sinus-Tabelle statt sin/cos.
- Net: Drehmatrix aus Sinus-Tabelle statt cos/sin.
- grid_find_incentre: Rechteck (Standard-Quadratgitter)
  ganzzahlig; andere Gitterformen weiter allgemein.
- „library math“ ausdrücklich in der .gp deklariert wie
  alle Referenz-Apps (bisher nur transitiv über watcomc).
Verblieben (inventarisiert, nicht im Standard-„Neu“/
Erstbild der betroffenen Spiele oder invasiv): Mines
sqrtf in der Kachel-Fase, Cube cos/sin und atan2/acos
in der Roll-Animation und bei Dreieckskörpern, andere
Gitterformen im Incentre, Druckpfade.

Ehrlich: Ursache weiter unbewiesen, in Basebox stürzt
nichts ab. Johannes' Retest entscheidet, Fifteen zuerst.
Infobox zeigt Version 0.9 (JME-Logo und Inhalt wie
bisher, „0.4-0.9“-Zeile). Nichts hochgeladen.

## 0.8 (20. Dezember 2026)

Vielen Dank an Johannes für den Diagnose-Lauf mit der
Diagnose-Fifteen aus 0.7: Bei ihm fror Fifteen bei
„Diag 5: erstes Zeichnen“ mit weißer Spielfläche ein,
ohne Fehlercode. Diese Marke steht unmittelbar vor dem
Einpassen und ersten Zeichnen; Engine und Rätsel waren
da schon fertig erzeugt.

Das Audit danach zeigte eine perfekte Trennung: Alle
zehn bei Johannes fehlerhaften Spiele (Fifteen, Bridges,
Cube, Galaxies, Mines, Loopy, Pearl, Black Box, Untangle,
Net) rufen beim allerersten Bild draw_polygon und/oder
draw_circle auf. Alle vier laufenden Spiele (Dominosa,
Filling, Flip, Solo) zeichnen beim ersten Bild nur
Rechtecke, Linien und Text; ihre Polygon- und
Kreisaufrufe kommen erst später (Animation,
Bleistift-Hervorhebung, gesetzte Dominosteine). Die
Schrift trennt nicht: Beide Gruppen nutzen University 24,
und fünf fehlerhafte Spiele zeichnen beim ersten Bild
gar keinen Text. Auch die Kachelgröße trennt nicht.

Ehrlich vorweg: Bewiesen ist die Ursache damit nicht.
In Basebox ließ sich das Einfrieren unter keiner
Bedingung nachstellen (1280×1024 ISUI 64K, Fenster
545×465, maximiert, 1/2/4 MB Speicher, Motif, 256 Farben
und TrueColor; alles lief bis „Diag 6: fertig“ durch).
Der starke Verdacht ist der Polygon-/Ellipsen-Pfad des
Grafiksystems auf Johannes' GLOBALPC (Video-Treiber/ISUI)
unter Verschiebung, Clip-Rechteck, Dither-Farbabbildung
und runden Linienenden. Ob 0.8 bei ihm läuft, entscheidet
sein Retest.

0.8 umgeht diesen Pfad vollständig:

- Polygone und Kreise werden in geos/draw.c selbst
  rasterisiert statt über die Polygon- und
  Ellipsen-Aufrufe des Grafiksystems: Die Füllung läuft
  zeilenweise (Scanline, Even-Odd-Regel wie bisher) als
  gefüllte Rechteck-Streifen, der Umriss als Linienzug
  bzw. als Liniensegmente rund um den Kreis. Rechtecke
  und Linien laufen auf Johannes' System nachweislich
  (alle laufenden Spiele zeichnen welche). Verschiebung
  und Clip bleiben im GState, Farben kommen weiter über
  dieselbe Farbtabelle. Die Treiber-Aufrufe für Polygon-
  und Ellipsen-Füllung/-Umriss kommen im Code nicht mehr
  vor (per grep und an den Symbolen von draw.obj geprüft).
- Härtung dazu: Ein Expose während eines laufenden
  Zeichenlaufs wird jetzt verworfen (derselbe Guard wie
  beim Neuzeichnen), statt die Zeichen-GState zu
  überschreiben und den Guard zu öffnen.
- Infobox zeigt Version 0.8 (JME-Logo und Inhalt wie
  bisher), Hilfe, F11/ESC und Größenwache bleiben.
- Diagnose-Fifteen 2 (einzelne deutsche fifteen.geo auf
  0.8-Basis, Infobox „Fifteen Diagnose 2“ / „Version 0.8
  Diagnose 2“) verfeinert den Abschnitt zwischen Marke 5
  und 6: 5a vor dem Einpassen, 5b danach mit
  Kachelgröße, 5c/5d vor/nach dem ersten Polygon bzw.
  Kreis, 5e vor dem ersten Text, 5f nach dem letzten
  Text, dann 6. Nur nötig, falls 0.8 bei Johannes weiter
  einfriert; gleicher Token, nur eine fifteen.geo in
  WORLD\PUZZLES.

Simon Tathams Portable Puzzle Collection, PC/GEOS-Fassung
0.3 von Daniel Nesbitt, MIT-Lizenz.

## 0.7 (20. Dezember 2026)

Vielen Dank an Johannes für die Meldung zu 0.6: Fifteen
stürzte bei ihm bei „Neu“ weiter ab, diesmal mit KR-03
(KS_TE_BOUND, ein Folgesymptom wilder Ausführung; einen
Bounds-Check gibt es im Code nicht). Damit war klar, dass
die 0.6-Hauptänderung das Problem nicht löst.

Ehrlich vorweg: Die Fixed-Annahme aus 0.6 ist widerlegt.
Die direkten Far-Aufrufe zwischen den Code-Ressourcen sind
in den .geo-Dateien als GRT_CALL-Relocationen (Info-Byte
0x24) eingetragen – bei Fifteen 471 Stück in 0.3 – und der
Kernel ersetzt sie durch ein INT-Trampolin, das die
Zielressource lädt und sperrt. Funktionszeiger laufen über
ProcCallFixedOrMovable. Beweglicher Code war also korrekt
verdrahtet, wie bei echten GEOS-Programmen (Sokoban,
PDFViewer) üblich. „Fixed“ kostete dagegen enorm Speicher:
Fixed-Summe bei Fifteen 7.248 → 111.684 Byte, 104.468 Byte
Code sofort resident und nie verwerfbar. In Basebox ließ
sich in 0.6 bei keiner Speichergröße (1–16 MB) eine zweite
Tatham-App neben einer offenen öffnen (FM-33); GeoWrite
mit beweglichem Code dagegen schon. Auch Reproduktion
unter Speicherdruck (1–16 MB, Heap-Füller, 24× „Neu“)
blieb negativ.

0.7 nimmt deshalb nur das „fixed“ zurück:

- Code-Ressourcen wieder beweglich (`code read-only
  shared`) wie in Daniel Nesbitts Original 0.3; die
  GRT_CALL-Relocationen sind wieder vorhanden, die
  Fixed-Summe wieder klein, zwei Spiele gleichzeitig
  offen gehen wieder.
- Alle übrigen 0.6-Härtungen bleiben: kein
  Doppel-Erzeugen, verspaetetes Einpassen
  (MSG_PZ_DEFERRED_FIT), kein verschachteltes Zeichnen,
  Blitter über ImSetPtrFlags, Arena-Ausrichtung,
  Status-Längenbegrenzung.
- Infobox zeigt Version 0.7 (JME-Logo und Inhalt wie
  bisher), Hilfe-Absätze, F11/ESC und Größenwache
  bleiben.

Die Ursache auf Johannes' GLOBALPC ist weiter unbewiesen;
sein Retest entscheidet. Simon Tathams Portable Puzzle
Collection, PC/GEOS-Fassung 0.3 von Daniel Nesbitt,
MIT-Lizenz.

## 0.6 (20. Dezember 2026)

Vielen Dank an Johannes für die weiteren genauen Meldungen zu 0.5:
Fifteen KR-07 und KR-06 bei „Neu“, Bridges KR-07 bei „Neu“,
Net KR-09 im Spiel und Cube eingefroren mit Grafikstreifen.
Die 0.5-Härtungen (u. a. Stapel 24000 Byte, mechanisch in der
ausgelieferten fifteen.geo nachgewiesen) haben bei ihm also nicht
geholfen.

Ehrlich vorweg: Der Leerstart („Mit Neu ein Rätsel beginnen.“)
ließ sich hier nachstellen (New/Open-Dialog bei frischem Start;
mit DCO_BYPASS_BIG_DIALOG automatisches Dokument beim Erststart
und Leerfenster nach Wiederherstellung). Ein KR-09 bei Fifteen
trat einmal nach Absturz-Wiederherstellung auf, ließ sich aber
nicht wiederholen; in frischem ENSEMBLE liefen Fifteen, Bridges,
Cube und Black Box über Dialog-„New“ und Werkzeug-„Neu“ fehlerfrei,
auch mit ISUI, normalem CPU-Kern, 4 MB und 60 Net-Klicks.
Die Ursache auf Johannes' GLOBALPC ist damit weiter nicht
bewiesen. 0.6 beseitigt deshalb die strukturellen Verdachtsstellen
im gemeinsamen Frontend, statt nur zu härten:

- Code-Ressourcen sind jetzt fest (fixed) statt beweglich:
  Direkte Far-Aufrufe zwischen den Ressourcen laufen nicht
  über die ProcCallFixedOrMovable-Brücke; beweglicher Code
  kann unter Heap-Druck bei „Neu“ verworfen werden, dann
  zeigen Segmentwerte und Rücksprungadressen ins Leere
  (KR-06/KR-07/KR-09). Stärkster Verdacht aus dem Code-Audit,
  erklärt Absturz bei trivialer Generierung (Fifteen) und
  Net-Absturz im Spiel.
- Kein doppeltes Erzeugen mehr: Bisher erzeugte INITIALIZE das
  Rätsel, speicherte es, und ATTACH zerstörte die Engine sofort
  wieder, erzeugte sie neu und lud das Rätsel aus der Datei.
  Jetzt bleibt die frisch erzeugte Engine erhalten.
- Kein Zeichnen synchron im Dokument-Attach/Detach, solange der
  New/Open-Dialog noch modal sein kann; Einpassen und
  Neuzeichnen laufen als eigene Nachricht danach.
- Kein verschachteltes Zeichnen auf demselben GState
  (Timer/Expose während eines Zeichenlaufs wird verworfen).
- Blitter versteckt den Mauszeiger über die Kernelfunktion
  ImSetPtrFlags statt per direktem Sprung in die
  Video-Treiber-Strategie (Grafikstreifen-Verdacht bei Cube).
- Arena-Blöcke sind jetzt 4-Byte-ausgerichtet; srealloc prüft
  den Blockkopf vor dem Lesen.
- Statuszeilen-Text wird längenbegrenzt übernommen.

Infobox mit JME-Logo, Hilfe-Absätze, Vollbild F11/ESC und
Größenwache bleiben wie in 0.5. Simon Tathams Portable Puzzle
Collection, PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz.

## 0.5 (19. Dezember 2026)

Vielen Dank an Johannes für die genauen Absturzmeldungen mit
Screenshots zu 0.4: Net KR-09 im Spiel, Black Box Einfrieren beim
Start, Bridges und Cube KR-07 nach „Neu“, Fifteen KR-09 bei jedem
Klick auf „Neu“ (noch nie spielbar); Dominosa lief dagegen ohne
Absturz. KR-07 ist KS_TIE_ILLEGAL_INST (illegale Instruktion),
KR-09 ist KS_ILLEGAL_HANDLE (ungültiges Handle), belegt in den
FreeGEOS-Quellen (Library/Kernel/Boot/bootStrings.asm).

Ehrlich vorweg: Keiner der fünf Fälle ließ sich hier in Basebox
reproduzieren – auch nicht mit 50000 Zyklen/ms wie auf Johannes'
System, mit 4 MB Speicher, in langer Sitzung mit mehreren Spielen
nacheinander und vielfachem „Neu“ bei Bridges, Cube, Black Box,
Net und Fifteen. Die Ursache ist damit nicht bewiesen. 0.5 härtet
deshalb alle verdächtigen Stellen im gemeinsamen Frontend, die zu
diesen Fehlerbildern passen, und Johannes' Retest entscheidet:

- Stapel von 8000 auf 24000 Byte erhöht (Erzeugung, Löser und
  Zeichnen laufen verschachtelt; ein Stapelüberlauf beschädigt
  Rücksprungadressen und Handles und erklärt KR-07, KR-09 und
  Einfrieren gleichermaßen).
- Arena-Speicher (geos/alloc.c) prüft Zeiger, Grenzen und
  Blockköpfe; ungültige oder doppelte Freigaben werden ignoriert
  statt das Programm zu beenden oder die Arena zu beschädigen.
- Zeichenpfad prüft Fenster- und GState-Handles; nachträgliche
  Expose-Nachrichten für geschlossene Fenster werden verworfen,
  der Animations-Timer stoppt beim Schließen des Fensters.
- Beim Programmende wird nichts mehr freigegeben, damit wartende
  Nachrichten nicht auf freigegebene Blöcke zugreifen (KR-09-
  Muster, wie bei Notensatz 1.4).
- Zieh-Momentaufnahmen (Blitter) beenden das Programm bei
  Speichermangel nicht mehr, die Kachel bleibt einfach leer.

Neu auf Johannes' Wunsch:

- Schöne Infobox mit seinem JME-Logo, Spielname, Version 0.5,
  Simon Tathams Portable Puzzle Collection mit Original-URL,
  PC/GEOS-Fassung 0.3 von Daniel Nesbitt, MIT-Lizenz und
  Kurzanleitung; mit ESC und OK zu schließen, auch auf
  640 x 480 vollständig sichtbar.
- Hilfefenster deutlich breiter (520 x 320), Berkeley 12,
  echter Rollbalken der Oberfläche, saubere Abstände. Eine echte
  PC/GEOS-Hilfedatei (USERDATA\HELP) wird in GeoWrite erstellt;
  ein Help-Compiler liegt dem SDK nicht bei, darum bleibt es
  ehrlich dieses Fenster mit dem vollständigen Handbuchtext –
  keine Attrappe als „echte Hilfe“.


## 0.4 (19. Dezember 2026)

Grundlage ist die PC/GEOS-Fassung 0.3 von Daniel Nesbitt auf Basis von
Simon Tathams Portable Puzzle Collection (Originalversion
20260923.616da16). Vielen Dank an Simon Tatham und Mitwirkende für die
Spiele und an Daniel Nesbitt für die PC/GEOS-Fassung 0.3.
MIT-Lizenz wie bisher (siehe LICENSE).

Neu und behoben:

- Vollbild: Neues Ansicht-Menü mit „Vollbild ein/aus (F11)“.
  F11 schaltet zwischen Normalgröße und maximiertem Fenster um,
  ESC verlässt das Vollbild. Das Spielfeld wächst mit dem Fenster.
- Absturzschutz bei zu großen Rätseln: In 0.3 beendete sich ein
  Spiel ohne Rückfrage, wenn ein benutzerdefiniertes Feld oder eine
  Spiel-ID zu groß war (einzelne Speicheranforderung über 32 KB,
  z. B. Galaxies 200x15: „Ein Rätselfeld überschreitet 32 KB“,
  ungespeicherte Züge verloren). Jetzt prüft die Oberfläche die
  Größe vorher je Spiel und lehnt zu große Felder mit einer
  Meldung ab; das laufende Spiel bleibt unverändert. Das gilt für
  Benutzerdefiniert, Vorgaben, Spiel-ID/Zufallsstartwert und Lösen.
  Alle Vorgaben bleiben unverändert spielbar.
- Systemschriften auf dem Spielfeld: Zahlen und Buchstaben werden
  jetzt in Berkeley (groß: University) statt URW gezeichnet,
  scharf in vorhandenen Bitmap-Größen. Keine Schriftvermessung
  mehr über GrFontMetrics.
- ESC schließt Infobox, Hilfe und alle Dialoge.
- Infobox nennt jetzt Version 0.4, Simon Tatham und Daniel Nesbitt.

Bekannte Grenzen:

- Sehr große Vorgaben (z. B. Galaxies 15x15) brauchen weiterhin
  viel Speicher und Erzeugungszeit; auf langsamer Hardware und
  mit anderen offenen Programmen kann die Erzeugung lange dauern
  oder am Speicher scheitern. Dann kleinere Vorgabe wählen und
  andere Programme schließen.
- Animationen maximiert bleiben je nach Spiel langsam
  (bekannte Grenze aus 0.3, z. B. Map).
- Ein gespeichertes Spiel mit einem Feld oberhalb der neuen
  Grenze (aus 0.3 oder vom PC übernommen) kann beim Öffnen
  weiterhin an der Speichergrenze scheitern.

## 0.3

PC/GEOS-Fassung von Daniel Nesbitt: 40 Spiele deutsch und englisch,
native Menüs/Dialoge/Hilfe, eigene Symbole, Dokument- und
Speicheranbindung. Details stehen im ursprünglichen Archiv
(Tatham-Puzzles-PCGEOS-0.3.zip, Release-Asset) und in dessen
Verification-Bericht.
