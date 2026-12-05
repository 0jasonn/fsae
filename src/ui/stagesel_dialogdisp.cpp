#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "global.h"
#include "ui/stagesel.h"

extern SselDialogParams data_02116720;
extern const SselDialogRow data_020dc6bc[];
extern const u8 data_02116754[];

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
