#include "engine/functions.h"
#include "ui/widget/res_player_pool.h"
#include "global.h"
#include "types.h"
#include "ui/widget/slider.h"
#include "ui/widget/rect_create.h"
#include "ui/widget/rect_create_2.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/rect_geom_copy_api.h"
#include "ui/widget/rect_links.h"

// Spec record read by Slider_init (the layout of a slider in the UI tables)
typedef struct SliderSpec {
    s16 x;             // 0x00: position of the slider
    s16 y;             // 0x02
    u16 ownerIndex;    // 0x04: cell index of the rows
    u16 valueIndex;    // 0x06: cell index of the second value (0xffff gives -1)
    u16 itemBase;      // 0x08: first cell index of the rows, one more for each row
    s16 itemX;         // 0x0a
    s16 itemW;         // 0x0c
    u16 count;         // 0x0e: the number of visible rows
    u16 extra;         // 0x10: extra child slots
} SliderSpec;

// One of the two arrow buttons: the cell index and the y position
typedef struct SliderArrow {
    u16 cell;
    s16 y;
} SliderArrow;

// The page button (created by RectObjLink_create): slot 4 of its vtable sets its state
struct SliderPageButton {
    virtual void vfunc0();
    virtual void vfunc1();
    virtual void vfunc2();
    virtual void vfunc3();
    virtual void setState(s32 state);
};

extern const SliderArrow sliderArrowParams[2];
extern s16 sliderPageButtonY[2]; // y positions of the two page buttons


// Slider_init (0x020b8f68): places the slider, allocates the child and row arrays, and creates its children: one per
// visible row (plus one), the two arrow buttons and the two page buttons
extern "C" void Slider_init(Slider *self, void *holder, void *owner, s32 value, const SliderSpec *spec) {
    u16 i;
    u16 j;
    void *child;
    s32 cell;
    s32 cell2;
    s16 pos[2];
    s16 size[2];
    s16 posB[2];
    s16 sizeB[2];
    s16 posC[2];
    s16 sizeC[2];
    s16 x;
    s16 y;

    y = spec->y;
    x = spec->x;
    self->posX = x;
    self->posY = y;
    self->sizeX = 0x100;
    self->sizeY = 0xc0;
    self->textSources = value;
    {
        u16 n = spec->count;
        self->step = n;
        n++;
        self->childCount = spec->extra + (u16)(n + 4);
    }
    self->children = (SliderChild **)RectObjList_allocPtrArray(holder, self->childCount);
    self->rows = (SliderChild **)Group_allocU32Array(holder, (u16)(self->step + 1));
    self->rowItems = (s16 *)Group_allocU16Array(holder, (u16)(self->step + 1));
    for (s32 k = 0; k < self->childCount; k++) {
        self->children[k] = NULL;
    }
    for (i = 0; i < (u16)(self->step + 1); i++) {
        u16 index = spec->itemBase + i;

        self->rows[i] = (SliderChild *)RectSlot2_create(holder);
        if (spec->valueIndex == 0xffff) {
            cell2 = -1;
        } else {
            cell2 = ResPlayerPool_add(owner, spec->valueIndex);
        }
        size[0] = spec->itemW;
        size[1] = 0x14;
        pos[0] = spec->itemX;
        pos[1] = i * 0x17;
        RectObjList_setGeometryCopy(self->rows[i], pos, size, ResPlayerPool_add(owner, spec->ownerIndex), cell2,
                                    ResPlayerPool_add(owner, index));
        self->children[4 + i] = self->rows[i];
        self->rowItems[i] = -1;
    }
    for (j = 0; j < 2; j++) {
        child = RectObjList_create(holder);
        sizeB[0] = 0x33;
        sizeB[1] = 0x14;
        posB[0] = spec->itemX;
        posB[1] = sliderArrowParams[j].y;
        cell = ResPlayerPool_add(owner, sliderArrowParams[j].cell);
        RectObjList_setGeometry(child, posB, sizeB, cell);
        self->children[j] = (SliderChild *)child;
    }
    for (j = 0; j < 2; j++) {
        child = RectObjLink_create(holder);
        sizeC[0] = 0xc0;
        sizeC[1] = 0x20;
        posC[0] = -27;
        posC[1] = sliderPageButtonY[j];
        cell = ResPlayerPool_add(owner, 0x27);
        RectObjLink_setGeometry(child, posC, sizeC, cell);
        ((SliderPageButton *)child)->setState(0);
        self->children[2 + j] = (SliderChild *)child;
    }
}
