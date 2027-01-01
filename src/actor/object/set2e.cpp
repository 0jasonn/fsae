#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "engine/irq.h"
#include "engine/map_state.h"
#include "game/mathutil.h"
#include "actor/object/set2e.h"
#include "game/ranking.h"

// Markers that float above the players: set2e marks a player, set51 shows over each player the result of the ranking
// (set51 type 0 creates the markers, type 1 is one marker).

void set51_init(Entity *e);
void set51_move(Entity *e);
void set51_parent(Entity *e);
void set51_child(Entity *e);
void set2e_init(Entity *e);

// Vertical bob, indexed by subtimer & 7
static const s8 set2e_floatOffsets[] = {-28, -27, -26, -25, -24, -25, -26, -27};
static EntityFunc set51_childActions[] = {set51_init, set51_move}; // indexed by e->action
static EntityFunc set51_typeHandlers[] = {set51_parent, set51_child}; // indexed by e->type
static EntityFunc set2e_actions[] = {set2e_init, set2e_move}; // indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set2e_anim0[] = {0, 255, 0, 0x80, 4, 0};
static u8 set2e_anim1[] = {1, 255, 0, 0x80, 4, 0};
static u8 set2e_anim2[] = {2, 255, 0, 0x80, 4, 0};
static u8 set2e_anim3[] = {3, 255, 0, 0x80, 4, 0};
extern const u8 *const set2e_anims[] = {set2e_anim0, set2e_anim1, set2e_anim2, set2e_anim3};

// Runs the handler of the current action.
void Set2e(Entity *e) {
    set2e_actions[e->action](e);
}

// Picks the player to mark (type 0: the local or current one, with a palette of that player), takes the timer from
// type2 and runs set2e_move once.
void set2e_init(Entity *e) {
    PlayerData *player;

    if (e->type == 0) {
        e->spriteSettings.draw = 1;
        player = localPlayerWork;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            player = &playerWork[*Knife_Single_SinglePlay_GetInstance()];
        }
        e->spriteSettings.palette = (player->entity->type + 7) & 0xf;
        e->contactedEntity = player->entity;
    } else {
        e->spriteSettings.draw = 2;
    }
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    e->timer = e->type2;
    e->action++;
    InitAnimationForceUpdate(e, 0);
    set2e_move(e);
}

// set2e_move, 0x0205aae8: keeps the marker above its contacted entity, bobbing in z, visible only while the cockpit is
// on. In single play it is removed when another player takes over. With type2 not 0 its timer counts down while the
// entity is on screen (or during task 0xa), and it goes when the timer ends or bit 1 of radarFlags is clear; with type2
// 0 it goes when bit 0 of radarFlags is set.
void set2e_move(Entity *e) {
    Entity *target = e->contactedEntity;
    void *app;
    s16 dx;
    s16 dy;

    e->x.HALF.HI = target->x.HALF.HI;
    e->y.HALF.HI = target->y.HALF.HI;
    e->z.HALF.HI = target->z.HALF.HI + set2e_floatOffsets[e->subtimer & 7];
    if (e->type == 1) {
        e->z.HALF.HI -= 8;
    }
    if (frameState.frameCount & 1) {
        e->subtimer++;
    }
    app = KnifeApp_getInstance();
    if (cockpitState.mode != 0 && playerWork[e->contactedEntity->type].motionId != 0xa9 &&
        !(gameState.radarFlags & 8)) {
        e->spriteSettings.draw = 1;
    } else {
        e->spriteSettings.draw = 0;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        if (e->contactedEntity != playerWork[*Knife_Single_SinglePlay_GetInstance()].entity ||
            (e->type2 != e->timer && (Knife_Single_SinglePlay_GetInstance()[7] & 2))) {
            PutObjWork(e);
            return;
        }
    }
    if (e->type2 != 0) {
        if (e->contactedEntity == mapState.target) {
            dx = abs_s32(e->contactedEntity->x.HALF.HI - mapState.scrollX - 0x80);
            dx = dx * 2;
            dy = abs_s32(e->contactedEntity->y.HALF.HI - mapState.scrollY - 0x60);
            dy = dy * 2;
            if (dx < 0x120 && dy < 0xe0) {
                e->timer--;
            }
        } else if (taskId == 0xa) {
            e->timer--;
        }
        if (e->timer == 0) {
            PutObjWork(e);
            gameState.radarFlags &= 0xfd;
            return;
        }
        if (!(gameState.radarFlags & 2)) {
            PutObjWork(e);
        }
    } else if (gameState.radarFlags & 1) {
        PutObjWork(e);
    }
}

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
