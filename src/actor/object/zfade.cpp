#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"

// Zelda fade window (module zfade). Address -> name:
//   zfade_init (0x0205b768) and zfade_move (0x0205b800): scratch/agentF/nonmatching/zfade_init.c, zfade_move.c
//   0x0205b988 zfadeDispatch (dsd name zfadeDispatch), dispatches on e->type through zfade_typeHandlers

#include "engine/map_state.h"
#include "actor/object/zfade.h"


void zfadeDispatch(Entity *e) {
    zfade_typeHandlers[e->type](e);
}
