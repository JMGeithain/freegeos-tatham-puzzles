#ifndef PUZZLE_GEOS_ERRORS_H
#define PUZZLE_GEOS_ERRORS_H

/* Fehlerweg der Engine (Umsetzung in errors.c). */
#include <geos.h>

/* Ob fatal schon ausgeloest wurde, und die gemerkte
 * Meldung dazu (letztere ohne Aufrufer in diesem Stand). */
Boolean _pascal PuzzleHasFailed(void);
const char *_pascal PuzzleFatalMessage(void);

/* The front end must stop engine access and queue orderly process detach.
 * It must not free the partially modified engine or allocate new memory. */
void _pascal PuzzleFatalPrepare(void);

/* Notbremse der Engine, kehrt nie zurueck; der Text wird
 * unformatiert und begrenzt uebernommen. */
void fatal(const char *formatP, ...);

#endif
