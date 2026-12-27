#include "engine/functions.h"
#include "knife/message/pictogram_init.h"
#include "knife/message/pictogram.h"

extern u8 Knife_Message_PictogramRenderer_vtable[]; // vtable of the global pictogram block

// Static initializer (0x020a4888): sets the vtable, clears the count and the character info table (0x1ec bytes at
// +0x0c) and the used bits (0x10 bytes at +0x1f8). Returns self.
void *Knife_Message_PictogramRenderer_initGlobal(void *selfv) {
    Knife::Message::PictogramRenderer *self = (Knife::Message::PictogramRenderer *)selfv;
    self->vtbl = Knife_Message_PictogramRenderer_vtable;
    self->oam = NULL;
    self->count = 0;
    MI_CpuFill8(&self->charInfo, 0, sizeof(self->charInfo));
    MI_CpuFill8(self->usedBits, 0, sizeof(self->usedBits));
    return self;
}
