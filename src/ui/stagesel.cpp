#include "game/player_flags.h"
#include "engine/functions.h"
#include "engine/disp_reset.h"
#include "engine/misc.h"
#include "game/scene.h"
#include "global.h"
#include "types.h"
#include "ui/stagesel.h"
#include "engine/palette_buff.h"
#include "sdk/mi/mi_memory.h"
#include "engine/local_player_index.h"

// Stage select: sr_exit, stagesel_dialogDisp, stagesel_dialogDelete, ssel_pause_dialogDisp.

// Shared object pointer table (sselObjTable); only the pointers used by the stage select code are named
typedef struct SselObjTable {
    /* 00 */ u8 unk_00[8];
    /* 08 */ Entity *cursor;
    /* 0c */ Entity *unk_0c;
    /* 10 */ u8 unk_10[4];
    /* 14 */ Entity *pleaseWait;
    /* 18 */ u8 unk_18[4];
    /* 1c */ Entity *unk_1c;
} SselObjTable;

// Per-player flags entry (enemyTypeFlags, 8 bytes per player); the header that names it is not included here
typedef struct SselPlayerFlags {
    /* 00 */ u32 flags;
    /* 04 */ u8 unk_04[4];
} SselPlayerFlags;

extern SselDialogParams sselDialogParams;

extern const SselDialogRow sselDialogRows[];
extern const u8 sselDialogMsgScrn[];

extern u8 sselPauseMsgScrn[];

extern SselObjTable sselObjTable;

// Leaves the stage select screen once no blend fade is running: resets the display and the object work pool
void sr_exit(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ObjWorkPoolClear();
    ObjMoveInit();
    EndingFinish();
}

// stagesel_dialogDisp, 0x0207822c: shows message `index` of the stage select dialog: points the dialog parameters at the
// message screen, copies the default message screen description, sets the palette entries of the layout kind (the
// layout's high bits) and builds the message screen; then plays the sound of the entry.
void stagesel_dialogDisp(u8 index, u32 unused) {
    u8 msgScreen[0x38];
    u16 *palette;

    sselDialogParams.charInfo = 0x1001;
    sselDialogParams.bgVramBase = 0x06000000;
    sselDialogParams.msgScrn = (u8 *)KnifeApp_getInstance() + 0x1bc;
    MI_CpuCopy(sselDialogMsgScrn, msgScreen, 0x38);
    msgScreen[0x12] = 0x17;
    *(u32 *)(msgScreen + 0xc) = 0;
    palette = (u16 *)0x05000000;
    switch (sselDialogRows[index].layout >> 4) {
    case 0:
        palette[0x11] = 0xcd0;
        palette[0x12] = 0xcd6;
        palette[0x13] = 0xcfc;
        palette[0x14] = 0xd1f;
        palette[0x15] = 0x2f1f;
        break;
    case 1:
        palette[0x11] = 0x4863;
        palette[0x12] = 0x6524;
        palette[0x13] = 0x7e44;
        palette[0x14] = 0x7f25;
        palette[0x15] = 0x7fb5;
        break;
    case 2:
        palette[0x11] = 0xdc3;
        palette[0x12] = 0xec9;
        palette[0x13] = 0xf6c;
        palette[0x14] = 0xfac;
        palette[0x15] = 0x4ff8;
        break;
    }
    palette[0x1e] = 0x7fff;
    palette[0x1f] = 0xc63;
    knife_MakeMsgScreen(sselDialogRows[index].msgIndex, msgScreen);
    SoundReq(sselDialogRows[index].sfxId);
}

// The callers pass the last two arguments as full words (the definition reads them as bytes).
extern "C" void Knife_Message_selectionDialog_doModal(void *dialog, u16 msgId, s32 a, s32 b, s32 c);

// Closes the stage select dialog: stops the dialog sound and loads the stage select screen data again
void stagesel_dialogDelete(void) {
    if (effectState.dialogSound != 0) {
        effectState.dialogSound = 0;
        SoundReq(0x80050000);
    }
    effectState.dialogShown = 0;
    stagesel_loadsel(0x1c0, 0);
}

// Shows the pause dialog (index, mode value) on the stage select screen
void ssel_pause_dialogDisp(u32 index, s32 unused, u8 value) {
    u16 layoutBase;
    u16 *palette;

    MI_CpuFill(pauseDialogBuffer, 0, 0x800);
    sselDialogParams.pauseCharInfo = 0x1091;
    sselDialogParams.dialogBuffer = pauseDialogBuffer;
    sselDialogParams.msgScrnPause = (u8 *)KnifeApp_getInstance() + 0x1bc;
    sselDialogParams.pauseStyleFlags = 0x17;
    layoutBase = 0xe5f;
    sselDialogParams.unk_78 = 0;
    palette = (u16 *)0x05000000;
    palette[0x46] = layoutBase;
    palette[0x47] = layoutBase + 0xa0;
    palette[0x48] = layoutBase + 0x140;
    palette[0x4f] = layoutBase - 0x1fc;
    Knife_Message_selectionDialog_initWithMsgScrn(sselPauseDialog, sselPauseMsgScrn);
    sselPauseDialog[0x6a] = 4;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
        Knife_Message_selectionDialog_setVisible(sselPauseDialog, 0);
    } else {
        Knife_Message_selectionDialog_setVisible(sselPauseDialog, 1);
    }
    Knife_Message_selectionDialog_doModal(sselPauseDialog, (u16)index, unused, value, 0);
}
