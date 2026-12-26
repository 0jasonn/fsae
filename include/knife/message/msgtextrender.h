#ifndef KNIFE_MESSAGE_MSGTEXTRENDER_H
#define KNIFE_MESSAGE_MSGTEXTRENDER_H

#include "engine/functions.h"
#include "engine/player.h"
#include "knife/message/icon_canvas.h"
// knife_message.h and text_tokenizer.h both define the Voice and Language enums; rename the first copy locally
#define Voice KnifeMessageVoice
#define Language KnifeMessageLanguage
#define VOICE_0 KM_VOICE_0
#define VOICE_1 KM_VOICE_1
#define VOICE_2 KM_VOICE_2
#define VOICE_3 KM_VOICE_3
#define LANGUAGE_0 KM_LANGUAGE_0
#define LANGUAGE_1 KM_LANGUAGE_1
#define LANGUAGE_2 KM_LANGUAGE_2
#define LANGUAGE_3 KM_LANGUAGE_3
#define LANGUAGE_4 KM_LANGUAGE_4
#define LANGUAGE_5 KM_LANGUAGE_5
#define LANGUAGE_6 KM_LANGUAGE_6
#define LANGUAGE_7 KM_LANGUAGE_7
#include "knife/message/knife_message.h"
#undef Voice
#undef Language
#undef VOICE_0
#undef VOICE_1
#undef VOICE_2
#undef VOICE_3
#undef LANGUAGE_0
#undef LANGUAGE_1
#undef LANGUAGE_2
#undef LANGUAGE_3
#undef LANGUAGE_4
#undef LANGUAGE_5
#undef LANGUAGE_6
#undef LANGUAGE_7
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
