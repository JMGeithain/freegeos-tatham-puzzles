# Testbericht Tatham Puzzles 0.12

22. Dezember 2026. Nichts hochgeladen; Johannes' Retest steht aus.

## Anlass

Johannes zu 0.11 (22.12.2026, 11:23 Uhr): „Bei Solo ist nur in
der neu /Öfnnen-Box am Anfang mal ein Fragezeichen da. Und
dadurch bräuchten alle Spiele eine Hilfe. Das ist nicht nötig.
diese Boxen könnten aus allen Programmen entfernt werden. Die
sieben oben genannten Programme könnten ja die Neu/Öffen-Box
behalten, wenn sie eine echte Hilfe bekommen sollen. Die Apps
selber haben noch kein vorbereitetes Hilfe Fragezeichen oben
rechts im Programm.“

## Herkunft der Box

Die Box ist der „große Dialog“ der Dokumentsteuerung
(`MSG_GEN_DOCUMENT_CONTROL_DISPLAY_DIALOG`, Quelle:
`Library/SpecUI/CommonUI/CMain/cmainUIDocumentControl.asm`).
Beim Leerstart ohne Dokument zeigt die Oberfläche ihn, außer
die globale UI-Option `docControlOptions` enthält
`DCO_BYPASS_BIG_DIALOG` (`[ui features]` in der GEOS.INI,
`Include/Internal/specUI.def`). Diese Option gilt für alle
Programme, nicht je Spiel; deshalb fängt 0.12 die Nachricht
in einer eigenen Dokumentsteuerungs-Klasse ab.

Das Fragezeichen kommt daher, dass die Oberfläche die
Hilfedatei des Programms auf die Box übernimmt
(`SetupMainDialog` in `cmainUIDocOperations.asm`: „use the
application help file for the New/Open dialog box“). Dadurch
hätte jedes Spiel eine Hilfedatei gebraucht. Die Programme
selbst haben kein Hilfe-Fragezeichen oben rechts
(`HINT_PRIMARY_NO_HELP_BUTTON` auf dem Hauptfenster, schon
seit 0.11) – Johannes' Beobachtung stimmt.

## Änderung 0.12

- Nur Solo, Bridges, Black Box, Mines, Undead, Unequal und
  Loopy (die sieben mit vorgesehener GeoWrite-Hilfe) zeigen
  die Neu/Öffnen-Box beim Start, mit Fragezeichen.
- Die anderen 33 Spiele starten direkt mit einem neuen
  Rätsel, ohne Box und ohne Fragezeichen. Wer später das
  Dokument schließt (Close oder ESC), bekommt ein leeres
  Fenster ohne Box und startet mit Neu oder Öffnen selbst.
- Neu und Öffnen sind eigene Punkte oben im Spiel-Menü
  (Hotkeys N und f bei „Öffnen“); der „Neu/Open“-Punkt der
  Dokumentsteuerung ist verboten (`GDCF_NEW`), Close/Save/
  Save As/Other bleiben von ihr. Info-Hotkey deutsch jetzt
  E („Info übEr …“), weil N der Neu-Punkt hat.
- Die Hilfedatei ist nur noch bei den sieben Spielen
  eingetragen (`ATTR_GEN_HELP_FILE`, vom Bauskript bei den
  33 entfernt; geprüft: 7 von 40 je Sprache). Der
  Öffnen-Dateidialog behält sein systemeigenes
  Fragezeichen unten rechts – das ist der Standarddialog
  der Oberfläche, nicht die Box.
- Erhalten: Menüs wie 0.11 (Spiel/Bearbeiten/Typ/Optionen,
  Vorgaben-Untermenü, Einstellungen/Benutzerdefiniert als
  echte Zeilen), abschaltbare Kurzanleitung als
  Hilfe-Ersatz, „Hilfe“ nur bei den sieben, Infobox „Info
  über <Spiel>“ mit JME-Logo und allen Inhalten,
  ganzzahlige Rechnung, flackerfreies Teilneuzeichnen,
  F11/ESC, Größenwache. Geänderter Code deutsch
  kommentiert. Version 0.12 durchgängig DE+EN.
- Bau: DE 40 `.geo` zusammen 7.403.612 Byte (Fifteen
  145.674), EN 40 `.geo` zusammen 7.375.692 Byte (Fifteen
  146.458); alle 80 enthalten „Version 0.12“.

## Tests Basebox

800×600, 50.000 Zyklen/ms, 4 MB, frische ENSEMBLE je Lauf,
Screenshots angesehen (`work-0.12/testdrive/shots12/`).

- Fifteen DE: direkter Start mit Rätsel, keine Box, kein
  Fragezeichen im Fenster; Kurzanleitung ESC; Neu-Knopf
  neues Rätsel; Spiel-Menü mit Neu/Öffnen…/Close/Save/
  Save As…/Other/Neu starten/Spiel-ID…/Zufallsstartwert…/
  Kurzanleitung…/Info über Fifteen…/Beenden; Öffnen-Dialog
  über das Menü, ESC bricht ab; Close ergibt leeres Fenster
  „Kein Spiel“ ohne Box und ohne erzwungenes neues Rätsel;
  Infobox „Info über Fifteen“, Version 0.12, JME-Logo, alle
  Inhalte, ESC.
- Solo DE: Box bleibt beim Start mit Fragezeichen, „Neu“
  in der Box startet das Rätsel; Spiel-Menü mit Neu/
  Öffnen… und „Hilfe…“; kein Fragezeichen oben rechts.
- Net, Signpost, Slant DE: direkter Start ohne Box,
  Rätsel gezeichnet, F11 Vollbild, ESC zurück, schließen.
- Alle 40 DE einzeln in Blöcken zu zehn mit frischer
  Sitzung (öffnen, Kurzanleitung ESC, Box-Erkennung per
  Bildvergleich, bei den sieben Neu in der Box, sonst
  direkt Rätsel, Neu-Knopf, Info über <Spiel> ESC,
  schließen): Box genau bei Black Box, Bridges, Loopy,
  Mines, Solo, Undead, Unequal – sonst nirgends. Range,
  Rectangles, Unequal, Unruly, Untangle nach
  Harness-Fehlgriffen (falsches Icon bzw. bekannter
  KR-09 der Infobox unter Speicherdruck nach mehreren
  Spielen in einer Sitzung, seit 0.10 bekannt) frisch
  einzeln nachgetestet: alle in Ordnung.
- Fifteen EN: direkter Start mit Rätsel, keine Box, Menüs
  Game/Edit/Type/Options, Neu, schließen.

## Grenzen

- Englisch nur Fifteen als Stichprobe, sonst nur gebaut.
- Echte 640×480 hier nicht prüfbar; Dialoge passen
  geometrisch.
- Die sieben Hilfe-Spiele zeigen bei „Hilfe“/F1 bis zum
  GeoWrite-Bau die ehrliche Systemmeldung HP-01.
- Bekannt seit 0.10: Nach mehreren Spielen in einer
  4-MB-Sitzung kann die Infobox unter Speicherdruck mit
  KR-09 aussteigen; frisch gestartet einwandfrei.
- Nichts hochgeladen. Upload erst nach Johannes' Retest
  und ausdrücklicher Freigabe.
