#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "game/savemedia.h"

// Per-frame update of the set actors.

// File-local fields of the set actors (Entity bytes from 0x7c on).
typedef struct SetMoveVars {
    u8 unk_00[0x7c];
    u32 followFlags; // low 2 bits: player index to follow, bit 7: follow the player
} SetMoveVars;

extern const EntityFunc setMoveTable[];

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
