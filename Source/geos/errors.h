#ifndef PUZZLE_GEOS_ERRORS_H
#define PUZZLE_GEOS_ERRORS_H

#include <geos.h>

Boolean _pascal PuzzleHasFailed(void);
const char *_pascal PuzzleFatalMessage(void);

/* The front end must stop engine access and queue orderly process detach.
 * It must not free the partially modified engine or allocate new memory. */
void _pascal PuzzleFatalPrepare(void);

void fatal(const char *formatP, ...);

#endif
