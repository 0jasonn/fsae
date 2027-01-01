#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "game/savemedia.h"
#include "actor/object/set06.h"
#include "actor/object/set11.h"
#include "actor/object/set14.h"
#include "actor/object/block_neta.h"
#include "actor/object/object_handlers.h"
#include "actor/object/zfade.h"
#include "actor/object/set44.h"
#include "actor/object/set45.h"
#include "actor/object/set46.h"
#include "actor/object/ssel_tobira_api.h"
#include "actor/object/set4c.h"
#include "actor/object/set_handlers.h"

// Per-frame update of the set actors.

// File-local fields of the set actors (Entity bytes from 0x7c on).
typedef struct SetMoveVars {
    u8 unk_00[0x7c];
    u32 followFlags; // low 2 bits: player index to follow, bit 7: follow the player
} SetMoveVars;

// Handler of each set object id
static const EntityFunc setMoveTable[] = {
    Set00, Set01, Set02, Set03, set04_typeDispatch, Pot, Set06, Set07, Set08, Set09, Set0a, set0b_dispatch, Set0c,
    set0d_typeDispatch, Set0e, Set0f, Set10, Set11, Set12, Set13, Set14, Set15, Set16, set17_run, Set18, Set19, Set1a,
    Set1b, Set1c, matsuri, block_neta_typeDispatch, Set1f, Set20, Set21, Set22, Set23, Set24, Set25, Set26,
    race_item_dispatch, oplogo_typeDispatch, Set29, Set2a, Set2b, Set2c, Set2d, Set2e, Set2f, Set30, Set31, Set32,
    Set33, Set34, set35, Set36, set37, Set38, Set39, Set3a, zfadeDispatch, Set3c, Set3d, Set3e, Set3f, Set40, Set41,
    Set42, Set43, Set44, Set45, Set46, set47_nop, Set48, Set49, Set4a, Set4b, Set4c, Set4d, Set4e, Set4f, Set50,
    Set51, tame_dispatch, Set53, Set54, Set55, Set56, Set57, Set58, Set59, Set5a, Set5b, Set5c, Set5d, Set5e, Set5f,
    Set60, Set61, gufu_typeDispatch, offsw_main, rr_main, Set65, Set66, Set67, Set68, Set69, Set6a, Set6b,
    subTask_dispatch, NULL, NULL, Set09, Set09, Set09, Set6a, Set16, Set16,
};

// Updates a set actor: set-up in action 0, the handler of its id from setMoveTable, then drawing. Effect type 0x18 with
// bit 7 of followFlags stays above its player.
void SetMove(Entity *e) {
    Entity *player;

    if (e->action == 0) {
        SetInit(e);
    }
    if (e->iframes != 0) {
        e->iframes++;
    }
    setMoveTable[e->objId](e);
    if (e->objId == 0xf && e->type == 0x18 && (VARS(SetMoveVars, e)->followFlags & 0x80) != 0) {
        player = playerWork[VARS(SetMoveVars, e)->followFlags & 3].entity;
        e->x.HALF.HI = player->x.HALF.HI;
        e->y.HALF.HI = player->y.HALF.HI - 0x18;
        e->z.WORD = player->z.WORD;
    }
    DrawEntity(e);
    e->contactFlags &= 0x7f;
}
