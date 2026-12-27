#ifndef UI_MESSAGE_H
#define UI_MESSAGE_H

#include "engine/entity.h"
#include "types.h"
#include "engine/message_request.h"
#include "knife/message/knifeinfo_api.h"

// Per-state function of the message box (messageStates) and the telop box (telopStates).
// A state returns 0 when it is finished for this frame.
typedef int (*MsgStateFunc)(void);

#include "engine/telop_request.h"

typedef struct TelopDrawBits {
    u8 pos : 5;
    u8 rest : 3;
} TelopDrawBits;

// One window slot (8 bytes): the telop and message boxes each have a primary and a secondary array of two
typedef struct WindowSlot {
    /* 00 */ u8 unk_00;
    /* 01 */ u8 active;
    /* 02 */ u8 unk_02;
    /* 03 */ u8 unk_03;
    /* 04 */ u8 tileX;
    /* 05 */ u8 tileY;
    /* 06 */ u8 width;
    /* 07 */ u8 height;
} WindowSlot;

// Message box (messageBox) and telop box (telopBox), both 0xe8 bytes with the same layout
// Original name Knife::Message::KNIFE_MSGSYS. The renderer is defined in knife/message/knife_message.h,
// the tokenizer in knife/message/text_tokenizer.h.
namespace Knife {
namespace Message {
class TextTokenizer;
class MessageTextRender;

typedef struct KNIFE_MSGSYS {
    /* 00 */ MessageTextRender *renderer;
    /* 04 */ TextTokenizer *tokenizer;
    /* 08 */ const void *appInfo; // IAppInfoGetter passed to the tokenizer
    // +0x0c..+0x24 is a copy of the 0x18-byte request (tlpInit copies telopRequest here; same layout as TelopWork and
    // MessageRequestWork).
    /* 0c */ u8 windowPhase; // window opening progress, compared with 1 and 6 in Message (guess)
    /* 0d */ u8 voice;
    /* 0e */ union {
        u8 layoutFlags; // 1 after msgInit/tlpInit
        struct {
            u8 speedSetting : 4; // text speed, indexes the step table textSpeedStepTable
            u8 frameBank : 2;    // bank passed to Knife_msgFrameDma
            u8 slotBank : 2;     // window slot bank
        };
    };
    /* 0f */ u8 originBits; // low 5 bits: tile origin x of the window
    /* 10 */ union {
        u8 drawFlags; // low 5 bits set to 0x18 by tlpInit
        TelopDrawBits draw;
    };
    /* 11 */ u8 sizeBits;   // low 5 bits: width step, bits 5-7: height step
    /* 12 */ u16 msgId;     // text id of the message
    /* 14 */ s32 params[4]; // values of the variables in the text (KnifeInfoGetter_getVariable)
    /* 24 */ u8 datRead;  // message data block given to Knife_MsgReadPtrFromID, which sets this to 1 and datId to the id
    /* 25 */ u8 openMode; // 2 while the message box is closing
    /* 26 */ u16 datId;   // text id stored by Knife_MsgReadPtrFromID
    /* 28 */ u8 unk_28[0x2a - 0x28];
    /* 2a */ u8 unk_2a; // set to 0xa0 by tlpInit
    /* 2b */ u8 textColor; // colour of the drawn text (Knife_palletChange)
    /* 2c */ u8 unk_2c[0x30 - 0x2c];
    /* 30 */ s16 tokenIndex;
    /* 32 */ s16 tokenSub;
    /* 34 */ u8 cellRows[4][0x1e]; // attribute cells of four text rows, 30 bytes each; shifted up by the roll
    /* ac */ u8 lineQueue[4];      // line changes waiting to run; cleared when the window starts closing
    /* b0 */ u8 unk_b0[0xd0 - 0xb0];
    /* d0 */ u8 state;     // index into the state table
    /* d1 */ u8 subState;  // index into the move table msgMoveTable
    /* d2 */ u8 waitTimer; // frames to wait before the state table runs again
    /* d3 */ u8 unk_d3[0xd6 - 0xd3];
    /* d6 */ u8 waitFlag;     // nonzero makes the wait state return early
    /* d7 */ u8 palletBits; // palette bits passed to Knife_palletChange with 0x40
    /* d8 */ u8 savedPalette;    // bit 7: palette to restore after an icon, low 6 bits: that palette (MessageTextRender)
    /* d9 */ u8 isCharDrawn;    // MessageTextRender: 1 after drawing a character, 0 after an icon
    /* da */ s8 moveAccum; // text move accumulator: steps are added until it is positive
    /* db */ u8 unk_db;
    /* dc */ u8 stepTimer; // frames left in the wait state / until the line feed is finished
    /* dd */ u8 waitCount;
    /* de */ s8 voiceTimer;
    /* df */ u8 lineState;
    /* e0 */ u8 lineChangeReq; // set when the line change has to run (knife_msgLineChange)
    /* e1 */ u8 lineIndex; // text line that is being drawn, 0 or 1
    /* e2 */ u8 unk_e2;
    /* e3 */ u8 windowMode;  // 1 while the window opens, 3 while it closes
    /* e4 */ u8 cursorState; // frames the line feed arrow has been shown; bit 4: cursor drawn (dispCursor)
    /* e5 */ s8 sizeStep;    // window size progress 0..8: msgOpen adds 1, msgClose subtracts 1
    /* e6 */ u8 loadedFrameBank;
    /* e7 */ u8 noTelopWait; // nonzero: the wait does not depend on the telop request
} KNIFE_MSGSYS;
} // namespace Message
} // namespace Knife
typedef Knife::Message::KNIFE_MSGSYS KNIFE_MSGSYS;

extern KNIFE_MSGSYS messageBox;
extern KNIFE_MSGSYS telopBox;
// Statics of the message and telop boxes. The parts after the guards are also reached through their own symbols.
typedef struct MessageStatics {
    /* 00 */ u8 windowSerial[2];         // message box, telop box: counts the windows, bit 7 set
    /* 04 */ u32 msgAppInfoGetterGuard;  // bit 0: msgAppInfoGetter is constructed
    /* 08 */ u32 telopAppInfoGetterGuard;
    /* 0c */ KnifeInfoGetter msgAppInfoGetter;
    /* 18 */ KnifeInfoGetter telopAppInfoGetter;
    /* 24 */ WindowSlot msgWindowSlots[2];
} MessageStatics;
extern MessageStatics messageStatics;
extern u8 msgChoiceBlock[];
extern u8 msgChoiceColumns[]; // msgChoiceBlock + 4: column of each choice, through its own symbol
extern u8 msgChoiceRows[]; // msgChoiceBlock + 8: row of each choice, through its own symbol
extern KnifeInfoGetter msgAppInfoGetter;
extern KnifeInfoGetter telopAppInfoGetter;
extern u8 appInfoGetterVtable[];
extern u8 msgCharBuffer[];
extern MsgStateFunc messageStates[];
extern MsgStateFunc telopStates[];
extern VoidFunc msgMoveTable[];
extern WindowSlot telopWindowSlots[];
extern WindowSlot telopDrawnWindowSlots[];
extern WindowSlot msgWindowSlots[];
extern WindowSlot msgDrawnWindowSlots[];
#include "engine/cockpit_state.h"

extern void knife_msgLineChange(KNIFE_MSGSYS *msg, s32 lines);
extern void Knife_msgFrameDma(KNIFE_MSGSYS *msg, u32 bank);
extern void Knife_palletChange(KNIFE_MSGSYS *msg, u8 pallet);

int msgInit(void); // 0x0204a258, original msgInit()

void TelopClose(void);

#endif
