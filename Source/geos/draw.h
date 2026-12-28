#ifndef GEOS_PUZZLES_DRAW_H
#define GEOS_PUZZLES_DRAW_H

/* Zeichenzustand der Oberflaeche (Umsetzung in draw.c).
 * puzzle.goc besitzt ein Exemplar und gibt es der Engine
 * als handle mit; Koordinaten sind spielfeldlokal, ox/oy
 * ist die Zentrierung im Fenster. */
#include <geos.h>
#include <graphics.h>
#include "puzzles.h"

/* So viele Palettenfarben werden als Bytes vorbereitet;
 * der Rest wird bei Bedarf umgerechnet. Die Zahl ist
 * nicht weiter dokumentiert. */
#define PUZZLE_CACHED_COLOURS 64

/* The caller owns the GState and colour table. Coordinates are puzzle-local. */
/* Felder: laufender Grafikzustand (nur waehrend eines
 * Zeichenlaufs gueltig), Feldlage und -groesse, Palette
 * der Engine (colours/ncolours, gehoert der Engine) samt
 * Byte-Abbild der ersten Farben, Statustext, Tiefe der
 * Ausschnitt-Schachtelung, Zeichenlauf-Merker, die
 * zuletzt gesetzte Farbe je Ziel (Flaeche/Linie/Text,
 * -1 heisst unbekannt) und Schriftgroesse; Diagnose-
 * und Ausschnitt-Felder erklaeren die Kommentare unten. */
typedef struct {
    GStateHandle gs;
    int ox, oy, width, height;
    int ncolours;
    float *colours;
    byte rgb[PUZZLE_CACHED_COLOURS][3];
    word cachedColours;
    char status[256];
    unsigned int clipDepth;
    bool drawing;
    int lastColour[3];
    /* Zuletzt gesetzte Schriftgroesse (0.4): vermeidet, dass
     * GrSetFont fuer jedes Zeichen neu aufgerufen wird. */
    int lastFontSize;
    /* Nur Diagnose-Fassung (0.8): Rueckruf fuer die feinen
     * Pruefmarken 5a bis 5f zwischen "Diag 5" und "Diag 6".
     * Die normale Fassung setzt den Zeiger nie (er bleibt 0),
     * dann kosten die Marken nur einen Nulltest je Polygon,
     * Kreis und Text. diagArmed ist nur waehrend des ersten
     * Zeichnens nach "Neu" gesetzt; diagPolySeen/diagTextSeen
     * sorgen dafuer, dass jede Marke nur einmal kommt. */
    void *diagHook;
    int diagArmed;
    int diagPolySeen;
    int diagTextSeen;
    /* Geaenderter Ausschnitt des laufenden Zeichenlaufs
     * (0.10, flackerfreier Bildaufbau): Die Engines melden
     * jede geaenderte Kachel ueber draw_update; hier wird die
     * Vereinigung aller Meldungen eines Laufs gesammelt
     * (Spielfeld-Koordinaten), damit das Frontend danach nur
     * diesen Ausschnitt aus dem Bildpuffer auf den Bildschirm
     * gibt statt des ganzen Fensters. dirtyValid ist falsch,
     * solange nichts gemeldet wurde. */
    int dirtyX, dirtyY, dirtyR, dirtyB;
    bool dirtyValid;
} PuzzleDraw;

/* Zeichen-Tabelle fuer die Engine plus die
 * Hilfsfunktionen, die puzzle.goc und draw.c selbst
 * brauchen: Zustand zuruecksetzen, Palette vorbereiten,
 * Diagnose-Marken und das Zeiger-Verstecken. */
extern const drawing_api geosDrawing;
void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs);
void _pascal PuzzleDrawPrepareColours(PuzzleDraw *drawP);
/* Diagnose-Marken scharf schalten bzw. wieder abschalten
 * (nur die Diagnose-Fassung ruft das auf, siehe puzzle.goc). */
void _pascal PuzzleDrawDiagArm(PuzzleDraw *drawP, void *hook);
void _pascal PuzzleDrawDiagDisarm(PuzzleDraw *drawP);
byte _pascal PuzzleDrawHidePointer(void);
void _pascal PuzzleDrawRestorePointer(byte previousFlags);

#endif
