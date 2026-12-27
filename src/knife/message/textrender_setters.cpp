#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender_setters_api.h"

// Functions in this file (no original names in the debug build, so plain C linkage):
//   Knife_Message_TextRenderer_setField50_54 (0x020a4f30), Knife_Message_TextRenderer_setField58 (0x020a4f3c),
//   Knife_Message_TextRenderer_setField64 (0x020a510c), Knife_Message_TextRenderer_setField68 (0x020a5114)

// Offset of the pictograms of a render target (0x020a4f30)
void Knife_Message_TextRenderer_setField50_54(Knife::Message::RenderTarget *self, s32 x, s32 y) {
    self->pictogramOffsetX = x;
    self->pictogramOffsetY = y;
}

// Priority of the pictograms of a render target (0x020a4f3c)
void Knife_Message_TextRenderer_setField58(Knife::Message::RenderTarget *self, s32 priority) {
    self->pictogramPriority = priority;
}
