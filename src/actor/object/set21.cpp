#include "engine/functions.h"
#include "global.h"
#include "engine/objwork.h"
#include "actor/object/setcommon.h"
#include "actor/object/pot.h"
#include "actor/object/set1f.h"
#include "actor/object/set21_2.h"

// Actor set21: an item lying on the map that the player who touches it swaps with the one they hold. With type2 not 0
// it is the picture of the taken item, shown above that player for a short time.

static EntityFunc set21_actions[] = {set21_init, set21_move}; // indexed by e->action
static u8 set21_hitbox[] = {0, 0, 0, 0, 0, 0, 10, 11};

// Runs the handler of the current action.
void Set21(Entity *e) {
    set21_actions[e->action](e);
}

// Sets up the picture above the player (type2 not 0, 60 frames) or the item on the map. Item 0x10 removes itself when a
// player already holds it or another actor of it exists. Runs set21_move once.
void set21_init(Entity *e) {
    Entity *other;
    u8 i;
    u8 count;

    e->spriteSettings.draw = 1;
    e->spriteIndex = 0xb;
    e->hitbox = set21_hitbox;
    e->spriteSettings.palette = Cockpit_GetTableByte(e->type);
    if (e->type2 != 0) {
        if (e->type == 0xff) {
            e->spriteSettings.tileHi = 2;
            e->tileLo = 0xe8;
        } else {
            e->spriteSettings.tileHi = 2;
            e->tileLo = ItemRegist(e->type);
        }
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        e->timer = 0x3c;
        InitAnimationForceUpdate(e, 0);
    } else {
        if (e->type == 0x10) {
            count = gameState.playerCount;
            for (i = 0; i < count; i++) {
                if (playerWork[i].heldItem == 0x10) {
                    PutObjWork(e);
                    return;
                }
            }
            other = SearchWork(0x21, 6);
            if (other != NULL) {
                if (other->type == 0x10 && e != other) {
                    PutObjWork(e);
                    return;
                }
                for (;;) {
                    other = SearchWorkNext(other, 6);
                    if (other == NULL) break;
                    if (other->type == 0x10 && e != other) {
                        PutObjWork(e);
                        return;
                    }
                }
            }
        }
        e->spriteSettings.tileHi = 2;
        RegisterInteractEntity(e);
        InitAnimationForceUpdate(e, 3);
    }
    e->action++;
    set21_move(e);
}

// The picture: counts its timer down, then sets the player's interactDelay and removes itself. The item: when a player
// touches it, gives them this item, shows the get-item message and becomes the item they held before.
void set21_move(Entity *e) {
    Entity *obj;
    u8 player;

    if (e->type2 != 0) {
        if (e->timer-- == 0) {
            playerWork[VARS(Vars_Set21, e)->player].interactDelay = 0x2d;
            PutObjWork(e);
        }
        return;
    }
    e->tileLo = ItemRegist(e->type);
    if (e->interactPlayer == 0) {
        return;
    }
    obj = GetObjWork();
    if (obj != NULL) {
        obj->type = e->type;
        obj->objId = 0x21;
        obj->objKind = 6;
        obj->type2 = 1;
        obj->x.HALF.HI = playerWork[e->interactPlayer - 1].entity->x.HALF.HI;
        obj->y.WORD = playerWork[e->interactPlayer - 1].entity->y.WORD + 1;
        obj->z.HALF.HI = -20;
        obj->layer = e->layer;
        obj->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
        VARS(Vars_Set21, obj)->player = e->interactPlayer - 1;
        RegistObjWork(6, obj);
    }
    playerWork[e->interactPlayer - 1].state = 8;
    playerWork[e->interactPlayer - 1].stateTimer = 1;
    playerWork[e->interactPlayer - 1].facingLock &= 0x7f;
    playerWork[e->interactPlayer - 1].statusFlags |= 1;
    e->timer = playerWork[e->interactPlayer - 1].heldItem;
    playerWork[e->interactPlayer - 1].heldItem = e->type;
    gameState.heldItems[playerWork[e->interactPlayer - 1].entity->type] = e->type;
    itemget_message(playerWork[e->interactPlayer - 1].entity);
    e->type = e->timer;
    e->spriteSettings.palette = Cockpit_GetTableByte(e->type);
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    e->interactPlayer = 0;
}
