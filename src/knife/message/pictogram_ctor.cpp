#include "engine/functions.h"
#include "global.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/rendertarget.h"

// Functions in this file (invented name, the debug build has none):
//   Knife_Message_RenderTarget_RenderTarget: RenderTarget constructor


// RenderTarget::RenderTarget() (0x020a4ad8): sets the vtable and marks the target as not in use
void *Knife_Message_RenderTarget_RenderTarget(void *selfv) {
    Knife::Message::RenderTarget *self = (Knife::Message::RenderTarget *)selfv;
    self->vtbl = Knife_Message_RenderTarget_vtable;
    self->initialized = 0;
    return self;
}
