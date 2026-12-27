#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender_setters_api.h"

// Functions in this file (no original names in the debug build, so plain C linkage):
//   Knife_Message_RenderTarget_setPictogramOffset (0x020a4f30), Knife_Message_RenderTarget_setPictogramPriority (0x020a4f3c),
//   Knife_Message_TextRenderer_setMainPictogramRenderer (0x020a510c), Knife_Message_TextRenderer_setSubPictogramRenderer (0x020a5114)

// Pictogram renderer of the main screen (0x020a510c)
void Knife_Message_TextRenderer_setMainPictogramRenderer(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer) {
    self->pictogramRenderers[0] = renderer;
}

// Pictogram renderer of the sub screen (0x020a5114)
void Knife_Message_TextRenderer_setSubPictogramRenderer(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer) {
    self->pictogramRenderers[1] = renderer;
}
