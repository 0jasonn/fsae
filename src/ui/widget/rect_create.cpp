#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_create.h"

extern u8 rectObjLink3Vtable[];

// RectObjLink3_init (0x020b8784)
typedef struct RectObjLink3 {
    void *vtable;      // 0x00
    u8 unk_04[0x16];
    s16 contentHeight;        // 0x1a
    s16 viewHeight;        // 0x1c
    s16 scrollY;        // 0x1e
} RectObjLink3;

void *RectObjLink3_init(RectObjLink3 *self) {
    RectObjLink2_init((void *)self);
    self->vtable = rectObjLink3Vtable;
    self->contentHeight = 0;
    self->viewHeight = 0;
    self->scrollY = 0;
    return self;
}
