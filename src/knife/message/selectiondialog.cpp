#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/selectiondialog.h"

// Functions in this file (original names from the debug build):
//   Knife_Message_selectionDialog_clear (0x020a1a1c, C++ symbol _Z35Knife_Message_selectionDialog_clearPv, declared in functions.h), selectionDialog::initWithMsgScrn (0x020a1a30)

extern "C" void SoundReq(u32 sound);
extern u8 pauseDialogBuffer[];

// Knife_Message_selectionDialog_clear (0x020a1a1c, C++ symbol _Z35Knife_Message_selectionDialog_clearPv, declared in functions.h): clears 0x7c bytes at a
void Knife_Message_selectionDialog_clear(void *a) {
    MI_CpuFill8(a, 0, 0x7c);
}

// selectionDialog::initWithMsgScrn(KNIFE_MSGSCRN const*) (0x0209a1a30): resets the state and copies the message screen
void Knife_Message_selectionDialog_initWithMsgScrn(void *a, const void *msgScrn) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->msgId = 0;
    self->state = 2;
    self->widthCells = 1;
    self->heightCells = 1;
    self->timer = 0;
    self->speed = 0x200;
    self->fillColor = 0;
    self->initialSelection = 0;
    self->highlightPalette = 0;
    Knife_Message_MessageSelect_init(self);
    MIi_CpuCopy32(msgScrn, self->msgScrn, 0x38);
}
