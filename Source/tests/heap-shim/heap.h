#ifndef TEST_HEAP_H
#define TEST_HEAP_H
#include "geos.h"
#define HF_SHARABLE 1
#define HAF_ZERO_INIT 2
MemHandle MemAlloc(word bytes, word flags, word allocation_flags);
void *MemLock(MemHandle handle);
void MemUnlock(MemHandle handle);
void MemFree(MemHandle handle);
#endif
