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
 * Ausschnitt-Schachtelung, Zeichenlauf-Merker und die
 * zuletzt gesetzte Farbe je Ziel (Flaeche/Linie/Text,
 * -1 heisst unbekannt). */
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
} PuzzleDraw;

/* Zeichen-Tabelle fuer die Engine plus die drei
 * Hilfsfunktionen, die puzzle.goc selbst braucht:
 * Zustand zuruecksetzen, Palette vorbereiten und das
 * Zeiger-Verstecken (ohne Aufrufer in diesem Stand). */
extern const drawing_api geosDrawing;
void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs);
void _pascal PuzzleDrawPrepareColours(PuzzleDraw *drawP);
byte _pascal PuzzleDrawHidePointer(void);
void _pascal PuzzleDrawRestorePointer(byte previousFlags);

#endif
