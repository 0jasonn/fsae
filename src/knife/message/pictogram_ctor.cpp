#include "engine/functions.h"
#include "global.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/rendertarget_api.h"

// Functions in this file (invented name, the debug build has none):
//   Knife_Message_RenderTarget_RenderTarget: PictogramRenderer constructor (sets the vtable, clears the flag at +0x1c)


// PictogramRenderer::PictogramRenderer() (0x020a4ad8): sets the vtable and clears the flag at +0x1c
void *Knife_Message_RenderTarget_RenderTarget(void *self) {
    *(void **)self = Knife_Message_RenderTarget_vtable;
    ((u8 *)self)[0x1c] = 0;
    return self;
}
