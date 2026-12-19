/* Bounded GEOS VM save streams. The VM map points at the first 4 KB page. */
#include "save.h"
#include <heap.h>
#include <file.h>
#include <string.h>

#define SAVE_DATA_BYTES 4092
#define SAVE_BLOCK_ID 0x505a

typedef struct {
    VMBlockHandle next;
    word used;
    byte data[SAVE_DATA_BYTES];
} SaveBlock;

typedef struct {
    VMBlockHandle block;
    word used;
} SavePage;

typedef struct {
    word count;
    SavePage page[PUZZLE_SAVE_MAX_PAGES];
} SaveIndex;

typedef struct {
    VMFileHandle file;
    SaveIndex *indexP;
    word page, offset;
    unsigned long remaining;
    PuzzleSaveResult result;
} SaveStream;

typedef char SaveBlockLayoutCheck[(sizeof(SaveBlock) == 4096) ? 1 : -1];

static MemHandle NewIndex(SaveIndex **indexPP)
{
    MemHandle indexH;

    indexH = MemAlloc(sizeof(SaveIndex), HF_SWAPABLE, HAF_ZERO_INIT);
    if (!indexH)
        return 0;
    *indexPP = MemLock(indexH);
    if (!*indexPP) {
        MemFree(indexH);
        return 0;
    }
    return indexH;
}

static void ReleaseIndex(MemHandle indexH)
{
    if (indexH) {
        MemUnlock(indexH);
        MemFree(indexH);
    }
}

static PuzzleSaveResult IndexChain(VMFileHandle file, VMBlockHandle block,
                                   SaveIndex *indexP)
{
    VMInfoStruct info;
    SaveBlock *blockP;
    MemHandle blockH;
    VMBlockHandle next;
    word i, used;

    indexP->count = 0;
    while (block) {
        if (indexP->count == PUZZLE_SAVE_MAX_PAGES)
            return PUZZLE_SAVE_LIMIT;
        for (i = 0; i < indexP->count; ++i) {
            if (indexP->page[i].block == block)
                return PUZZLE_SAVE_FORMAT;
        }
        if (!VMInfo(file, block, &info) || info.size != sizeof(SaveBlock) ||
            (info.userId != SAVE_BLOCK_ID && info.userId != 0))
            return PUZZLE_SAVE_FORMAT;
        blockP = VMLock(file, block, &blockH);
        if (!blockP)
            return PUZZLE_SAVE_READ_ERROR;
        used = blockP->used;
        next = blockP->next;
        VMUnlock(blockH);
        if (!used || used > SAVE_DATA_BYTES ||
            (next && used != SAVE_DATA_BYTES))
            return PUZZLE_SAVE_FORMAT;
        indexP->page[indexP->count].block = block;
        indexP->page[indexP->count].used = used;
        ++indexP->count;
        block = next;
    }
    return PUZZLE_SAVE_OK;
}

static void FreePages(VMFileHandle file, const SaveIndex *indexP)
{
    word i;

    /* Use the validated index, never follow pointers while freeing pages. */
    for (i = 0; i < indexP->count; ++i)
        VMFree(file, indexP->page[i].block);
}

static bool AppendPage(SaveStream *streamP)
{
    VMBlockHandle block;
    SaveBlock *blockP;
    MemHandle blockH;
    word count;

    count = streamP->indexP->count;
    if (count == PUZZLE_SAVE_MAX_PAGES) {
        streamP->result = PUZZLE_SAVE_LIMIT;
        return false;
    }
    block = VMAlloc(streamP->file, sizeof(SaveBlock), SAVE_BLOCK_ID);
    if (!block) {
        streamP->result = PUZZLE_SAVE_MEMORY;
        return false;
    }
    streamP->indexP->page[count].block = block;
    streamP->indexP->page[count].used = 0;
    ++streamP->indexP->count;
    blockP = VMLock(streamP->file, block, &blockH);
    if (!blockP) {
        streamP->result = PUZZLE_SAVE_MEMORY;
        return false;
    }
    /* VMAlloc does not initialise pages. Clear unused disk bytes as well. */
    memset(blockP, 0, sizeof(SaveBlock));
    VMDirty(blockH);
    VMUnlock(blockH);
    if (count) {
        blockP = VMLock(streamP->file,
                        streamP->indexP->page[count - 1].block, &blockH);
        if (!blockP) {
            streamP->result = PUZZLE_SAVE_MEMORY;
            return false;
        }
        blockP->next = block;
        VMDirty(blockH);
        VMUnlock(blockH);
    }
    return true;
}

static void SaveWrite(void *ctxP, const void *dataP, int len)
{
    SaveStream *streamP;
    SaveBlock *blockP;
    SavePage *pageP;
    MemHandle blockH;
    const byte *sourceP;
    word n;

    streamP = ctxP;
    sourceP = dataP;
    if (len < 0) {
        streamP->result = PUZZLE_SAVE_FORMAT;
        return;
    }
    while (len && streamP->result == PUZZLE_SAVE_OK) {
        if (!streamP->indexP->count ||
            streamP->indexP->page[streamP->indexP->count - 1].used ==
                SAVE_DATA_BYTES) {
            if (!AppendPage(streamP))
                return;
        }
        pageP = &streamP->indexP->page[streamP->indexP->count - 1];
        blockP = VMLock(streamP->file, pageP->block, &blockH);
        if (!blockP) {
            streamP->result = PUZZLE_SAVE_MEMORY;
            return;
        }
        n = SAVE_DATA_BYTES - pageP->used;
        if (n > (word)len)
            n = len;
        memcpy(blockP->data + pageP->used, sourceP, n);
        pageP->used += n;
        blockP->used = pageP->used;
        VMDirty(blockH);
        VMUnlock(blockH);
        sourceP += n;
        len -= n;
    }
}

