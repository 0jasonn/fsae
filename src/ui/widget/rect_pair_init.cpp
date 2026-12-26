#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_create.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/ui_element.h"

// TODO(headers): this declaration of ObjButton_setup differs from the shared one;
// see the header restructure report.
extern "C" void ObjButton_setup(void *self, s16 *pos, s16 *size, s32 value);
// TODO(headers): this declaration of UIPanel_setChildren differs from the shared one;
// see the header restructure report.
extern "C" void UIPanel_setChildren(void *self, void *holder, void **src, s32 count, s16 *pos, s16 *size);

// rect_pair_init: function ScrollButton_setup (0x020b8440), provisional name.

// Table of two entries (scrollButtonParams): the x position and the halfword w of each child
typedef struct RectPairInitEntry {
    s16 x;             // 0x00
    u16 w;             // 0x02
} RectPairInitEntry;
extern const RectPairInitEntry scrollButtonParams[2];

// ScrollButton_setup(self, holder, owner, pos, value) (0x020b8440, provisional name): creates the two children
// (ObjButton_create), gives each its geometry from scrollButtonParams and the value of ResPlayerPool_add, sets the group items
// from pos and the fixed size 0x65 x 0x14, then stores value at +0x1e
extern "C" void ScrollButton_setup(ScrollButton *self, void *holder, void *owner, s16 *pos, s16 value);
void ScrollButton_setup(ScrollButton *self, void *holder, void *owner, s16 *pos, s16 value) {
    void *items[2];
    s16 childPos[2];
    s16 childSize[2];
    s16 groupPos[2];
    s16 groupSize[2];
    void *child;
    s32 geomValue;
    s32 i;

    for (i = 0; i < 2; i++) {
        child = ObjButton_create(holder);
        childSize[0] = 0x33;
        childSize[1] = 0x14;
        childPos[1] = 0;
        childPos[0] = scrollButtonParams[i].x;
        geomValue = ResPlayerPool_add(owner, scrollButtonParams[i].w);
        ObjButton_setup(child, childPos, childSize, geomValue);
        items[i] = child;
    }
    groupSize[0] = 0x65;
    groupSize[1] = 0x14;
    groupPos[0] = pos[0];
    groupPos[1] = pos[1];
    UIPanel_setChildren(self, holder, items, 2, groupPos, groupSize);
    self->viewHeight = value;
}
