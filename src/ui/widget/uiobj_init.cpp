#include "engine/functions.h"
#include "ui/widget/uiobj_init.h"

// Obj_initVtableC (0x020b7218): initialises the 0x108-byte embedded object, installing the vtable of arcResourceAccessorVtable.

extern u8 arcResourceAccessorVtable[];

typedef struct ObjC {
    void *vtable;      // 0x00
    u8 unk_04[0x100 - 0x04];
    u16 unk_100;       // 0x100
    u16 unk_102;       // 0x102
    u8 unk_104;        // 0x104
} ObjC;

void *Obj_initVtableC(void *selfv) {
    ObjC *self = (ObjC *)selfv;

    Obj_initVtableB(self);
    self->vtable = arcResourceAccessorVtable;
    self->unk_102 = 0;
    self->unk_104 = 0;
    return self;
}
