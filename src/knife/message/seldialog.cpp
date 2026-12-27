#include "knife/message/seldialog.h"
#include "knife/message/knife_message.h"
#include "knife/app/knife_app.h"

// Knife::Message::selectionDialog::dispMessage() (0x020a1fbc): shows the message of the dialog. The message screen info of
// the dialog is copied, moved to the middle of the screen (by the size of the choices) and given to the text render of the
// application, which draws the text; then the choice list is set up from the result
void Knife_Message_selectionDialog_dispMessage(void *dialog) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)dialog;
    TextRenderMsgScrn info;
    KnifeApp *app;

    MI_CpuCopy8(self->msgScrn, &info, 0x38);
    if (info.unk_12[1] & 0x10) {
        info.screenBuffer += (0xc - (self->heightCells / 2 + 1)) << 6;
    }
    info.screenBuffer += 0x40;
    info.charInfo += 8;
    if (info.unk_12[1] & 1) {
        knife_GetFontStrWidth_04c2e0(self->msgId, 0, info.appWork);
        info.screenBuffer += (0x10 - self->widthCells / 2) << 1;
        info.widthPx = self->widthCells << 3;
    }
    app = KnifeApp_getInstance();
    Knife_Message_TextRender_setOffsetY(&app->textRender, 2);
    Knife_Message_TextRender_setLineHeight(&app->textRender, 0x10);
    Knife_Message_TextRender_setupCanvas(&app->textRender, &info, self->msgId);
    Knife_Message_TextRender_clearCanvas(&app->textRender, self->fillColor);
    KnifeApp_MessageRequest(KnifeApp_getInstance(), self->msgId, info.appWork, &app->textRender, 0);
    *(u32 *)&self->entryTiles = (u32)app->textRender.screenBuffer;
    Knife_Message_MessageSelect_setup(self, app->textRender.selectCount, app->textRender.selectTable, 1);
    self->selected = self->initialSelection;
}
