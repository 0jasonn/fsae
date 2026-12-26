#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/knife_message.h"

// Unnamed stubs (owner not identified): empty slots or a single store, dsd names kept.

void Knife_Message_TextRender_setOffsetY(void *self, u8 value) {
    *((u8 *)self + 0x77) = value;
}

void Knife_Message_TextRender_setLineHeight(void *self, u8 value) {
    *((u8 *)self + 0x76) = value;
}

