/* Locked, coalescing GEOS arenas for the upstream engines' stable pointers. */
#include <geos.h>
#include <heap.h>
#include <string.h>
#include "../upstream/puzzles.h"

#define ARENA_BYTES 8192
#define MAX_BLOCK_BYTES 32752

typedef struct Arena {
    struct Arena *nextP;
    MemHandle handleH;
    word bytes;
    word live;
} Arena;

typedef struct Block {
    word bytes;
    word free;
} Block;

static Arena *arenasP;

void *smalloc(size_t size)
{
    Arena *arenaP;
    Block *blockP;
    Block *splitP;
    MemHandle arenaH;
    word needed;
    word bytes;
    char *endP;

    if (!size) return (void *)0;
    if (size > MAX_BLOCK_BYTES) fatal("Puzzle allocation exceeds 32 KB");
    needed = (word)((size + 1) & ~1);
    for (arenaP = arenasP; arenaP; arenaP = arenaP->nextP) {
        endP = (char *)arenaP + arenaP->bytes;
        for (blockP = (Block *)(arenaP + 1); (char *)blockP < endP;
             blockP = (Block *)((char *)(blockP + 1) + blockP->bytes)) {
            if (blockP->free && blockP->bytes >= needed) {
                if (blockP->bytes >= needed + sizeof(Block) + 2) {
                    splitP = (Block *)((char *)(blockP + 1) + needed);
                    splitP->bytes = blockP->bytes - needed - sizeof(Block);
                    splitP->free = 1;
                    blockP->bytes = needed;
                }
                blockP->free = 0;
                arenaP->live++;
                memset(blockP + 1, 0, blockP->bytes);
                return blockP + 1;
            }
        }
    }
    bytes = needed + sizeof(Arena) + sizeof(Block);
    if (bytes < ARENA_BYTES) bytes = ARENA_BYTES;
    arenaH = MemAlloc(bytes, HF_SHARABLE, HAF_ZERO_INIT);
    if (!arenaH) fatal("Not enough memory for this puzzle");
    arenaP = (Arena *)MemLock(arenaH);
    arenaP->nextP = arenasP;
    arenaP->handleH = arenaH;
    arenaP->bytes = bytes;
    arenasP = arenaP;
    blockP = (Block *)(arenaP + 1);
    blockP->bytes = bytes - sizeof(Arena) - sizeof(Block);
    blockP->free = 1;
    return smalloc(size);
}

void sfree(void *ptrP)
{
    Arena *arenaP;
    Arena *previousP;
    Block *blockP;
    Block *nextP;
    char *endP;
    MemHandle arenaH;

    if (!ptrP) return;
    previousP = (Arena *)0;
    for (arenaP = arenasP; arenaP; arenaP = arenaP->nextP) {
        if (PtrToSegment(arenaP) == PtrToSegment(ptrP)) break;
        previousP = arenaP;
    }
    if (!arenaP) fatal("Invalid puzzle memory pointer");
    blockP = (Block *)ptrP - 1;
    if (blockP->free) fatal("Puzzle memory freed twice");
    blockP->free = 1;
    arenaP->live--;
    if (!arenaP->live) {
        if (previousP) previousP->nextP = arenaP->nextP;
        else arenasP = arenaP->nextP;
        arenaH = arenaP->handleH;
        MemUnlock(arenaH);
        MemFree(arenaH);
        return;
    }
    endP = (char *)arenaP + arenaP->bytes;
    blockP = (Block *)(arenaP + 1);
    while ((char *)blockP < endP) {
        nextP = (Block *)((char *)(blockP + 1) + blockP->bytes);
        if ((char *)nextP >= endP) break;
        if (blockP->free && nextP->free)
            blockP->bytes += sizeof(Block) + nextP->bytes;
        else blockP = nextP;
    }
}

void *srealloc(void *ptrP, size_t size)
{
    void *newP;
    word oldSize;

    if (!size) {
        sfree(ptrP);
        return (void *)0;
    }
    if (!ptrP) return smalloc(size);
    oldSize = ((Block *)ptrP - 1)->bytes;
    if (size <= oldSize) return ptrP;
    newP = smalloc(size);
    memcpy(newP, ptrP, oldSize);
    sfree(ptrP);
    return newP;
}

char *dupstr(const char *textP)
{
    char *copyP;
    copyP = smalloc(strlen(textP) + 1);
    strcpy(copyP, textP);
    return copyP;
}
