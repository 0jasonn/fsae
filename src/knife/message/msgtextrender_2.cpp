#include "knife/message/msgtextrender.h"
#include "knife/app/knife_app.h"


// Knife::Message::MessageTextRender::onReadPlainText(Text const*) (0x020a0640), plain name: draws the first character
// of the text at the current position and advances the position. While the window closes it queues the line changes;
// otherwise a character other than 0x120 plays the sound of the voice once per step.
void Knife_Message_MessageTextRender_onReadPlainText(Knife::Message::MessageTextRender *self, const Knife::Message::Text *text) {
    Knife::Message::Text copy;
    u32 ch;
    NNSG2dFont *font;
    s16 advance;
    KNIFE_MSGSYS *msg;

    copy = *text;
    msg = self->sceneInfo;
    if (msg->savedPalette & 0x80) {
        Knife_palletChange(msg, msg->savedPalette & 0x3f);
        self->sceneInfo->savedPalette = 0;
    }
    ch = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->canvas.operations = (const NNSG2dCharCanvasOps *)msgCanvas_opsTable;
    *(u32 *)(msgSelectState + 4) = self->sceneInfo->textColor;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&self->canvas, font, self->offsetX, self->offsetY + (s8)self->glyphOffsetY, 1, (u16)ch);
    self->textDrawn = 1;
    self->offsetX = self->offsetX + advance;
    msg = self->sceneInfo;
    if (msg->openMode == 2) {
        msg->stepTimer = 0x78;
        self->sceneInfo->lineQueue[0] = 0x5e;
        self->sceneInfo->lineQueue[1] = 0x73;
    } else if (ch != 0x120 && msg->voice != 0 && msg->voiceTimer == 0) {
        msg->voiceTimer = 4;
        SoundReq(msgVoiceSoundTable[self->sceneInfo->voice]);
    }
    self->sceneInfo->isCharDrawn = 1;
}
