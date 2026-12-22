#ifndef UI_WIDGET_RECT_LINKS_H
#define UI_WIDGET_RECT_LINKS_H

// Declarations used by the implementer F units of the rect family (not in engine/functions.h).

#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/slider_index_api.h"

extern "C" void *RectObjLink_create(void *holder);

extern "C" void RectObjLink_setGeometry(void *self, s16 *pos, s16 *size, s32 value);
extern "C" void RectObjList_setItems(void *self, void *holder, void **src, s32 count, s16 *pos, s16 *size);
extern "C" void RectObjPair_setOffsets(void *self, s32 value);
extern "C" void RectObj_updateHitFlag(void *self, s16 *pos);

extern "C" void *RectObjLink_initCopy(void *self);
extern "C" void *RectObjLink2_initCopy(void *self);

// rect_pair_links: function RectObjPair_initWithLinks (0x020b87b4), provisional name.

// Pair of RectObjList records: the group geometry at +0x4 to +0xa, the items at +0x14 and their count at +0x18, the
// offset at +0x1c and two halfwords at +0x20
typedef struct RectLinkPair {
    void *vtable;      // 0x00
    s16 offsetX;       // 0x04
    s16 offsetY;       // 0x06
    s16 sizeX;         // 0x08
    s16 sizeY;         // 0x0a
    u8 unk_0c[8];      // 0x0c
    void **items;      // 0x14
    u16 count;         // 0x18
    u8 unk_1a[2];      // 0x1a
    s16 offset;        // 0x1c
    s16 unk_1e;        // 0x1e
    s16 unk_20[2];     // 0x20
} RectLinkPair;
extern "C" void RectObjPair_initWithLinks(RectLinkPair *self, void *holder, void *owner, s16 *pos, s16 value, s16 offset,
                                          const u16 *widths);

#endif
