#ifndef UI_WIDGET_RECTOBJ_LINK_H
#define UI_WIDGET_RECTOBJ_LINK_H

#include "types.h"
#include "engine/table_set_api.h"

extern "C" {
BOOL RectBufTable_setup(struct RectBufTable *owner, s32 index, s32 x, s32 y);
void RectObjLink_callA(void *self, void *ctx, s32 arg);
}

#endif

