#ifndef GEOS_PUZZLES_SAVE_H
#define GEOS_PUZZLES_SAVE_H

#include <geos.h>
#include <vm.h>
#include "puzzles.h"

typedef enum {
    PUZZLE_SAVE_OK,
    PUZZLE_SAVE_MEMORY,
    PUZZLE_SAVE_LIMIT,
    PUZZLE_SAVE_FORMAT,
    PUZZLE_SAVE_READ_ERROR
} PuzzleSaveResult;

/* ATTENTION: 256 pages cap a stream at just under 1 MB. A larger limit can
 * be selected after measuring deserialisation memory on the target machine. */
#define PUZZLE_SAVE_MAX_PAGES 256

/* Stage a complete new chain before replacing the VM map block. The native
 * document class must commit the VM transaction and report physical errors. */
PuzzleSaveResult _pascal PuzzleSaveGame(VMFileHandle file, midend *me);
PuzzleSaveResult _pascal PuzzleLoadGame(VMFileHandle file, midend *me,
                                       const char **engineErrorP);
word _pascal PuzzleSaveFileError(PuzzleSaveResult result);
const char *_pascal PuzzleSaveMessage(PuzzleSaveResult result);

#endif
