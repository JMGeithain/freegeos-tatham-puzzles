# Testbericht Tatham Puzzles 0.14.2

30. Dezember 2026. Nichts hochgeladen; Johannes' Retest
und Upload-Freigabe stehen aus.

## Anlass

Johannes, 30. Dezember 2026 (Screenshot): Net maximiert,
großes Feld, gelöst („GELÖST!“, „Ungespeichertes
Spiel 27“), beim Speichern KR-16 „Hauptspeicher
(unterhalb 640 K) ist voll“, dahinter das weiße
Speichern-Fenster. Nur GeoManager und Net sichtbar.
Version vermutlich 0.14.1 (KI-Zeile); bestätigt und
auf GitHub ist 0.14 (Head 960bdd9, geprüft, nichts
Neueres).

## Ursache

Der Zugverlauf hielt für jeden Zug eine volle Kopie
des Spielzustands im gesperrten Heap (Arenen zu
8192 Byte, `HF_SHARABLE` und dauerhaft gesperrt, also
nicht auslagerbar). Ein gelöstes großes Net-Feld
bedeutet hunderte Drehungen; jede Kopie trägt das
ganze Kachel-Feld. Dazu kamen Arena-Reste am Ende
jeder 8-KB-Arena. Der Speichern-Dialog fand dann
keinen Platz mehr unterhalb 640 K: KR-16. Die
Serialisierung selbst war schon stromförmig
(4-KB-Seiten, `geos/save.c`) und nicht die Ursache.
In Basebox (2 MB) ließ sich KR-16 mit dem alten
Stand nicht erzwingen; die Ursache ist aus dem Code
abgeleitet (Hypothese mit starkem Beleg), Johannes'
Retest entscheidet.

## Änderung

- `upstream/midend.c`: Nur noch die letzten 64
  Spielzustände rund um die aktuelle Position (plus
  Anfangszustand) bleiben voll im Speicher. Ältere
  Einträge behalten nur ihren Zugtext (wenige Byte);
  ihr Zustand wird bei Rückgängig/Wiederholen aus
  dem Anfangszustand durch Wiedergabe der Zugtexte
  rekonstruiert – genau wie beim Laden. Auch nach
  dem Laden wird gekürzt. Speicherdateien bleiben
  unverändert gültig, Rückgängig geht weiterhin bis
  zum Anfang.
- `geos/alloc.c`: Arenen 8192 → 2048 Byte, weniger
  ungenutzter gesperrter Hauptspeicher.
- Version 0.14.2, KI-Zeile exakt „Programmiert mit
  Hilfe von KI (Muse, ChatGPT und Claude)“,
  Credits Simon Tatham/Daniel Nesbitt erhalten.
- heapspace unverändert ehrlich 64k (Loopy/Mines/
  Pearl 96k); Mehrfachstart nicht verschlechtert.

## Bau

DE und EN je 40 Spiele mit `tools/build.pl` gebaut
(Exit 0). Alle 80 .geo enthalten „Version 0.14.2“;
Net DE enthält KI-Zeile und beide Credits
(Byte-Prüfung). Installation: nur eine Sprachfassung
nach `WORLD\PUZZLES` (Deutsch/ oder English/).

## Basebox-Test (800×600, memsize 2 MB, 50000 Zyklen/ms)

- Net: Kurzanleitung ESC, Neu, 200 Feld-Klicks
  (Drehungen), 100× Rückgängig (Strg+Z, über die
  64er-Grenze), 100× Wiederholen (Strg+Y) – ohne
  Fehler, Screenshots geprüft.
- Net erneut: 125 Züge, 80× Rückgängig, 80×
  Wiederholen, Speichern-Dialog geöffnet, Name
  „net142“ gespeichert (Titel „Net - net142“,
  Datei NET142.000, 4600 Byte in DOCUMENT).
- Kurzanleitung aus dem Spiel-Menü geöffnet, ESC
  und OK schließen. Infobox „Info über Net“,
  Version 0.14.2, Logo, Credits und KI-Zeile
  sichtbar, ESC schließt, erneut geöffnet.
- Gleichzeitig offen: Net + Fifteen + Solo +
  Bridges + Cube (je Kurzanleitung ESC, Neu
  erzeugt) – fünf Spiele wie 0.14, kein KR-16.
- Ehrliche Grenzen: Feld hier 5×5 (Vorgabe), nicht
  Johannes' großes Feld maximiert bei 1280×1024
  ISUI; KR-16 selbst in Basebox nicht reproduziert;
  Laden der gespeicherten Datei nicht separat
  geprüft; EN nur gebaut. Johannes' Retest mit
  großem Feld entscheidet.
