#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "actor/object/set3d.h"
#include "engine/player.h"

// Set3d actor, second unit (module set3d). Address -> name:
//   0x0205d0a0 set3d_initwait
//   0x0205d0ec set3d_stalk
//   0x0205d2f8 set3d_possess

void set3d_initwait(Entity *e) {
    Vars_Set3d *vars = VARS(Vars_Set3d, e);

    if (e->z.HALF.HI == -0x20) {
        TelopRequest(0x44d);
        vars->waitCount = 0xa8c;
        e->action = 4;
    } else {
        e->z.WORD -= 0x8000;
    }
    settail(e);
}

// set3d_stalk, 0x0205d0ec: type 0 is the body that follows its player (turned towards the player; when it touches the
// player it takes over the player's layer and state, and holds him); any other type is the flickering trail that
// vanishes after five blinks.
void set3d_stalk(Entity *e) {
    Vars_Set3d *vars = VARS(Vars_Set3d, e);

    if (e->type != 0) {
        if (e->x.WORD != 0 || e->y.WORD != 0) {
            e->spriteSettings.draw ^= 1;
        }
        if (e->timer++ > 1) {
            e->timer = 0;
            e->frameIndex++;
            if (e->frameIndex == 5) {
                PutObjWork(e);
            }
        }
        return;
    }
    settail(e);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (playerWork[e->type2].paletteBits.partner) {
            e->type2 ^= 1;
        }
    }
    e->direction = CalculateDirectionToEntity(e, playerWork[e->type2].entity);
    MoveDir(e);
    if (func_02085a88(e, playerWork[e->type2].entity, 8, 8) == 0) {
        return;
    }
    e->action++;
    e->speed = 0x180;
    vars->timer64 = 2;
    vars->stalkTimer = 0x5a;
    e->collisionMask = playerWork[e->type2].entity->collisionMask & 0x55;
    e->statusFlags = 0x99;
    e->layer = playerWork[e->type2].entity->layer;
    if (playerWork[e->type2].entity->action == 1) {
        if (playerWork[e->type2].swimState == 0 && !(playerWork[e->type2].statusFlags & 0x10) &&
            playerWork[e->type2].entity->z.WORD == 0) {
            playerWork[e->type2].state = 0xe;
            playerWork[e->type2].stateTimer = 0xae;
            playerWork[e->type2].stateParam = 0;
            playerWork[e->type2].stateDuration = 0x78;
        }
        playerWork[e->type2].entity->iframes = 0x7f;
    }
    SoundReq(0x28);
}

