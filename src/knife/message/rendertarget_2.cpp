#include "engine/functions.h"
#include "global.h"
#include "knife/message/pictogram_noop_api.h"
#include "knife/message/rtinfo.h"
#include "knife/message/rendertarget_api.h"
#include "sdk/runtime/cxx_exception.h"

// Functions in this file (original names from the debug build):
//   GetRenderTarget(int) (0x020a2efc)


// RenderTarget::GetRenderTarget(int) (0x020a2efc): the entry of the pool, or NULL while the pool is empty
extern "C" void *Knife_Message_GetRenderTarget(s32 index);
void *Knife_Message_GetRenderTarget(s32 index) {
    Knife::Message::RenderTarget *base = exTextState.targets;

    if (base == NULL) {
        return NULL;
    }
    return base + index;
}
