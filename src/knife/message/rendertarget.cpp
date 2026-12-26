#include "engine/functions.h"
#include "global.h"
#include "knife/message/pictogram_noop_api.h"
#include "knife/message/rendertarget_api.h"
#include "sdk/runtime/cxx_exception.h"

// Functions in this file (original names from the debug build):
//   RenderTarget::~RenderTarget() (0x020a2dd4, base destructor)


// RenderTarget::~RenderTarget() (0x020a2dd4): sets the vtable, finalizes and returns the object
void *Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4(void *self) {
    *(u8 **)self = Knife_Message_RenderTarget_vtable;
    Knife_Message_RenderTarget_finalize(self);
    return self;
}
