#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/ranking.h"
#include "engine/irq.h"
#include "actor/object/set2e.h"

// Actor set51: shows over each player the result of the ranking. Type 0 creates the markers, type 1 is one marker.

extern const EntityFunc set51_typeHandlers[]; // set51_typeHandlers, indexed by e->type
extern const EntityFunc set51_childActions[]; // set51_childActions, indexed by e->action

void set51_move(Entity *e);

// Runs the handler of the actor's type.
void Set51(Entity *e) {
    set51_typeHandlers[e->type](e);
}

// Calculates the ranking, creates a marker for every player with its ranking key, and removes itself.
void set51_parent(Entity *e) {
    u8 i;
    Entity *child;

    e->action++;
    CalcRanking();
    for (i = 0; i < gameState.playerCount; i++) {
        child = GetSetWork(0x51, 1, ranking_getKey(i));
        if (child != NULL) {
            child->contactedEntity = playerWork[i].entity;
        }
    }
    PutObjWork(e);
}

// Runs the handler of the current action.
void set51_child(Entity *e) {
    set51_childActions[e->action](e);
}

void set51_move(Entity *e); // 0x0205ae5c

// Takes the palette of the player and waits before appearing, longer for a lower key, then runs set51_move.
void set51_init(Entity *e) {
    e->action++;
    e->spriteSettings.drawList = 0;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.palette = (e->contactedEntity->type + 7) & 0xf;
    e->timer = (4 - e->type2) * 0x14;
    InitAnimationForceUpdate(e, e->type2);
    set51_move(e);
}

// After the delay, floats above its player.
void set51_move(Entity *e) {
    Entity *contact;

    if (e->timer == 0) {
        e->spriteSettings.draw = 1;
        contact = e->contactedEntity;
        e->x.HALF.HI = contact->x.HALF.HI;
        e->y.HALF.HI = contact->y.HALF.HI;
        e->z.HALF.HI = contact->z.HALF.HI + set2e_floatOffsets[e->subtimer & 7];
        if ((frameState.frameCount & 1) != 0) {
            e->subtimer++;
        }
    } else {
        e->timer--;
    }
}
