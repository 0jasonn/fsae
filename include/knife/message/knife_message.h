#ifndef KNIFE_MESSAGE_KNIFE_MESSAGE_H
#define KNIFE_MESSAGE_KNIFE_MESSAGE_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"

namespace Knife {
namespace Message {

// Voice of a speech tag (values not known yet)
typedef enum Voice { VOICE_0, VOICE_1, VOICE_2, VOICE_3 } Voice;

// Language of the message text (values not known yet; the game-over character table is indexed by 5 to 7)
typedef enum Language { LANGUAGE_0, LANGUAGE_1, LANGUAGE_2, LANGUAGE_3, LANGUAGE_4, LANGUAGE_5, LANGUAGE_6, LANGUAGE_7 } Language;

// Scene block pointed to by MessageTextRender::sceneInfo (+0x38). Only the bytes the tag handlers use are named.
typedef struct MessageSceneInfo {
    u8 unk_00[0x0d];
    u8 voice;      // 0x0d: voice set by the speech tag
    u8 unk_0e[0x25 - 0x0e];
    u8 mode25;     // 0x25: 2 keeps a waiting message from closing in two steps
    u8 unk_26[0xd1 - 0x26];
    u8 waitMode;   // 0xd1: set to 2 or 6 by the sync tag and at the end of the message
    u8 unk_d2[0xd6 - 0xd2];
    u8 waitFlag;   // 0xd6: set by the wait tag when the value is 0xff
    u8 unk_d7;
    u8 colorReset; // 0xd8: cleared by the colour tag
    u8 unk_d9[3];
    u8 field_dc;   // 0xdc
    u8 waitCount;  // 0xdd: value of the wait tag
} MessageSceneInfo;

// Text renderer of the message window (Knife::Message::MessageTextRender). Only the fields the
// functions matched so far use are named; the rest is kept as bytes.
class MessageTextRender {
public:
    void clearCanvasLine(s32 line, s32 lines, s32 color);
    void setField34(u8 value);
    void setField35(u8 value);
    void clearField36(void);
    u8 getField36(void) const;
    void setSceneInfo(void *info);
    void setOffset(s32 x, s32 y); // (long, long): knife_msgLineChange passes the smulbb product without truncation
    void setSceneField_dc(u8 value);
    void onReadWaitTag(int value);
    void onReadBlankTag(int value);
    void onReadSelectTag(void);
    void onReadTextSETag(Voice voice);

    u8 unk_00[0x04];
    s16 offsetX;   // 0x04
    s16 offsetY;   // 0x06
    u8 unk_08[0x04];
    NNSG2dCharCanvas canvas; // 0x0c: the text canvas (pBits, width and height in cells, colour depth)
    u8 unk_24[0x34 - 0x24];
    s8 field34; // read with ldrsb
    u8 field35;
    u8 field36;
    u8 unk_37;
    MessageSceneInfo *sceneInfo; // 0x38
};

}
}

extern "C" {
void Knife_Message_KnifeInfoGetter_noop(void *a);
void Knife_Message_MessageTextRender_initWithCanvas(void *self, void *a, void *b, u16 c, u32 d, u32 e, u32 f, u32 g);
void Knife_Message_MessageTextRender_onReadNop(void *a);
void Knife_Message_MessageTextRender_onReadSyncTag(Knife::Message::MessageTextRender *self);
extern u8 data_0217d350[]; // select and sync state: 1 while a message waits for the window to close, 2 after it
void func_020a0dc0(void);
void func_020a0dc4(void);
void func_020a0dc8(void);
void func_020a0ed4(void);
void func_020a0ed8(void);
void func_020a1100(void *self, u8 value);
void func_020a1108(void *self, u8 value);
void func_020a1330(void);
void func_020a1334(void);
void func_020a1338(void);
void func_020a133c(void);
void func_020a1600(void);
void func_020a1604(void);
void func_020a1608(void);
void func_020a160c(void);
void func_020a1610(void);
void func_020a237c(void);
void func_020a2380(void);
void func_020a2384(void);
void func_020a2388(void);
void func_020a238c(void);
void func_020a2390(void);
void func_020a2394(void);
void func_020a2398(void);
void func_020a239c(void);
void func_020a23a0(void);
void func_020a23a4(void);
void func_020a23a8(void);
void func_020a23ac(void);
void func_020a23b0(void);
void func_020a23b4(void);
void func_020a23b8(void);
}

extern "C" void Knife_Message_MessageTextRender_changePalette(Knife::Message::MessageTextRender *self, u8 palette); // 0x020a0dfc

#endif
