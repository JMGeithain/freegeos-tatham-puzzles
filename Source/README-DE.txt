Simon Tathams Rätselsammlung für PC/GEOS
Version 0.4

Originalrätsel von Simon Tatham und Mitwirkenden (MIT-Lizenz).
PC/GEOS-Fassung 0.3 von Daniel Nesbitt; Version 0.4 bringt Vollbild
(F11), Schutz vor Abstürzen bei zu großen Rätseln, Systemschriften
auf dem Spielfeld und ESC in allen Dialogen. Einzelheiten stehen
in CHANGELOG.md.

INSTALLATION (genau so)

1. PC/GEOS beenden, bevor vorhandene Programmdateien ersetzt werden.
2. Nur eine Sprache installieren: entweder Deutsch oder English.
   Beide Fassungen haben dieselben Kennungen und Spielstände;
   ein Sprachwechsel ist ohne Umwandlung möglich.
3. Aus dem Paket den Ordner Deutsch/WORLD/PUZZLES (oder
   English/WORLD/PUZZLES) in den WORLD-Ordner der GEOS-Installation
   kopieren, sodass die 40 .GEO-Dateien danach in
   WORLD\PUZZLES liegen, zum Beispiel WORLD\PUZZLES\GALAXIES.GEO.
   Eine vorhandene 0.3-Installation im selben Ordner wird dabei
   vollständig ersetzt; alte Dateien nicht mischen.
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
Zufallsstartwert, Über, Beenden.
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

TESTSCHRITTE FÜR JOHANNES

1. Galaxies starten, Neu, ein paar Züge, F11 (Vollbild),
   ESC (zurück), Fenster ziehen/vergrößern.
2. Typ > Benutzerdefiniert: Breite 200 eingeben, Anwenden.
   Erwartung: Meldung „zu groß“, das laufende Spiel bleibt da,
   kein Absturz. (In 0.3 beendete sich Galaxies hier.)
3. Fifteen oder Solo maximiert: Zahlen müssen scharf und
   gut lesbar sein (Berkeley/University).
4. Datei > Über: Version 0.4, ESC schließt die Infobox.
5. Ein großes Spiel nach Wahl (z. B. Mines, Loopy, Bridges,
   Black Box) mit größter Vorgabe, Lösen, Schließen und
   Wiederöffnen.
6. Bitte melden, welche Spiele in 0.3 bei dir abgestürzt sind
   (Spiel, Vorgabe/Größe, Aktion, Meldung), damit wir genau
   diese Fälle in 0.4 gegenprüfen können.

QUELLCODE UND LIZENZ

Der Quellcode liegt im Repository (Source mit Original-Engines,
PC/GEOS-Oberfläche, Textkatalogen, Symbolen und Bauskripten;
Bauanleitung in Source/docs/BUILD.txt). Die Spiele stehen unter
der MIT-Lizenz (LICENSE). PC/GEOS, SDK und Open Watcom sind
eigenständige Produkte und nicht Teil dieses Pakets.
