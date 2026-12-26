#ifndef KNIFE_MESSAGE_SELDIALOG_H
#define KNIFE_MESSAGE_SELDIALOG_H

#include "engine/functions.h"
#include "knife/message/selectiondialog.h"
#include "knife/message/textrender_setup.h"

typedef struct SelDialogCharTable {
    u32 v[16];
} SelDialogCharTable;
extern const SelDialogCharTable selectDialog_fillColorTable;

extern "C" {
u32 knife_GetFontStrWidth_04c2e0(s32 msgId, u8 flag, void *work);

void Knife_Message_MessageSelect_setup(void *self, u8 count, const u8 *items, s32 mode);
}

#endif
