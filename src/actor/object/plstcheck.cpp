#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set66.h"

// Player state check used by the actors (module plstcheck).

// Returns nonzero when the player is not available: status flags 0x201, jumping or falling, call state set, no health,
// or its entity in action 2 or 3.
int plStCheck(PlayerData *player) {
    Entity *e;
    if (player->statusFlags & 0x201) {
        return TRUE;
    }
    if (player->jumpStatus != 0) {
        return TRUE;
    }
    if (player->callState != 0 || player->entity->health == 0) {
        return TRUE;
    }
    e = player->entity;
    return (u8)(e->action + 0xfe) <= 1;
}
