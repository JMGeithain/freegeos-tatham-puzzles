/* Minimal host-only declarations for testing the actual GEOS arena allocator. */
#ifndef TEST_GEOS_H
#define TEST_GEOS_H
#include <stddef.h>
typedef unsigned short word;
typedef word MemHandle;
word test_segment(const void *p);
#define PtrToSegment(p) test_segment(p)
#endif
