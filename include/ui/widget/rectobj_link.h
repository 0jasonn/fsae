#ifndef UI_WIDGET_RECTOBJ_LINK_H
#define UI_WIDGET_RECTOBJ_LINK_H

#include "types.h"
#include "engine/table_set_api.h"

extern "C" {
BOOL ResPlayerPool_draw(struct ResPlayerPool *owner, s32 index, s32 x, s32 y);
void UIStatic_seek(void *self, void *ctx, s32 arg);
}

#endif
