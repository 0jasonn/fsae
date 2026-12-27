#include "engine/functions.h"
#include "global.h"
#include "game/bg_info.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/dialog_block.h"
#include "knife/subtask/subtask_dialog.h"
#include "sdk/gx/g2.h"
#include "knife/app/knife_app.h"

// subtask_dialogCreate (0x020ac038, provisional name): shows the dialog id. The message is drawn into the screen and character buffers
// (the BG0 ones of the sub screen when NULL), with the palette of the dialog and its sound
void subtask_dialogCreate(s32 id, u32 requestFlags, void *chars, void *screen) {
    u8 *charBase;
    u16 *palette;

    if (chars != NULL) {
        charBase = (u8 *)chars;
        subtaskDialog.charsExternal = 1;
    } else {
        charBase = (u8 *)G2S_GetBG0CharPtr() + 0x400;
        subtaskDialog.charsExternal = 0;
    }
    if (screen != NULL) {
        subtaskDialog.screenExternal = 1;
    } else {
        screen = (void *)G2S_GetBG0ScrPtr();
        subtaskDialog.screenExternal = 0;
    }
    MI_CpuFill(&subtaskDialog.scrn, 0, sizeof(KnifeMsgScrn));
    subtaskDialog.scrn.screenBuffer = (u16 *)screen;
    subtaskDialog.scrn.charBase = charBase;
    subtaskDialog.scrn.charInfo = 0xe020;
    subtaskDialog.scrn.appWork = &KnifeApp_getInstance()->screenTokenizer;
    subtaskDialog.scrn.styleFlags = 0xe7;
    subtaskDialog.scrn.layoutFlags = 0x11;
    subtaskDialog.scrn.unk_15 = 1;
    subtaskDialog.scrn.lineHeight = 2;
    subtaskDialog.scrn.paletteSel = 0xf;
    subtaskDialog.scrn.unk_18[0] = 6;
    subtaskDialog.scrn.unk_18[1] = 0xa;
    subtaskDialog.scrn.unk_18[2] = 0;
    subtaskDialog.scrn.widthPx = 0xf0;
    *(u32 *)&subtaskDialog.scrn.unk_1d[3] = 1;
    subtaskDialog.scrn.requestFlags = requestFlags;
    switch (dialogSpecTable[id].style >> 4) {
    case 0:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0xcd0;
        palette[0xe2] = 0xcd6;
        palette[0xe3] = 0xcfc;
        palette[0xe4] = 0xd1f;
        palette[0xe5] = 0x2f1f;
        palette[0xe9] = 0xc91;
        palette[0xea] = 0xc98;
        palette[0xeb] = 0xc9e;
        break;
    case 1:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0x4863;
        palette[0xe2] = 0x6524;
        palette[0xe3] = 0x7e44;
        palette[0xe4] = 0x7f25;
        palette[0xe5] = 0x7fb5;
        break;
    case 2:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0xdc3;
        palette[0xe2] = 0xec9;
        palette[0xe3] = 0xf6c;
        palette[0xe4] = 0xfac;
        palette[0xe5] = 0x4ff8;
        break;
    }
    palette = (u16 *)0x05000400;
    palette[0xee] = 0x7fff;
    palette[0xef] = 0xc63;
    knife_MakeMsgScreen(dialogSpecTable[id].textId, &subtaskDialog.scrn);
    getDialogXYZWH(&subtaskDialog.tileX, &subtaskDialog.tileY, &subtaskDialog.tileWidth,
                   &subtaskDialog.tileHeight, dialogSpecTable[id].textId, &subtaskDialog.scrn);
    SoundReq(dialogSpecTable[id].sound);
    subtaskDialog.vramSlot = *(u32 *)data_02117e60;
    *(volatile u32 *)data_02117e60 = 0;
    if (subtaskDialog.charsExternal != 0) {
        DC_FlushRange(chars, 0x3000);
        subTaskSendBgChar(0, chars, 0x400, 0x3000);
    }
    if (subtaskDialog.screenExternal != 0) {
        DC_FlushRange(chars, 0x600);
        subTaskSendScr(0, screen, 0, 0x600);
    }
}

// subtask_dialogDelete (0x020ac308): clears the tiles of the dialog rectangle and sends the screen buffer if dirty
void subtask_dialogDelete(void) {
    u16 *screen = subtaskDialog.scrn.screenBuffer;
    u32 y;
    u32 x;

    for (y = 0; y < subtaskDialog.tileHeight; y++) {
        for (x = 0; x < subtaskDialog.tileWidth; x++) {
            screen[(subtaskDialog.tileX + x) + ((subtaskDialog.tileY + y) << 5)] = 0;
        }
    }
    if (subtaskDialog.screenExternal != 0) {
        DC_FlushRange(screen, 0x600);
        subTaskSendScr(0, screen, 0, 0x600);
        subtaskDialog.screenExternal = 0;
    }
    *(u32 *)data_02117e60 = subtaskDialog.vramSlot;
}
