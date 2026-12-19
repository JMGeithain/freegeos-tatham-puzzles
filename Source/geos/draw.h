#ifndef GEOS_PUZZLES_DRAW_H
#define GEOS_PUZZLES_DRAW_H

#include <geos.h>
#include <graphics.h>
#include "puzzles.h"

#define PUZZLE_CACHED_COLOURS 64

/* The caller owns the GState and colour table. Coordinates are puzzle-local. */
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

extern const drawing_api geosDrawing;
void _pascal PuzzleDrawReset(PuzzleDraw *drawP, GStateHandle gs);
void _pascal PuzzleDrawPrepareColours(PuzzleDraw *drawP);
byte _pascal PuzzleDrawHidePointer(void);
void _pascal PuzzleDrawRestorePointer(byte previousFlags);

#endif
