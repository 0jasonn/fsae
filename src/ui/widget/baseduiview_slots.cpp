#include "engine/functions.h"
#include "global.h"
#include "ui/widget/baseduiview.h"

// The empty default slots of the basedUIView vtable (at data_02124b40) and slot 2 of the groupCreateUIView vtable.
// The debug build has no original names for them, so they have plain C linkage.

extern "C" void basedUIView_leave(basedUIView *self);
extern "C" void basedUIView_enter(basedUIView *self);
extern "C" void basedUIView_vfunc2(basedUIView *self);
extern "C" void basedUIView_vfunc1(basedUIView *self);

// groupCreateUIView slot 2 (0x020ac014): empty
void groupCreateUIView_vfunc2(void *self) {
}

// basedUIView default leave (0x020ac018): empty
void basedUIView_leave(basedUIView *self) {
}

// basedUIView default enter (0x020ac01c): empty
void basedUIView_enter(basedUIView *self) {
}

// basedUIView slot 2 (0x020ac020): empty
void basedUIView_vfunc2(basedUIView *self) {
}

// basedUIView slot 1 (0x020ac024): empty
void basedUIView_vfunc1(basedUIView *self) {
}
