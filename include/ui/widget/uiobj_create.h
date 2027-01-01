#ifndef UI_WIDGET_UIOBJ_CREATE_H
#define UI_WIDGET_UIOBJ_CREATE_H

// Heap-allocated UI objects: the create helpers that allocate a record from the heap of a holder and initialise it.
// The names are provisional, from the way the helpers allocate and initialise.

#include "types.h"
#include "engine/heap_vcall.h"
#include "engine/resource_accessor.h"

extern "C" {

void *TocChapterList_clear(void *self);

void *ResPlayerPool_create(void *holder);
void *TocChapterList_create(void *holder);
// toc_chapter.cpp
s32 TocChapterList_load(struct TocChapterList *self, const char *name, ntmv::m2d::ResourceAccessor *source,
                        void *holder);
}

#endif