static bool SaveRead(void *ctxP, void *dataP, int len)
{
    SaveStream *streamP;
    SavePage *pageP;
    SaveBlock *blockP;
    MemHandle blockH;
    byte *destP;
    word n;
    VMBlockHandle expectedNext;

    streamP = ctxP;
    destP = dataP;
    if (len < 0 || (unsigned long)len > streamP->remaining) {
        streamP->result = PUZZLE_SAVE_FORMAT;
        return false;
    }
    while (len) {
        if (streamP->page >= streamP->indexP->count) {
            streamP->result = PUZZLE_SAVE_FORMAT;
            return false;
        }
        pageP = &streamP->indexP->page[streamP->page];
        blockP = VMLock(streamP->file, pageP->block, &blockH);
        if (!blockP) {
            streamP->result = PUZZLE_SAVE_READ_ERROR;
            return false;
        }
        expectedNext = streamP->page + 1 < streamP->indexP->count ?
            streamP->indexP->page[streamP->page + 1].block : 0;
        if (blockP->used != pageP->used || blockP->next != expectedNext ||
            streamP->offset >= pageP->used) {
            VMUnlock(blockH);
            streamP->result = PUZZLE_SAVE_FORMAT;
            return false;
        }
        n = pageP->used - streamP->offset;
        if (n > (word)len)
            n = len;
        memcpy(destP, blockP->data + streamP->offset, n);
        streamP->offset += n;
        VMUnlock(blockH);
        if (streamP->offset == pageP->used) {
            ++streamP->page;
            streamP->offset = 0;
        }
        destP += n;
        len -= n;
        streamP->remaining -= n;
    }
    return true;
}

PuzzleSaveResult _pascal PuzzleSaveGame(VMFileHandle file, midend *me)
{
    SaveIndex *oldP, *newP;
    MemHandle oldH, newH;
    SaveStream stream;
    VMBlockHandle oldMap;
    PuzzleSaveResult result;

    if (!file || !me)
        return PUZZLE_SAVE_FORMAT;
    oldH = 0;
    oldP = (SaveIndex *)0;
    oldMap = VMGetMapBlock(file);
    if (oldMap) {
        oldH = NewIndex(&oldP);
        if (!oldH)
            return PUZZLE_SAVE_MEMORY;
        result = IndexChain(file, oldMap, oldP);
        if (result != PUZZLE_SAVE_OK) {
            ReleaseIndex(oldH);
            return result;
        }
    }
    newH = NewIndex(&newP);
    if (!newH) {
        ReleaseIndex(oldH);
        return PUZZLE_SAVE_MEMORY;
    }
    memset(&stream, 0, sizeof(stream));
    stream.file = file;
    stream.indexP = newP;
    midend_serialise(me, SaveWrite, &stream);
    result = stream.result;
    if (result == PUZZLE_SAVE_OK && !newP->count)
        result = PUZZLE_SAVE_FORMAT;
    if (result == PUZZLE_SAVE_OK) {
        VMSetMapBlock(file, newP->page[0].block);
        if (oldP)
            FreePages(file, oldP);
    } else {
        FreePages(file, newP);
    }
    ReleaseIndex(newH);
    ReleaseIndex(oldH);
    return result;
}

PuzzleSaveResult _pascal PuzzleLoadGame(VMFileHandle file, midend *me,
                                       const char **engineErrorP)
{
    SaveIndex *indexP;
    MemHandle indexH;
    SaveStream stream;
    PuzzleSaveResult result;
    const char *messageP;
    word i;

    if (engineErrorP)
        *engineErrorP = (const char *)0;
    if (!file || !me || !VMGetMapBlock(file))
        return PUZZLE_SAVE_FORMAT;
    indexH = NewIndex(&indexP);
    if (!indexH)
        return PUZZLE_SAVE_MEMORY;
    result = IndexChain(file, VMGetMapBlock(file), indexP);
    if (result == PUZZLE_SAVE_OK) {
        memset(&stream, 0, sizeof(stream));
        stream.file = file;
        stream.indexP = indexP;
        for (i = 0; i < indexP->count; ++i)
            stream.remaining += indexP->page[i].used;
        messageP = midend_deserialise(me, SaveRead, &stream);
        result = stream.result;
        if (messageP) {
            if (engineErrorP)
                *engineErrorP = messageP;
            if (result == PUZZLE_SAVE_OK)
                result = PUZZLE_SAVE_FORMAT;
        }
    }
    ReleaseIndex(indexH);
    return result;
}

word _pascal PuzzleSaveFileError(PuzzleSaveResult result)
{
    if (result == PUZZLE_SAVE_MEMORY || result == PUZZLE_SAVE_LIMIT)
        return ERROR_INSUFFICIENT_MEMORY;
    if (result == PUZZLE_SAVE_FORMAT)
        return ERROR_FILE_FORMAT_MISMATCH;
    if (result == PUZZLE_SAVE_READ_ERROR)
        return ERROR_READ_FAULT;
    return 0;
}

const char *_pascal PuzzleSaveMessage(PuzzleSaveResult result)
{
    if (result == PUZZLE_SAVE_MEMORY)
        return "Not enough memory to save or load the puzzle.";
    if (result == PUZZLE_SAVE_LIMIT)
        return "The saved puzzle exceeds the 1 MB history limit.";
    if (result == PUZZLE_SAVE_READ_ERROR)
        return "The saved puzzle could not be read.";
    return "The saved puzzle is damaged or has an incompatible format.";
}
