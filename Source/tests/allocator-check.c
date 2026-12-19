/* Exercises geos/alloc.c unchanged through a simulated handle heap. */
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap-shim/heap.h"
#include "puzzles.h"

#define HANDLES 2048
#define SLOTS 160
struct handle { unsigned char *data; word bytes; int locks; };
static struct handle heap[HANDLES];
static unsigned long live_handles, peak_handles, live_heap, peak_heap;
static uint32_t random_value = 0x34215412;
static unsigned next_value(void)
{
    random_value = random_value * 1664525UL + 1013904223UL;
    return random_value >> 8;
}
MemHandle MemAlloc(word bytes, word flags, word allocation_flags)
{
    word i;
    assert(bytes && flags == HF_SHARABLE && allocation_flags == HAF_ZERO_INIT);
    for (i = 1; i < HANDLES; ++i) {
        if (!heap[i].data) {
            heap[i].data = calloc(1, bytes);
            assert(heap[i].data);
            heap[i].bytes = bytes;
            heap[i].locks = 0;
            if (++live_handles > peak_handles) peak_handles = live_handles;
            live_heap += bytes;
            if (live_heap > peak_heap) peak_heap = live_heap;
            return i;
        }
    }
    return 0;
}
void *MemLock(MemHandle h)
{
    assert(h && h < HANDLES && heap[h].data);
    ++heap[h].locks;
    return heap[h].data;
}
void MemUnlock(MemHandle h)
{
    assert(h && h < HANDLES && heap[h].data && heap[h].locks == 1);
    --heap[h].locks;
}
void MemFree(MemHandle h)
{
    assert(h && h < HANDLES && heap[h].data && !heap[h].locks);
    live_heap -= heap[h].bytes;
    free(heap[h].data);
    heap[h].data = NULL;
    --live_handles;
}
word test_segment(const void *p)
{
    uintptr_t address = (uintptr_t)p;
    word i;
    for (i = 1; i < HANDLES; ++i) {
        if (heap[i].data && address >= (uintptr_t)heap[i].data &&
            address < (uintptr_t)heap[i].data + heap[i].bytes)
            return i;
    }
    return 0;
}
void fatal(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(2);
}
static unsigned char pattern(unsigned slot, unsigned offset)
{
    return (unsigned char)(slot * 37 + offset * 19);
}
static void check(unsigned char *p, unsigned slot, size_t bytes)
{
    size_t j;
    for (j = 0; j < bytes; ++j) assert(p[j] == pattern(slot, (unsigned)j));
}
static void fill(unsigned char *p, unsigned slot, size_t bytes)
{
    size_t j;
    for (j = 0; j < bytes; ++j) p[j] = pattern(slot, (unsigned)j);
}
int main(void)
{
    unsigned char *slots[SLOTS];
    size_t sizes[SLOTS];
    unsigned i, n, iteration, action;
    unsigned char *p;
    size_t size, preserve;
    memset(slots, 0, sizeof(slots));
    memset(sizes, 0, sizeof(sizes));
    assert(smalloc(0) == NULL && srealloc(NULL, 0) == NULL);
    sfree(NULL);
    p = smalloc(32752);
    memset(p, 0x5a, 32752);
    sfree(p);
    assert(!live_handles && !live_heap);
    for (iteration = 0; iteration < 30000; ++iteration) {
        i = next_value() % SLOTS;
        action = next_value() % 3;
        size = (next_value() % 4096) + 1;
        if (!slots[i]) {
            slots[i] = smalloc(size);
            sizes[i] = size;
            fill(slots[i], i, size);
        } else {
            check(slots[i], i, sizes[i]);
            if (action == 0) {
                sfree(slots[i]);
                slots[i] = NULL;
                sizes[i] = 0;
            } else {
                preserve = sizes[i] < size ? sizes[i] : size;
                slots[i] = srealloc(slots[i], size);
                check(slots[i], i, preserve);
                sizes[i] = size;
                fill(slots[i], i, size);
            }
        }
    }
    for (i = 0; i < SLOTS; ++i) {
        if (slots[i]) check(slots[i], i, sizes[i]);
        sfree(slots[i]);
    }
    assert(!live_handles && !live_heap);
    /* Adjacent free blocks must coalesce so a larger allocation reuses
     * the same still-live arena, without acquiring another handle. */
    for (i = 0; i < 5; ++i) slots[i] = smalloc(1000);
    n = (unsigned)live_handles;
    sfree(slots[1]); sfree(slots[2]); sfree(slots[3]);
    p = smalloc(2800);
    assert(live_handles == n);
    sfree(p); sfree(slots[0]); sfree(slots[4]);
    assert(!live_handles && !live_heap);
    p = srealloc(NULL, 100);
    assert(srealloc(p, 0) == NULL && !live_handles);
    printf("PASS native-allocator shim iterations=30000 peak_handles=%lu peak_heap_bytes=%lu final_handles=%lu\n",
           peak_handles, peak_heap, live_handles);
    return 0;
}
