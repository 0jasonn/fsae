#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"
#include "ui/fileselui_view.h"
#include "ui/modeselui.h"
#include "ui/widget/uiobject.h"

// Functions in this file (plain names from the debug build, C linkage):
//   fileSelUIView_viewDidDisapper (0x020a78f4), fileSelUIView_resetFileTagPos (0x020a7918)

void Knife_Message_CleanupTextRenderer(void); // C++, _Z33Knife_Message_CleanupTextRendererv, 0x020a2d30

// Pointers to the objects of the file select view (8 entries from +0x0c) and the index of the focused one (+0x2c)
typedef struct FileSelUIViewRefs {
    u8 unk_00[0x0c];
    void *objects[8];  // 0x0c
    s8 focus;          // 0x2c
} FileSelUIViewRefs;

// fileSelUIView::viewDidDisapper() (0x020a78f4): calls the virtual slot 4 of the focused object, then cleans up the
// text renderer
void fileSelUIView_viewDidDisapper(void *a) {
    FileSelUIViewRefs *self = (FileSelUIViewRefs *)a;
    void *obj;
    void **vtbl;

    obj = self->objects[self->focus];
    vtbl = *(void ***)obj;
    ((void (*)(void *))vtbl[4])(obj);
    Knife_Message_CleanupTextRenderer();
}

// The two tag objects (indices into fileSelUIObjects) of each of the three file slots (rodata)
typedef struct FileTagSlotPairs {
    u8 slot[3][2];
} FileTagSlotPairs;

extern const FileTagSlotPairs fileSelResetRowIds;

static inline void SetPosNow(UIObject *o, s32 x, s32 y) {
    o->durationFP = 0;
    o->pos.x = x;
    o->pos.y = y;
}

// fileSelUIView::resetFileTagPos(long, long) (0x020a7918): puts the two tag objects of each slot at the slot's position
// moved by (x, y), in 16.12 fixed point, and stops their moves
void fileSelUIView_resetFileTagPos(FileSelUIView *self, s32 x, s32 y) {
    FileTagSlotPairs pairs = fileSelResetRowIds;
    u32 i;

    for (i = 0; i < 3; i++) {
        SetPosNow(&fileSelUIObjects[pairs.slot[i][0]], (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
        SetPosNow(&fileSelUIObjects[pairs.slot[i][1]], (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
    }
}
