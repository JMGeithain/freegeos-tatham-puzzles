#ifndef PUZZLES_LOWMEM_TELEMETRY_H
#define PUZZLES_LOWMEM_TELEMETRY_H

#include <geos.h>

/* Test-only counters for locked engine arenas, not the entire GEOS heap. */
typedef struct {
    dword liveBytes;
    dword peakBytes;
    dword allocations;
    dword releases;
    word liveHandles;
    word peakHandles;
} LowMemStats;

void _pascal LowMemGetStats(LowMemStats *statsP);
void _pascal LowMemResetPeaks(void);

#endif
