#include "global.h"
#include "knife/message/message_classes.h"
#include "knife/message/pictogram.h"
extern "C" s32 Knife_Message_TextRenderer_renderPictogram(Knife::Message::TextRenderer *self, s32 id) {
    const Knife::Message::RenderTarget *target = self->target;
    Knife::Message::PictogramRenderer *renderer = self->pictogramRenderers[target->mode / 5];
    if (!renderer) return -1;
    return renderer->renderPictogram((Knife::Message::PictogramID)id, target->pictogramOffsetX + self->posX,
                                    target->pictogramOffsetY + self->posY, target->pictogramPriority);
}
