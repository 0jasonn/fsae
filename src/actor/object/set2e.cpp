#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "engine/irq.h"
#include "engine/map_state.h"
#include "game/mathutil.h"
#include "actor/object/set2e.h"

// Set2e actor (module set2e). Address -> name:
//   0x0205a9f8 Set2e (dispatcher, dsd name Set2e), dispatches through set2e_actions
//   0x0205aa14 set2e_init (original name)
//   0x0205aae8 set2e_move (original name)

void Set2e(Entity *e) {
    set2e_actions[e->action](e);
}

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

// set2e_move, 0x0205aae8: the marker above a player follows its contacted entity, bobs in z, shows only while the
// cockpit is on, and is removed when the player changes, the screen position leaves the map window for good, the task
// changes (a nonzero type2 counts timer down while it is inside the window) or the game state flags ask for it.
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