// set3d_possess (0x0205d2f8): the ghost drops rupees on the player it is possessing, then picks the next player.
void set3d_possess(Entity *e) {
    Entity *tail;
    u32 turn;
    u8 listA[4];
    u8 target;
    u8 listB[4];
    void *app;

    app = KnifeApp_getInstance();
    if (gameState.clearState < 2) {
        if (--VARS(Vars_Set3d, e)->stalkTimer == 0) {
            if (playerWork[e->type2].callState == 0 && playerWork[e->type2].entity->health != 0) {
                u32 elapsed;
                u16 threshold;
                elapsed = (u16)(0xa8c - VARS(Vars_Set3d, e)->waitCount);
                if (elapsed < 0x708) {
                    threshold = 1;
                } else {
                    threshold = 5;
                    if (elapsed >= 0x960) {
                        threshold = 0x14;
                    }
                }
                if (gameState.playerCounters[e->type2] < threshold) {
                    VARS(Vars_Set3d, e)->shortDropCount++;
                } else {
                    VARS(Vars_Set3d, e)->shortDropCount = 0;
                }
                DropRupeeDir(e->type2, threshold, Random() & 0x1f);
                VARS(Vars_Set3d, e)->stalkTimer = 0x5a;
                VARS(Vars_Set3d, e)->rupeeDropCount++;
                if (KnifeApp_isWirelessMode(app) == 0) {
                    if (VARS(Vars_Set3d, e)->rupeeDropCount >= 3) {
                        VARS(Vars_Set3d, e)->waitCount = 0;
                    }
                }
            } else {
                VARS(Vars_Set3d, e)->stalkTimer = 0x5a;
            }
        }
    }
    tail = settail(e);
    if (tail != 0 && localPlayerIndex != e->type2) {
        if (KnifeApp_isWirelessMode(app) != 0) {
            tail->x.WORD = 0;
            tail->y.WORD = 0;
        }
    }
    if (localPlayerIndex == e->type2 || KnifeApp_isWirelessMode(app) == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->spriteSettings.draw = 0;
    }
    e->layer = playerWork[e->type2].entity->layer;
    MoveDir(e);
    target = CalculateDirectionToEntity(e, playerWork[e->type2].entity);
    turn = (target - e->direction) & 0x1f;
    if (turn >= 0x10) {
        e->direction = e->direction - 1;
    } else {
        e->direction = e->direction + 1;
    }
    e->direction &= 0x1f;
    if (playerWork[e->type2].callState != 0 || playerWork[e->type2].entity->health == 0) {
        u32 count;
        u32 i;
        listA[0] = e->type2;
        listA[1] = e->type2;
        listA[2] = e->type2;
        listA[3] = e->type2;
        count = 0;
        for (i = 0; i < gameState.playerCount; i++) {
            if (playerWork[i].callState == 0 && playerWork[i].entity->health != 0) {
                listA[count++] = i;
            }
        }
        if (count == 0) {
            return;
        }
        e->action++;
        e->spriteSettings.draw = 1;
        e->type2 = listA[Random() % count];
        e->statusFlags = 0;
        e->speed = 0xaa;
        VARS(Vars_Set3d, e)->timer64 = 0x78;
        SoundReq(0x5f);
        TelopRequest(0x5f + 0x3f0);
        VARS(Vars_Set3d, e)->shortDropCount = 0;
    } else {
        if (playerWork[e->type2].entity->animIndex != 0xae) {
            if ((e->contactFlags & 0x80) == 0) {
                return;
            }
            if ((e->contactFlags & 0x7f) != 0 && (e->contactFlags & 0x7f) != 4) {
                return;
            }
            if (KnifeApp_isWirelessMode(app) == 0 && (e->contactFlags & 0x7f) == 0) {
                return;
            }
            e->action++;
            e->spriteSettings.draw = 1;
            e->type2 = e->contactedEntity->type;
            e->statusFlags = 0;
            e->speed = 0xaa;
            VARS(Vars_Set3d, e)->shortDropCount = 0;
            VARS(Vars_Set3d, e)->timer64 = 0x78;
            SoundReq(0x5f);
            TelopRequest(0x5f + 0x3f0);
            return;
        } else {
            if (e->action == 3 && KnifeApp_isWirelessMode(app) != 0 && VARS(Vars_Set3d, e)->shortDropCount >= 3) {
                u32 elapsed;
                u32 i;
                u32 threshold;
                u32 count;

                listB[0] = e->type2;
                listB[1] = e->type2;
                listB[2] = e->type2;
                listB[3] = e->type2;
                elapsed = (u16)(0xa8c - VARS(Vars_Set3d, e)->waitCount);
                VARS(Vars_Set3d, e)->shortDropCount = 3;
                count = 0;
                threshold = elapsed < 0x708 ? 1 : (elapsed < 0x960 ? 5 : 0x14);
                for (i = 0; i < gameState.playerCount; i++) {
                    if (gameState.playerCounters[i] >= threshold && playerWork[i].callState == 0 &&
                        playerWork[i].entity->health != 0) {
                        listB[count++] = i;
                    }
                }
                if (count == 0) {
                    return;
                }
                e->action++;
                e->spriteSettings.draw = 1;
                e->type2 = listB[Random() % count];
                e->statusFlags = 0;
                e->speed = 0xaa;
                VARS(Vars_Set3d, e)->timer64 = 0x78;
                SoundReq(0x5f);
                TelopRequest(0x5f + 0x3f0);
                VARS(Vars_Set3d, e)->shortDropCount = 0;
                return;
            }
            if (KnifeApp_isWirelessMode(app) != 0) {
                return;
            }
            if (playerWork[e->type2].paletteBits.partner == 0) {
                return;
            }
            e->action++;
            e->spriteSettings.draw = 1;
            e->type2 = e->type2 ^ 1;
            e->statusFlags = 0;
            e->speed = 0xaa;
            VARS(Vars_Set3d, e)->timer64 = 0x78;
            SoundReq(0x5f);
            TelopRequest(0x5f + 0x3f0);
            VARS(Vars_Set3d, e)->shortDropCount = 0;
            return;
        }
    }
}

// Set3d actor, third unit (module set3d). Address -> name:
//   0x0205d874 set3d_wait, 0x0205d898 set3d_back, 0x0205d8e4 settail (original name)
//   0x0205d9c8 set3d_setWaitOne (renamed from set3d_setWaitOne)

extern u32 data_0212c54c; // cleared by set3d_back

void set3d_wait(Entity *e) {
    Vars_Set3d *vars = VARS(Vars_Set3d, e);
    u16 timer;

    timer = vars->timer64;
    vars->timer64 = timer - 1;
    if (timer == 0) {
        e->action = 2;
    }
    settail(e);
}

void set3d_back(Entity *e) {
    if (e->timer != 0) {
        e->timer = e->timer - 1;
        settail(e);
        return;
    }
    data_0212c54c = 0;
    TelopRequest(0x44e);
    PutObjWork(e);
}

Entity *settail(Entity *e) {
    Entity *child = 0;
    u8 prevSubtimer = e->subtimer;

    e->subtimer = prevSubtimer - 1;
    if (prevSubtimer == 0) {
        e->subtimer = 3;
        child = GetSetWork(0x3d, 1, 0);
        if (child != 0) {
            child->x.WORD = e->x.WORD;
            child->y.WORD = e->y.WORD;
            child->z.WORD = e->z.WORD;
        }
    }
    return child;
}
