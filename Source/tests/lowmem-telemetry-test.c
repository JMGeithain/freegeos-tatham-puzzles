/* Small host check for the optional native telemetry adapters. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "lowmem.h"
#include "lowmem-shim/heap.h"
#include "puzzles.h"

#define TEST_HANDLES 8
#define TEST_BYTES 32800
static unsigned char blocks[TEST_HANDLES][TEST_BYTES];
static word sizes[TEST_HANDLES];
static word locks[TEST_HANDLES];

MemHandle MemAlloc(word bytes, HeapFlags flags, HeapAllocFlags allocFlags)
{
    word i;
    assert(bytes && bytes <= TEST_BYTES);
    assert(flags == HF_SHARABLE && allocFlags == HAF_ZERO_INIT);
    for (i = 1; i < TEST_HANDLES; ++i) {
        if (!sizes[i]) {
            sizes[i] = bytes;
            memset(blocks[i], 0, bytes);
            return i;
        }
    }
    return 0;
}
word MemGetInfo(MemHandle handleH, MemGetInfoType info)
{
    assert(handleH && handleH < TEST_HANDLES && sizes[handleH]);
    assert(info == MGIT_SIZE);
    return sizes[handleH];
}
void *MemLock(MemHandle handleH)
{
    assert(handleH && handleH < TEST_HANDLES && sizes[handleH]);
    ++locks[handleH];
    return blocks[handleH];
}
void MemUnlock(MemHandle handleH)
{
    assert(locks[handleH] == 1);
    --locks[handleH];
}
void MemFree(MemHandle handleH)
{
    assert(sizes[handleH] && !locks[handleH]);
    sizes[handleH] = 0;
}
word test_segment(const void *ptrP)
{
    uintptr_t address;
    word i;
    address = (uintptr_t)ptrP;
    for (i = 1; i < TEST_HANDLES; ++i) {
        if (sizes[i] && address >= (uintptr_t)blocks[i] &&
            address < (uintptr_t)blocks[i] + sizes[i]) return i;
    }
    return 0;
}
void fatal(const char *messageP, ...)
{
    fprintf(stderr, "Unexpected fatal: %s\n", messageP);
    exit(2);
}
int main(void)
{
    LowMemStats stats;
    void *firstP, *secondP, *largeP;
    firstP = smalloc(100);
    secondP = smalloc(200);
    LowMemGetStats(&stats);
    assert(stats.liveBytes == 8192 && stats.peakBytes == 8192);
    assert(stats.liveHandles == 1 && stats.peakHandles == 1);
    assert(stats.allocations == 1 && stats.releases == 0);
    largeP = smalloc(32752);
    LowMemGetStats(&stats);
    assert(stats.liveBytes > 8192 && stats.peakBytes == stats.liveBytes);
    assert(stats.liveHandles == 2 && stats.peakHandles == 2);
    sfree(largeP);
    LowMemGetStats(&stats);
    assert(stats.liveBytes == 8192 && stats.liveHandles == 1);
    assert(stats.peakBytes > stats.liveBytes && stats.peakHandles == 2);
    LowMemResetPeaks();
    LowMemGetStats(&stats);
    assert(stats.peakBytes == 8192 && stats.peakHandles == 1);
    sfree(secondP);
    sfree(firstP);
    LowMemGetStats(&stats);
    assert(!stats.liveBytes && !stats.liveHandles);
    assert(stats.allocations == 2 && stats.releases == 2);
    puts("PASS optional allocator telemetry: arena bytes/handles, peaks, reset and releases");
    return 0;
}
