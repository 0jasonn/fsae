#ifndef KNIFE_MESSAGE_MSGTEXTRENDER_H
#define KNIFE_MESSAGE_MSGTEXTRENDER_H

#include "engine/functions.h"
#include "engine/player.h"
#include "knife/message/icon_canvas.h"
#include "knife/message/knife_message.h"
#include "knife/message/text_tokenizer.h"
#include "ui/message.h"

typedef struct MsgPictogramTable {
    u16 entry[0x1f];
} MsgPictogramTable;
extern const MsgPictogramTable msgPictogramIconTable;

typedef struct MsgButtonTable {
    u16 entry[14];
} MsgButtonTable;
extern const MsgButtonTable msgButtonIconTable;

extern "C" {
void Knife_Message_MessageTextRender_onReadNewLine(Knife::Message::MessageTextRender *self);
void Knife_Message_MessageTextRender_onReadPlainText(Knife::Message::MessageTextRender *self, const Knife::Message::Text *text);
void Knife_Message_MessageTextRender_onReadPictTag(Knife::Message::MessageTextRender *self, s32 pictogram);
void Knife_Message_MessageTextRender_onReadButtonTag(Knife::Message::MessageTextRender *self, s32 button);
}

extern char msgCanvas_opsTable[]; // glyph drawing table of the renderer
extern const u32 msgVoiceSoundTable[]; // sound request of each voice

#endif
