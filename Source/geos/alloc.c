/* Locked, coalescing GEOS arenas for the upstream engines' stable pointers. */
/*
 * Lesehilfe: Speicher fuer die Engine. Sie fordert viele
 * kleine Bloecke an und haelt Zeiger darauf fest; GEOS
 * dagegen verschiebt entsperrte Bloecke. Darum liegen die
 * Bloecke in grossen, dauerhaft gesperrten Arenen (je ein
 * GEOS-Block), in denen hier selbst verwaltet wird: freie
 * Bloecke werden geteilt, Nachbarn beim Freigeben
 * zusammengelegt, eine leere Arena geht an GEOS zurueck.
 * Jeder Block traegt einen Kopf (Groesse, frei/belegt)
 * direkt vor den Nutzdaten. Fehler sind fatal (errors.c),
 * weil die Engine mit Fehlschlaegen beim Anfordern nicht
 * rechnet; die Groessenwache in puzzle.goc soll verhindern,
 * dass es so weit kommt.
 */
#include <geos.h>
#include <heap.h>
#include <string.h>
#include "../upstream/puzzles.h"

/* Arena-Mindestgroesse 8 KB, groesster Einzelblock knapp
 * 32 KB: Ein Segment fasst 32768 Byte, Arena- und
 * Blockkopf brauchen zusammen 16 Byte, darum 32752. Woher
 * die 8 KB stammen, ist nicht dokumentiert. */
#define ARENA_BYTES 8192
#define MAX_BLOCK_BYTES 32752

/* Arena-Kopf am Anfang jedes GEOS-Blocks: naechste Arena,
 * eigenes Handle zum Freigeben, Gesamtgroesse und Zahl der
 * belegten Bloecke (live). Bei live gleich 0 wird die
 * Arena zurueckgegeben. */
typedef struct Arena {
    struct Arena *nextP;
    MemHandle handleH;
    word bytes;
    word live;
} Arena;

/* Blockkopf vor jedem Stueck Speicher: Nutzgroesse in
 * Byte (gerade, siehe smalloc) und frei/belegt. Der
 * naechste Block folgt direkt hinter den Nutzdaten. */
typedef struct Block {
    word bytes;
    word free;
} Block;

/* Alle Arenen als einfache Liste, neueste zuerst. */
static Arena *arenasP;

/* Speicher anfordern, immer genullt, weil die Engine
 * sich darauf verlaesst. Ablauf: Groesse auf gerade Byte
 * runden, in allen Arenen den ersten passenden freien
 * Block nehmen (und den Rest abspalten, wenn noch ein
 * Kopf plus 2 Byte uebrig bleiben), sonst eine neue Arena
 * holen, als einen freien Block einrichten und den
 * Aufruf wiederholen. 0 Byte ergibt NULL, ueber der
 * Grenze ist fatal. */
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

/* Speicher freigeben: Arena ueber das Segment des
 * Zeigers finden (jede Arena ist ein eigenes Segment),
 * Block als frei markieren. Wird die Arena leer, wird sie
 * aus der Liste genommen und an GEOS zurueckgegeben; sonst
 * werden benachbarte freie Bloecke zusammengelegt, damit
 * groessere Anforderungen wieder Platz finden. NULL ist
 * erlaubt, ein fremder oder doppelt freigegebener Zeiger
 * ist in diesem Stand fatal. */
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

/* Groesse aendern: 0 gibt frei, NULL fordert neu an,
 * Schrumpfen laesst den Block wie er ist (der Rest bleibt
 * belegt, bis er freigegeben wird). Wachsen fordert neu
 * an, kopiert die alte Groesse und gibt den alten Block
 * frei; der Zeiger kann sich also aendern. */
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

/* Zeichenkette kopieren, Speicher gehoert dem Aufrufer
 * beziehungsweise der Engine und wird mit sfree frei. */
char *dupstr(const char *textP)
{
    char *copyP;
    copyP = smalloc(strlen(textP) + 1);
    strcpy(copyP, textP);
    return copyP;
}
