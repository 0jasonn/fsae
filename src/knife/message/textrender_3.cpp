#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender.h"

// Functions in this file:
//   TextRender::onReadBlankTag(int) (0x020a15e0), onReadCenterTag (0x020a15f4) (named after its vtable slot, the debug build has no name)

// TextRender::onReadBlankTag(int) (0x020a15e0): moves the start x by the (signed 16-bit) value
void Knife_Message_TextRender_onReadBlankTag(void *a, s32 value) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->startX = self->startX + (s16)value;
}

// TextRender::onReadCenterTag() (0x020a15f4): sets centered to 1
void Knife_Message_TextRender_onReadCenterTag(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centered = 1;
}
