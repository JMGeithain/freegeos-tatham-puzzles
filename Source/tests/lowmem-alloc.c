/* Test-only telemetry around the unchanged production arena allocator. */
#include <geos.h>
#include <heap.h>
#include "lowmem.h"

static LowMemStats lowMemStats;

static MemHandle _pascal LowMemAlloc(word bytes, HeapFlags flags,
                                     HeapAllocFlags allocFlags)
{
    MemHandle arenaH;
    word actualBytes;

    arenaH = MemAlloc(bytes, flags, allocFlags);
    if (arenaH) {
        actualBytes = MemGetInfo(arenaH, MGIT_SIZE);
        lowMemStats.liveBytes += actualBytes;
        if (lowMemStats.liveBytes > lowMemStats.peakBytes)
            lowMemStats.peakBytes = lowMemStats.liveBytes;
        ++lowMemStats.liveHandles;
        if (lowMemStats.liveHandles > lowMemStats.peakHandles)
            lowMemStats.peakHandles = lowMemStats.liveHandles;
        ++lowMemStats.allocations;
    }
    return arenaH;
}

static void _pascal LowMemFree(MemHandle arenaH)
{
    lowMemStats.liveBytes -= MemGetInfo(arenaH, MGIT_SIZE);
    --lowMemStats.liveHandles;
    ++lowMemStats.releases;
    MemFree(arenaH);
}

void _pascal LowMemGetStats(LowMemStats *statsP)
{
    *statsP = lowMemStats;
}

void _pascal LowMemResetPeaks(void)
{
    lowMemStats.peakBytes = lowMemStats.liveBytes;
    lowMemStats.peakHandles = lowMemStats.liveHandles;
}

/* The headers above are already guarded before these call-site adapters. */
#define MemAlloc LowMemAlloc
#define MemFree LowMemFree
#include "../geos/alloc.c"
#undef MemAlloc
#undef MemFree
