/* Bounded GEOS VM save streams. The VM map points at the first 4 KB page. */
/*
 * Lesehilfe: Bruecke zwischen Spiel-Engine (midend, upstream) und
 * GEOS-Dokumentdatei. Die Engine kennt nur einen Byte-Strom
 * (SaveWrite/SaveRead); was darin steht (Spielstand samt
 * Verlauf), weiss allein sie, hier wird er nur verpackt.
 *
 * Speicherformat: Kette von Seiten zu je 4096 Byte in der
 * VM-Datei. Der Map-Block zeigt auf die erste, jede Seite mit
 * next auf die naechste, die letzte hat next = 0. Kopf 4 Byte
 * (next, used), Nutzlast 4092 Byte; alle Seiten ausser der
 * letzten sind voll. Gesamtlaenge/Pruefsumme gibt es nicht: Die
 * Laenge ist die Summe aller used, ob der Inhalt stimmt,
 * entscheidet die Engine. Hoechstens 256 Seiten (save.h), knapp
 * unter 1 MB. Gespeichert wird daneben: neue Kette ganz
 * aufbauen, dann Map-Block umhaengen, alte freigeben; im
 * Fehlerfall bleibt der alte Spielstand heil. Physisch schreibt
 * die Dokumentklasse in puzzle.goc (VMSave/VMUpdate).
 */
#include "save.h"
#include <heap.h>
#include <file.h>
#include <string.h>

/* 4096 Byte Seite minus 4 Byte Kopf. Die Kennung landet als
 * userId in jedem VM-Block, damit IndexChain fremde Bloecke
 * erkennt. 0x50/0x5a sind ASCII P und Z; ob das so gemeint war,
 * ist nirgends dokumentiert. */
#define SAVE_DATA_BYTES 4092
#define SAVE_BLOCK_ID 0x505a

/* Eine Seite, wie sie in der Datei liegt. Reihenfolge und
 * Groesse sind das Dateiformat und duerfen sich nicht aendern,
 * sonst sind alte Spielstaende nicht mehr lesbar. */
typedef struct {
    VMBlockHandle next;
    word used;
    byte data[SAVE_DATA_BYTES];
} SaveBlock;

/* Indexeintrag: gepruefte Landkarte der Kette. Gelesen und
 * freigegeben wird nur ueber den Index, nie ueber next. */
typedef struct {
    VMBlockHandle block;
    word used;
} SavePage;

/* Gut 1 KB gross, gehoert in den Heap statt auf den Stapel. */
typedef struct {
    word count;
    SavePage page[PUZZLE_SAVE_MAX_PAGES];
} SaveIndex;

/* Zustand eines Schreib-/Lesevorgangs, Kontext der Rueckrufe.
 * result ist der Fehlerkanal (SaveWrite darf nichts
 * zurueckgeben). page/offset: Leseposition, remaining: Rest. */
typedef struct {
    VMFileHandle file;
    SaveIndex *indexP;
    word page, offset;
    unsigned long remaining;
    PuzzleSaveResult result;
} SaveStream;

/* Wache zur Uebersetzungszeit: Ist SaveBlock nicht genau 4096
 * Byte gross, wird die Feldgroesse negativ und der Bau bricht
 * ab, statt ein kaputtes Format zu erzeugen. */
typedef char SaveBlockLayoutCheck[(sizeof(SaveBlock) == 4096) ? 1 : -1];

/* Index im Heap, gleich gesperrt zurueck; ReleaseIndex loest.
 * HF_SWAPABLE: auslagerbar, solange nicht gesperrt.
 * Nullinitialisiert (count ab 0). 0 heisst kein Speicher. */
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

/* Kette ablaufen, pruefen, Index fuellen; erst bei OK wird
 * gelesen oder freigegeben. Geprueft: Hoechstzahl, kein Block
 * zweimal (sonst Kreis ohne Ende), Groesse genau eine Seite,
 * userId unsere Kennung oder 0 (warum, steht nirgends; wohl
 * Altbestaende), used 1..4092, ausser zuletzt genau 4092.
 * Sperrfehler ist Lese-, Rest Formatfehler. Nur next/used
 * kopieren, sofort entsperren: nie zwei Seiten gesperrt. */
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

/* Seiten nur ueber den geprueften Index freigeben, damit eine
 * beschaedigte Kette keine fremden Bloecke mitreisst. Auch die
 * halb aufgebaute neue Kette wird so aufgeraeumt: AppendPage
 * traegt jede Seite sofort ein, auch die Abbruch-Seite. */
static void FreePages(VMFileHandle file, const SaveIndex *indexP)
{
    word i;

    /* Use the validated index, never follow pointers while freeing pages. */
    for (i = 0; i < indexP->count; ++i)
        VMFree(file, indexP->page[i].block);
}

/* Leere Seite ans Kettenende haengen: erst anlegen und in den
 * Index eintragen (damit FreePages sie im Fehlerfall findet),
 * dann nullen, dann die Vorgaengerseite auf sie zeigen lassen.
 * Die erste Seite hat keinen Vorgaenger; auf sie zeigt spaeter
 * der Map-Block, aber erst nach erfolgreichem Speichern. */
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

/* Schreib-Rueckruf: Engine-Stuecke beliebiger Laenge werden
 * seitenweise verpackt, bei voller Seite kommt eine neue dazu.
 * used steht im Index und im Seitenkopf (Datei), VMDirty meldet
 * die Aenderung. Nach dem ersten Fehler schreibt die Engine ins
 * Leere, die halbe Kette wird verworfen. */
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

/* Lese-Rueckruf: Mehr als remaining wird sofort abgewiesen.
 * Seitenkopf noch einmal gegen den Index pruefen (used,
 * Nachfolger), falls sich seit IndexChain etwas geaendert
 * haette. false heisst: Strom zu Ende oder kaputt. */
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

/* Speichern (Einstieg aus puzzle.goc): vorhandene Kette erst
 * indizieren und pruefen (beschaedigt heisst Abbruch, bevor
 * etwas angefasst wird), neuen Strom in eine frische Kette
 * daneben schreiben, erst bei Erfolg Map-Block umhaengen und
 * alte Kette freigeben. Leerer Strom gilt als Fehler. */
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

/* Laden: ohne Map-Block nichts zu laden. Kette pruefen,
 * Gesamtlaenge aufsummieren, Strom der Engine uebergeben. Ihr
 * Fehlertext geht ueber engineErrorP hinaus; unser Ergebnis
 * wird Formatfehler, falls der Strom fehlerfrei lief. */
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

/* Ergebnis als GEOS-Dateifehler fuer die Dokumentklasse. Die
 * 1-MB-Grenze zaehlt dort als Speichermangel, die Meldung unten
 * nennt dem Benutzer trotzdem den genaueren Grund. */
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

/* Benutzertext, wenn die Engine keinen eigenen Fehlertext hat.
 * Formatfehler ist der Auffangfall am Ende. */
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
