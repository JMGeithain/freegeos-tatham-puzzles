#ifndef TEST_LOWMEM_HEAP_H
#define TEST_LOWMEM_HEAP_H
#include "geos.h"
#define HF_SHARABLE 0x40
#define HAF_ZERO_INIT 0x80
typedef enum { MGIT_SIZE = 0 } MemGetInfoType;
MemHandle MemAlloc(word bytes, HeapFlags flags, HeapAllocFlags allocFlags);
word MemGetInfo(MemHandle handleH, MemGetInfoType info);
void *MemLock(MemHandle handleH);
void MemUnlock(MemHandle handleH);
void MemFree(MemHandle handleH);
#endif
