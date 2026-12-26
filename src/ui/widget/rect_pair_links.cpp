#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/res_player_pool.h"

// ScrollIndicator_setup(self, holder, owner, pos, value, offset, widths) (0x020b87b4, provisional name): creates two
// UIStatic children (UIStatic_create) with the position (0, 0) and the size (0xd, 8), gives each the value of
// ResPlayerPool_add (owner, widths[i]), sets the group items from pos and the size (0xd, value), calls
// ScrollIndicator_setHeight with value, stores offset at +0x1c and 8 into both halfwords at +0x20
void ScrollIndicator_setup(ScrollIndicator *self, void *holder, void *owner, s16 *pos, s16 value, s16 offset,
                                   const u16 *widths) {
    void *items[2];
    s16 childPos[2];
    s16 childSize[2];
    s16 groupPos[2];
    s16 groupSize[2];
    void *child;
    s32 geomValue;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        child = UIStatic_create(holder);
        childSize[0] = 0xd;
        childSize[1] = 8;
        childPos[0] = 0;
        childPos[1] = 0;
        geomValue = ResPlayerPool_add(owner, widths[i]);
        UIStatic_setup(child, childPos, childSize, geomValue);
        items[i] = child;
    }
    groupSize[0] = 0xd;
    groupSize[1] = value;
    groupPos[0] = pos[0];
    groupPos[1] = pos[1];
    UIPanel_setChildren(self, holder, items, 2, groupPos, groupSize);
    ScrollIndicator_setHeight(self, value);
    self->viewHeight = offset;
    for (j = 0; j < 2; j++) {
        self->unk_20[j] = 8;
    }
}
