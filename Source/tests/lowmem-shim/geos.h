#ifndef TEST_LOWMEM_GEOS_H
#define TEST_LOWMEM_GEOS_H
#include <stddef.h>
#include <stdint.h>
typedef uint16_t word;
typedef word MemHandle;
typedef uint32_t dword;
typedef uint8_t HeapFlags;
typedef uint8_t HeapAllocFlags;
#define _pascal
word test_segment(const void *ptrP);
#define PtrToSegment(ptrP) test_segment(ptrP)
#endif
