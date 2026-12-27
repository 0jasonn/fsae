#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"

#include "engine/map_state.h"
#include "actor/object/zfade.h"

// The window effect of the zelda fade (zfade): its dispatcher.

// Runs the handler of the effect's type.
void zfadeDispatch(Entity *e) {
    zfade_typeHandlers[e->type](e);
}
