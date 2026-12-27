#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/knife_message.h"
#include "knife/message/textrender.h"


void Knife_Message_TextRender_setOffsetY(KnifeTextRender *self, u8 value) {
    self->offsetY = value;
}

void Knife_Message_TextRender_setLineHeight(KnifeTextRender *self, u8 value) {
    self->lineHeight = value;
}

