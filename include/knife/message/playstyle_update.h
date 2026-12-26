#ifndef KNIFE_MESSAGE_PLAYSTYLE_UPDATE_H
#define KNIFE_MESSAGE_PLAYSTYLE_UPDATE_H

#include "engine/functions.h"
#include "ui/playstyleselui.h"
#include "knife/message/playstyleselui_move.h"
#include "ui/fileselui.h"
#include "ui/widget/uiobject.h"
#include "engine/player.h"
#include "knife/comm/comm.h"
#include "game/keyread.h"


// The two OAM entry indices per list row of playStyleSelUIView_update (rodata playStyleSel_oamRowTable): [row][selected ? 0 : 1]
typedef struct PlayStyleOamRows {
    u8 index[2][2];
} PlayStyleOamRows;

// Screen position of the cursor for each choice (rodata playStyleSel_cursorPosTable, 8 bytes per choice)
typedef struct PlayStyleCursorPos {
    s32 x;
    s32 y;
} PlayStyleCursorPos;

extern const PlayStyleOamRows playStyleSel_oamRowTable;
extern const PlayStyleCursorPos playStyleSel_cursorPosTable[];

void MachiukeStart(void);



#endif
