#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// Actor set56: a player character run as a set actor. It takes over the pending state of its player, runs the link
// action and draws it.

extern const EntityFunc link_actions[]; // indexed by e->action

void knife_event_check(Entity *e);
void link_disp(Entity *e);

// Applies the player's pending state, runs the current action and draws the player.
void Set56(Entity *e) {
    knife_event_check(e);
    link_actions[e->action](e);
    link_disp(e);
}

// Copies the pending state of the player that owns this entity (PlayerData indexed by e->type) into the entity
void knife_event_check(Entity *e) {
    PlayerData *pl;

    pl = &playerWork[e->type];
    if (e->action == 0 || pl->state == 0) {
        return;
    }
    e->action = pl->state;
    e->subAction = 0;
    e->timer = pl->stateTimer;
    e->subtimer = pl->stateParam;
    pl->state = 0;
}
