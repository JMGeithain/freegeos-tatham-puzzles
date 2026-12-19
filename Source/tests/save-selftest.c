/* Run with: gcc -std=c99 -fpack-struct=1 -Isdk-research/sdk/CInclude
 * -Iport/upstream -Iport/geos port/tests/save-selftest.c port/geos/save.c
 * -o port/build-check/save-selftest && port/build-check/save-selftest
 * The host mock uses fixed arrays; no target heap or DOS environment is needed.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "save.h"
#include <heap.h>
#include <file.h>

#define VM_COUNT 520
#define MEM_COUNT 8
#define VM_MEM_BASE 1000

typedef struct {
    int allocated, locks;
    word size, userId;
    byte data[4096];
} MockVM;

typedef struct {
    int allocated, locks;
    byte data[2048];
} MockMem;

struct midend {
    unsigned long bytes;
    int pattern, parserCalls, askTooMuch;
};

typedef struct {
    VMBlockHandle next;
    word used;
    byte data[4092];
} DiskPage;

static MockVM pages[VM_COUNT];
static MockMem memory[MEM_COUNT];
static VMBlockHandle mapBlock;
static int failAllocAfter = -1, failMemory;

MemHandle MemAlloc(word bytes, HeapFlags hf, HeapAllocFlags ha)
{
    int i;
    (void)hf;
    assert(ha == HAF_ZERO_INIT);
    assert(bytes <= sizeof(memory[0].data));
    if (failMemory)
        return 0;
    for (i = 1; i < MEM_COUNT; ++i) {
        if (!memory[i].allocated) {
            memset(&memory[i], 0, sizeof(memory[i]));
            memory[i].allocated = 1;
            return i;
        }
    }
    assert(0);
    return 0;
}

void *MemLock(MemHandle h)
{
    assert(h && h < MEM_COUNT && memory[h].allocated);
    ++memory[h].locks;
    return memory[h].data;
}

void MemUnlock(MemHandle h)
{
    assert(h && h < MEM_COUNT && memory[h].locks > 0);
    --memory[h].locks;
}

void MemFree(MemHandle h)
{
    assert(h && h < MEM_COUNT && memory[h].allocated && !memory[h].locks);
    memory[h].allocated = 0;
}

VMBlockHandle VMAlloc(VMFileHandle file, word size, word userId)
{
    int i;
    assert(file == 1 && size == 4096);
    if (failAllocAfter == 0)
        return 0;
    if (failAllocAfter > 0)
        --failAllocAfter;
    for (i = 1; i < VM_COUNT; ++i) {
        if (!pages[i].allocated) {
            pages[i].allocated = 1;
            pages[i].size = size;
            pages[i].userId = userId;
            pages[i].locks = 0;
            memset(pages[i].data, 0xcd, sizeof(pages[i].data));
            return i;
        }
    }
    assert(0);
    return 0;
}

Boolean VMInfo(VMFileHandle file, VMBlockHandle block, VMInfoStruct *infoP)
{
    assert(file == 1);
    if (!block || block >= VM_COUNT || !pages[block].allocated)
        return FALSE;
    infoP->size = pages[block].size;
    infoP->userId = pages[block].userId;
    infoP->mh = VM_MEM_BASE + block;
    return TRUE;
}

void *VMLock(VMFileHandle file, VMBlockHandle block, MemHandle *mhP)
{
    assert(file == 1 && block && block < VM_COUNT && pages[block].allocated);
    ++pages[block].locks;
    *mhP = VM_MEM_BASE + block;
    return pages[block].data;
}

void VMUnlock(MemHandle mh)
{
    unsigned block;
    block = mh - VM_MEM_BASE;
    assert(block && block < VM_COUNT && pages[block].locks > 0);
    --pages[block].locks;
}

void VMDirty(MemHandle mh)
{
    assert(mh > VM_MEM_BASE && pages[mh - VM_MEM_BASE].locks > 0);
}

void VMFree(VMFileHandle file, VMBlockHandle block)
{
    assert(file == 1 && block && block < VM_COUNT);
    assert(pages[block].allocated && !pages[block].locks);
    pages[block].allocated = 0;
}

VMBlockHandle VMGetMapBlock(VMFileHandle file)
{
    assert(file == 1);
    return mapBlock;
}

void VMSetMapBlock(VMFileHandle file, VMBlockHandle block)
{
    assert(file == 1 && block && pages[block].allocated);
    mapBlock = block;
}

static byte Pattern(unsigned long offset, int pattern)
{
    return (byte)((offset + pattern) % 251);
}

void midend_serialise(midend *me, void (*writeP)(void *, const void *, int),
                       void *ctxP)
{
    byte data[787];
    unsigned long offset;
    unsigned n, i;

    for (offset = 0; offset < me->bytes; offset += n) {
        n = me->bytes - offset;
        if (n > sizeof(data))
            n = sizeof(data);
        for (i = 0; i < n; ++i)
            data[i] = Pattern(offset + i, me->pattern);
        writeP(ctxP, data, n);
    }
}

const char *midend_deserialise(midend *me,
    bool (*readP)(void *, void *, int), void *ctxP)
{
    byte data[661];
    unsigned long offset;
    unsigned n, i;

    ++me->parserCalls;
    for (offset = 0; offset < me->bytes; offset += n) {
        n = me->bytes - offset;
        if (n > sizeof(data))
            n = sizeof(data);
        if (!readP(ctxP, data, n))
            return "truncated";
        for (i = 0; i < n; ++i) {
            if (data[i] != Pattern(offset + i, me->pattern))
                return "mismatch";
        }
    }
    if (me->askTooMuch && !readP(ctxP, data, 1))
        return "truncated";
    return (const char *)0;
}

static void CheckNoLocks(void)
{
    int i;
    for (i = 1; i < VM_COUNT; ++i)
        assert(!pages[i].locks);
    for (i = 1; i < MEM_COUNT; ++i)
        assert(!memory[i].allocated && !memory[i].locks);
}

static int PageCount(void)
{
    int i, n;
    n = 0;
    for (i = 1; i < VM_COUNT; ++i)
        n += pages[i].allocated != 0;
    return n;
}

static void Reset(void)
{
    CheckNoLocks();
    memset(pages, 0, sizeof(pages));
    mapBlock = 0;
    failAllocAfter = -1;
    failMemory = 0;
}

int main(void)
{
    struct midend game;
    const char *messageP;
    VMBlockHandle oldMap, b, next;
    DiskPage *p;
    int i;

    memset(&game, 0, sizeof(game));
    game.bytes = 37;
    game.pattern = 19;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_OK);
    assert(PageCount() == 1);
    p = (DiskPage *)pages[mapBlock].data;
    assert(p->used == 37 && !p->next);
    for (i = 37; i < 4092; ++i)
        assert(p->data[i] == 0);
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_OK && !messageP);
    CheckNoLocks();

    game.bytes = 10000;
    game.pattern = 117;
    oldMap = mapBlock;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_OK);
    assert(mapBlock != oldMap && !pages[oldMap].allocated && PageCount() == 3);
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_OK);
    oldMap = mapBlock;
    failAllocAfter = 1;
    game.bytes = 20000;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_MEMORY);
    assert(mapBlock == oldMap && PageCount() == 3);
    failAllocAfter = -1;
    failMemory = 1;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_MEMORY);
    assert(mapBlock == oldMap && PageCount() == 3);
    failMemory = 0;
    game.bytes = 10000;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_OK);
    game.bytes = (unsigned long)PUZZLE_SAVE_MAX_PAGES * 4092 + 1;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_LIMIT);
    assert(mapBlock == oldMap && PageCount() == 3);
    game.bytes = 10000;
    game.askTooMuch = 1;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    game.askTooMuch = 0;
    CheckNoLocks();

    Reset();
    game.bytes = 4092;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_OK);
    game.parserCalls = 0;
    p = (DiskPage *)pages[mapBlock].data;
    p->next = mapBlock;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    assert(game.parserCalls == 0);
    oldMap = mapBlock;
    assert(PuzzleSaveGame(1, &game) == PUZZLE_SAVE_FORMAT && mapBlock == oldMap);
    p->next = VM_COUNT + 1;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    p->next = 0;
    p->used = 0;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    p->used = 4093;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    p->used = 4092;
    pages[mapBlock].size = 13;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    pages[mapBlock].size = 4096;
    pages[mapBlock].userId = 42;
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_FORMAT);
    assert(game.parserCalls == 0);
    CheckNoLocks();

    Reset();
    b = VMAlloc(1, 4096, 0x505a);
    mapBlock = b;
    for (i = 0; i <= PUZZLE_SAVE_MAX_PAGES; ++i) {
        p = (DiskPage *)pages[b].data;
        p->used = 4092;
        next = i < PUZZLE_SAVE_MAX_PAGES ? VMAlloc(1, 4096, 0x505a) : 0;
        p->next = next;
        b = next;
    }
    assert(PuzzleLoadGame(1, &game, &messageP) == PUZZLE_SAVE_LIMIT);
    assert(game.parserCalls == 0);
    assert(PuzzleSaveFileError(PUZZLE_SAVE_OK) == 0);
    assert(PuzzleSaveFileError(PUZZLE_SAVE_MEMORY) == ERROR_INSUFFICIENT_MEMORY);
    assert(PuzzleSaveFileError(PUZZLE_SAVE_FORMAT) == ERROR_FILE_FORMAT_MISMATCH);
    CheckNoLocks();
    puts("save-selftest: round trips, atomic failures, zero padding, corrupt chains and limits passed");
    return 0;
}
