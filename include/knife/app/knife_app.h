#ifndef KNIFE_APP_KNIFE_APP_H
#define KNIFE_APP_KNIFE_APP_H

#include "types.h"
#include "knife/app/knife_hud.h"
#include "knife/comm/knife_comm_icon.h"
#include "knife/message/tcl_text.h"
#include "knife/message/knife_message.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/textrender.h"

extern u8 wirelessShutdownPending[];

// KnifeApp: the application object. Its first word is the heap pointer of the GzAllocator that init sets up. Built by
// KnifeApp_getInstance, which constructs the members in place.
class KnifeApp {
public:
    void init(void);

    /* 000 */ void *heap;
    /* 004 */ WirelessIcon wirelessIcon;
    /* 020 */ NNSG2dFont font;
    /* 028 */ u8 unk_028[8];
    /* 030 */ void *messageData;              // the message file (KnifeApp_TextTokenizer_initWithData)
    /* 034 */ void *screenTokenPool;             // 0x400 bytes for screenTokenizer
    /* 038 */ void *messageTokenPool;         // 0x1000 bytes for messageTokenizer
    /* 03c */ void *telopTokenPool;           // 0x400 bytes for telopTokenizer
    /* 040 */ u32 messageDataSize;
    /* 044 */ Knife::Message::TextTokenizer messageTokenizer; // message box, manual and staff roll
    /* 080 */ KnifeTextRender textRender;
    /* 108 */ Knife::Message::MessageTextRender messageRender;
    /* 144 */ Knife::Message::MessageTextRender telopRender;
    /* 180 */ Knife::Message::TextTokenizer telopTokenizer;
    /* 1bc */ Knife::Message::TextTokenizer screenTokenizer; // dialogs and screen texts
    /* 1f8 */ Knife::Hud::HudManager hud;
    /* 4b0 */ u16 saveBuffer[0x400];          // image of the save file (game/backup*.cpp)
    /* cb0 */ u8 stageCursor;                 // cursor index of the stage select
};

extern "C" {
// Sub-object calls used by the KnifeApp destructor (dsd names)
Knife::Hud::HudManager *Knife_Hud_HudManager_dtor_HudManager_09e004(Knife::Hud::HudManager *self);
void Knife_Comm_WirelessIcon_nop(void *member);
void KnifeApp_loadFont(void *app); // reads the font file
NNSG2dFont *KnifeApp_getFont(void *app); // the font of the texts (KnifeApp::font)
// KnifeApp::getZelmapResource(unsigned long) (plain name in symbols.txt). The first argument is the KnifeApp instance.
u32 KnifeApp_getZelmapResource(void *app, u32 id);
s32 KnifeApp_getCurrentLanguage(void *app);
void KnifeApp_loadAllResource(void *self);
}

#endif
