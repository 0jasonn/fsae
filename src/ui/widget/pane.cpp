#include "engine/functions.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/pane.h"
#include "ui/widget/page.h"

// ntmv::m2d::Pane, the base class of the panes: construction, the child list, and the functions that walk the tree.
// (Provisional function names.)

extern "C" {
void Pane_clearLinks(Pane *self);
void **Pane_allocPtrArray(void *owner, s32 count);
void Pane_freeBlock(void *heap, void *block);
}

using ntmv::m2d::PaneClassInfo;

// Pane has no parent class.
const PaneClassInfo Pane::classInfo(NULL);

// Constructor for the derived classes (0x020b5578): takes position and size from spec
Pane *Pane_init(Pane *self, const PaneSpec *spec, const PaneCtx *ctx) {
    *(void **)self = &_ZTVN4ntmv3m2d4PaneE[2];
    self->posX = 0;
    self->posY = 0;
    self->ofsX = 0;
    self->ofsY = 0;
    self->sizeX = 0;
    self->sizeY = 0;
    Pane_clearLinks(self);
    self->posX = spec->x;
    self->posY = spec->y;
    self->sizeX = spec->w;
    self->sizeY = spec->h;
    return self;
}

// Constructor of a plain Pane (0x020b55d8): the same code
Pane *Pane_initFromSpec(Pane *self, const PaneSpec *spec, void *ctx) {
    *(void **)self = &_ZTVN4ntmv3m2d4PaneE[2];
    self->posX = 0;
    self->posY = 0;
    self->ofsX = 0;
    self->ofsY = 0;
    self->sizeX = 0;
    self->sizeY = 0;
    Pane_clearLinks(self);
    self->posX = spec->x;
    self->posY = spec->y;
    self->sizeX = spec->w;
    self->sizeY = spec->h;
    return self;
}

// Clears the parent, the child array, the counts and flag 0x1c (0x020b5638).
void Pane_clearLinks(Pane *self) {
    self->flag1c = 0;
    self->parent = NULL;
    self->children = NULL;
    self->childCount = 0;
    self->childCapacity = 0;
}

// Releases every child, then the child array (0x020b5654).
void Pane::release(void *heap) {
    s32 i;

    for (i = 0; i < childCount; i++) {
        Page_releasePane(heap, children[i]);
    }
    Pane_freeBlock(heap, children);
}

// Frees the block through the allocator, when it is not NULL (0x020b56a0).
void Pane_freeBlock(void *heap, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)heap, block);
}

// Allocates the child array (0x020b56b8).
void Pane_allocChildren(Pane *self, void *owner, s32 capacity) {
    self->children = (Pane **)Pane_allocPtrArray(owner, capacity);
    self->childCapacity = capacity;
}

// Allocates count pointers (at least one) from the allocator of owner and clears them (0x020b56dc). Returns NULL when the
// allocation fails.
void **Pane_allocPtrArray(void *owner, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)NNS_FndAllocFromAllocator(*(void **)owner, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}

// Stores child at the end of the child array (0x020b5728).
void Pane_appendChild(Pane *self, Pane *child) {
    u16 index;

    index = self->childCount;
    self->childCount = index + 1;
    self->children[index] = child;
    child->parent = self;
}

// Places a pane at pos, then its children relative to it (0x020b5744).
void Pane_setOffsetTree(Pane *self, void *ctx, s16 *pos) {
    s16 delta[2];
    s16 childPos[2];
    s32 i;

    delta[0] = pos[0];
    delta[1] = pos[1];
    self->setOffset(ctx, delta);
    for (i = 0; i < self->childCount; i++) {
        childPos[0] = self->ofsX;
        childPos[1] = self->ofsY;
        Pane_setOffsetTree(self->children[i], ctx, childPos);
    }
}

// The offset becomes the position plus pos (0x020b57c8).
void Pane::setOffset(void *ctx, s16 *pos) {
    s16 dx;
    s16 dy;

    ofsX = posX;
    ofsY = posY;
    dx = pos[0];
    dy = pos[1];
    ofsX = posX + dx;
    ofsY = posY + dy;
}

// Draws a pane, then its children (0x020b57f4).
void Pane_visitTree(Pane *self, void *buffer) {
    s32 i;

    self->visit(buffer);
    for (i = 0; i < self->childCount; i++) {
        Pane_visitTree(self->children[i], buffer);
    }
}

// A plain pane draws nothing (0x020b5840).
void Pane::visit(void *buffer) {
}

// (0x020b5844)
const PaneClassInfo *Pane::getClassInfo() const {
    return &classInfo;
}
