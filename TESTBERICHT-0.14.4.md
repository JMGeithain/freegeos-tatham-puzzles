# Testbericht Tatham Puzzles 0.14.4

30. Dezember 2026. Nichts hochgeladen; Johannes' Retest
und Upload-Freigabe stehen aus.

## Anlass

Johannes, 30. Dezember 2026 (Screenshot Unequal):
HP-02, „Konnte den Abschnitt dbDCBig in der
Hilfe-Datei Unequal nicht finden.“ Alles andere ging.
Die Neu/Öffnen-Box fordert den Kontext dbDCBig an,
nicht TOC; in 0.14.3 war das ? der Box in Basebox
nicht separat angeklickt worden.

## Fix

- Alle Dialog-Kontexte der Dokumentsteuerung aus der
  Systemquelle cmainUIDocumentControl.ui in allen
  sieben Hilfen (Solo, Bridges, Black Box, Mines,
  Undead, Unequal, Loopy) DE+EN ergänzt: dbDCBig,
  dbDCNew, dbDCOpen, dbDCSaveAs, dbDCTemp,
  dbDCSaveAT, dbDCCopy, dbDCMove, dbDCRen, dbDCNote,
  dbDCType, dbDCSetPass, dbDCGetPass. Inhalt erklärt
  die jeweilige Box; dbDCBig: „Neu oder Öffnen“.
  Quellen in Hilfe-Quellen/ geändert, .000 mit
  hilfe_erzeugen.py neu erzeugt, nicht direkt geändert.
- Version 0.14.4 DE+EN alle 40 Spiele gebaut (Exit 0,
  alle „Version 0.14.4“). Info-Fenster wie Skat ohne
  Scrollbalken, exakte KI-Zeile, Credits Simon
  Tatham/Daniel Nesbitt, KR-16-Korrektur aus 0.14.2
  enthalten.

## Basebox-Test (800x600, 4 MB, Screenshots geprüft)

- Deutsch, alle sieben in einem Lauf: Start,
  Kurzanleitung ESC, in der Neu/Öffnen-Box F1
  (Kontext dbDCBig) öffnet „Neu oder Öffnen“ ohne
  HP-02, Hilfe schließen, Box Neu, Info ohne
  Scrollbalken ESC/erneut/OK, F1 TOC, Thema und
  zurück, ?-Knopf, Spiel > Hilfe. Unequal
  Box-Hilfe-Screenshot geprüft.
- Englisch Stichprobe Solo: Box-Hilfe „New or Open“,
  About, F1 TOC.
- Ehrliche Grenze: Das ?-Knopf-Symbol in der Box
  selbst reagierte in Basebox (Motif) nicht auf den
  Harness-Klick; F1 in der Box fordert denselben
  Kontext dbDCBig an und beweist ihn. Auf Johannes'
  ISUI-System entscheidet sein Retest (dort kam
  HP-02 vom ?-Knopf).
