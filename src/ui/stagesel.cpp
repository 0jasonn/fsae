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

// Shared object pointer table (data_02171d58); only the pointers used by the stage select code are named
typedef struct SselObjTable {
    /* 00 */ u8 unk_00[8];
    /* 08 */ Entity *unk_08;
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

extern SselDialogParams data_02116720;

extern const SselDialogRow data_020dc6bc[];
extern const u8 data_02116754[];

extern u8 data_02171d7c[];
extern u8 data_0211678c[];

extern SselObjTable data_02171d58;
extern const VoidFunc data_02116728[];
extern u8 data_020dc668[];
extern Entity *data_02171e1c;

extern u32 data_02134900;

// Leaves the stage select screen once no blend fade is running: resets the display and the object work pool
void sr_exit(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    data_021355a0[0] = 0;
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

    data_02116720.unk_44 = 0x1001;
    data_02116720.bgVramBase = 0x06000000;
    data_02116720.msgScrn = (u8 *)KnifeApp_getInstance() + 0x1bc;
    MI_CpuCopy(data_02116754, msgScreen, 0x38);
    msgScreen[0x12] = 0x17;
    *(u32 *)(msgScreen + 0xc) = 0;
    palette = (u16 *)0x05000000;
    switch (data_020dc6bc[index].layout >> 4) {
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
    knife_MakeMsgScreen(data_020dc6bc[index].msgIndex, msgScreen);
    SoundReq(data_020dc6bc[index].sfxId);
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
    data_02116720.unk_7c = 0x1091;
    data_02116720.dialogBuffer = pauseDialogBuffer;
    data_02116720.msgScrnPause = (u8 *)KnifeApp_getInstance() + 0x1bc;
    data_02116720.unk_7e = 0x17;
    layoutBase = 0xe5f;
    data_02116720.unk_78 = 0;
    palette = (u16 *)0x05000000;
    palette[0x46] = layoutBase;
    palette[0x47] = layoutBase + 0xa0;
    palette[0x48] = layoutBase + 0x140;
    palette[0x4f] = layoutBase - 0x1fc;
    Knife_Message_selectionDialog_initWithMsgScrn(data_02171d7c, data_0211678c);
    data_02171d7c[0x6a] = 4;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
        Knife_Message_selectionDialog_setVisible(data_02171d7c, 0);
    } else {
        Knife_Message_selectionDialog_setVisible(data_02171d7c, 1);
    }
    Knife_Message_selectionDialog_doModal(data_02171d7c, (u16)index, unused, value, 0);
}
