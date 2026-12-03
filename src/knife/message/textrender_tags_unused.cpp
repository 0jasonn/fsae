#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"

// Tag handlers of Knife::Message::TextRenderer that ignore their tag (plain names from the debug build, C linkage; the
// argument is the TextRenderer). Each loads the renderer's counting flag (flag94) and compares it, and the original has
// no branch left: the debug-only action it guarded is compiled out. Plain C++ cannot keep a load and compare whose result
// is unused (every spelling is deleted at -O4), so they are written as instructions, like the thunks that call them.

asm void Knife_Message_TextRenderer_onReadWaitTag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

asm void Knife_Message_TextRenderer_onReadAutoTag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

asm void Knife_Message_TextRenderer_onReadSyncTag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

asm void Knife_Message_TextRenderer_onReadNextTag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

asm void Knife_Message_TextRenderer_onReadSelectTag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

asm void Knife_Message_TextRenderer_onReadTextSETag(Knife::Message::TextRenderer *self) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

