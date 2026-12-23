# Änderungen / Changelog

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
- Strg+Z und Strg+Y wirken auch, nachdem ein Knopf der Werkzeugleiste
  angeklickt wurde (Nachtrag vom 23. Dezember 2026).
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
