#include "engine/functions.h"

// TODO(headers): this declaration of RectObjLink2_init differs from the shared one; see the header restructure report.
extern "C" void *RectObjLink2_init(void *self);

extern u8 rectHitObjVtable[];

// Initializes a RectObjLink2-derived object with extra hit-testing state.
void *RectHitObj_init(void *self) {
    RectObjLink2_init(self);
    *(void **)self = rectHitObjVtable;
    *(s16 *)((u8 *)self + 0x1a) = -1;
    *(s16 *)((u8 *)self + 0x1c) = 0;
    *(s16 *)((u8 *)self + 0x1e) = 0;
    *(s16 *)((u8 *)self + 0x20) = 0;
    return self;
}
