#include "engine/screen_globals.h"
#include "engine/functions.h"
#include "sdk/gx/g2.h"
#include "ui/widget/pane.h"
#include "ui/lobby.h"
#include "game/scene.h"
#include "game/bg_info.h"
#include "game/cockpit_9.h"
#include "knife/comm/msgscrn.h"
#include "knife/message/selectiondialog.h"

// lobby_selection_dialogDisp(unsigned long, long, unsigned char) (0x020b4bf0): sets the palette of the lobby dialog, builds
// the message screen info of the dialog window at the given row of the dialog buffer and opens it as a modal
#pragma opt_propagation off
void lobby_selection_dialogDisp(u32 msgId, s32 index, u8 flag) {
    KnifeMsgScrn info;
    u8 *buffer = pauseDialogBuffer + (index << 6);
    u8 *charBase = (u8 *)G2S_GetBG0CharPtr();
    u16 *pal = (u16 *)0x5000400; // sub BG palette

    pal[0xe1] = 0x4863;
    pal[0xe2] = 0x6524;
    pal[0xe3] = 0x7e44;
    pal[0xe4] = 0x7e44 + 0xe1;
    pal[0xe5] = 0x7fb5;
    pal[0xee] = 0x7fb5 + 0x4a;
    pal[0xef] = 0x4863 - 0x3c00;
    pal[0xb6] = 0xe5f;
    pal[0xb7] = 0xe5f + 0xa0;
    pal[0xb8] = 0xe5f + 0x140;
    pal[0xbf] = 0x4863 - 0x3c00;
    MI_CpuFill(&info, 0, 0x38);
    info.charBase = charBase + 0x400;
    info.styleFlags = 0xe7;
    info.layoutFlags = 0x11;
    info.lineHeight = 2;
    info.screenBuffer = (u16 *)buffer;
    info.charInfo = 0xe020;
    info.paletteSel = 0xf;
    info.unk_15 = 1;
    info.unk_18[0] = 6;
    info.widthPx = 0xf0;
    info.appWork = (u8 *)KnifeApp_getInstance() + 0x1bc;
    Knife_Message_selectionDialog_initWithMsgScrn(pauseDialogWindow, &info);
    pauseDialogWindow[0x6a] = 0xb;
    Knife_Message_selectionDialog_setVisible(pauseDialogWindow, 1);
    Knife_Message_selectionDialog_doModal(pauseDialogWindow, (u16)msgId, index, flag, 1);
    *(u32 *)((u8 *)&data_02181860) = *(u32 *)data_02117e60;
    *(u32 *)data_02117e60 = 0;
}
#pragma opt_propagation reset
