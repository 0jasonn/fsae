#include "engine/functions.h"
#include "actor/enemy/em2a.h"
#include "global.h"
#include "actor/object/em2a_core.h"
#include "engine/local_player_index.h"
#include "engine/player.h"

// Actor em2a, a jumping boss. After an intro it goes through up to three forms (type 1 to 3): it hops and circles, can
// be knocked to the right edge of the arena and hurt there, and in the end (type 4) it moves with four core parts that
// the players must hit. Form 2 splits into four copies, one of them real; form 3 is only visible to one player. The
// first function, em02_div, belongs to em02.

void em2a_shadowinit(Entity *e);
void em2a_shadowmove(Entity *e);
void em2a_init(Entity *e);
void em2a_demowait(Entity *e);
void em2a_jumpmove2(Entity *e);
void em2a_move2land(Entity *e);
void em2a_move(Entity *e);
void em2a_boyon(Entity *e);
void em2a_buttobi(Entity *e);
void em2a_buttobiwait(Entity *e);
void em2a_ice(Entity *e);
void em2a_coreapper(Entity *e);
void em2a_corewait(Entity *e);
void em2a_coremove(Entity *e);
void em2a_move3(Entity *e);
void em2a_move3wait(Entity *e);
void em2a_biribiri(Entity *e);
void em2a_coreapperwait(Entity *e);
void em2a_coredemomove(Entity *e);

static const EntityFunc em2a_secondaryActions[] = {em2a_shadowinit, em2a_shadowmove};
static const u8 em2a_health3[] = {0xc, 0xc, 0xa, 0xd2};
static const u8 em2a_health0[] = {2, 2, 2, 50};
static const u8 em2a_health1[] = {8, 8, 6, 110};
static const u8 em2a_health2[] = {0xa, 0xa, 8, 0xa0};
static const u8 em2a_landTimers1[] = {8, 12, 14, 26};
static const u8 em2a_landTimers2[] = {3, 4, 5, 6};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em2a_anim1[] = {
    1, 5, 0, 1, 2, 7, 0, 1, 4, 255, 0, 0, 5, 255, 0, 0, 1, 4, 0, 1, 2, 6, 0, 1,
    2, 255, 0, 0x80,
};
static const u8 em2a_anim4[] = {8, 4, 0, 0, 9, 4, 0, 0x80, 8, 0};
static const u8 em2a_anim5[] = {6, 5, 0, 1, 7, 5, 0, 1, 6, 5, 0, 1, 6, 255, 0, 0x80};
static const u8 em2a_anim30[] = {
    51, 20, 0, 0xb, 52, 6, 0, 0xb, 51, 8, 0, 0xb, 52, 6, 0, 0xb, 51, 10, 0, 0xb, 53, 8, 0, 0xb,
    54, 8, 0, 0xb, 55, 8, 0, 9, 56, 8, 0, 9, 57, 8, 0, 1, 58, 20, 0, 1, 59, 156, 0, 1,
    59, 60, 0, 0x81, 4, 0,
};
static const u8 em2a_anim18[] = {18, 2, 0, 0, 19, 2, 0, 0, 20, 10, 0, 0, 18, 46, 0, 0, 18, 255, 0, 0x80};
static const u8 em2a_anim6[] = {16, 255, 0, 0x80};
static const u8 em2a_anim2[] = {1, 6, 0, 0, 2, 8, 0, 0, 3, 20, 0, 0, 4, 1, 0, 0x41, 4, 4, 0, 1, 5, 4, 0, 0x80, 8, 0};
static const u8 em2a_anim0[] = {0, 15, 0, 0, 1, 15, 0, 0, 4, 14, 0, 0, 5, 15, 0, 0x80, 0x10, 0};
static const u8 em2a_anim11[] = {
    18, 5, 0, 1, 19, 7, 0, 1, 21, 255, 0, 0, 22, 255, 0, 0, 18, 4, 0, 1, 19, 6, 0, 1,
    19, 255, 0, 0x80, 4, 0,
};
static const u8 em2a_anim12[] = {
    18, 6, 0, 0, 19, 8, 0, 0, 20, 20, 0, 0, 21, 1, 0, 0x41, 21, 4, 0, 1, 22, 4, 0, 0x80,
    8, 0,
};
static const u8 em2a_anim13[] = {27, 4, 0, 0, 28, 5, 0, 0, 29, 7, 0, 0, 30, 8, 0, 0, 31, 8, 0, 0, 31, 255, 0, 0x80};
static const u8 em2a_anim14[] = {25, 4, 0, 0, 26, 4, 0, 0x80, 8, 0};
static const u8 em2a_anim15[] = {23, 5, 0, 1, 24, 5, 0, 1, 23, 5, 0, 1, 23, 255, 0, 0x80};
static const u8 em2a_anim20[] = {34, 15, 0, 0, 35, 15, 0, 0, 38, 14, 0, 0, 39, 15, 0, 0x80, 0x10, 0};
static const u8 em2a_anim16[] = {33, 255, 0, 0x80};
static const u8 em2a_anim17[] = {32, 255, 0, 0x80};
static const u8 em2a_anim9[] = {
    1, 2, 0, 0, 2, 2, 0, 0, 3, 10, 0, 0, 1, 3, 0, 0, 0, 12, 0, 0, 9, 12, 0, 0,
    8, 14, 0, 0, 9, 10, 0, 0x80, 0x10, 0,
};
static const u8 em2a_anim28[] = {35, 2, 0, 0, 36, 2, 0, 0, 37, 10, 0, 0, 35, 46, 0, 0, 35, 255, 0, 0x80};
static const u8 em2a_anim25[] = {40, 5, 0, 1, 41, 5, 0, 1, 40, 5, 0, 1, 40, 255, 0, 0x80};
static const u8 em2a_anim33[] = {255, 3, 0, 0, 118, 2, 0, 0, 255, 3, 0, 0, 119, 2, 0, 0x80, 0x10, 0};
static const u8 em2a_anim27[] = {49, 255, 0, 0x80};
static const u8 em2a_anim22[] = {
    35, 6, 0, 0, 36, 8, 0, 0, 37, 20, 0, 0, 38, 1, 0, 0x41, 38, 4, 0, 1, 39, 4, 0, 0x80,
    8, 0,
};
static const u8 em2a_anim23[] = {44, 4, 0, 0, 45, 5, 0, 0, 46, 7, 0, 0, 47, 8, 0, 0, 48, 8, 0, 0, 48, 255, 0, 0x80};
static const u8 em2a_anim24[] = {42, 4, 0, 0, 43, 4, 0, 0x80, 8, 0};
static const u8 em2a_anim19[] = {
    18, 2, 0, 0, 19, 2, 0, 0, 20, 10, 0, 0, 18, 3, 0, 0, 17, 12, 0, 0, 26, 12, 0, 0,
    25, 14, 0, 0, 26, 10, 0, 0x80, 0x10, 0,
};
static const u8 em2a_anim7[] = {15, 255, 0, 0x80};
static const u8 em2a_anim26[] = {50, 255, 0, 0x80};
static const u8 em2a_anim29[] = {
    35, 2, 0, 0, 36, 2, 0, 0, 37, 10, 0, 0, 35, 3, 0, 0, 34, 12, 0, 0, 43, 12, 0, 0,
    42, 14, 0, 0, 43, 10, 0, 0x80, 0x10, 0,
};
static const u8 em2a_anim8[] = {1, 2, 0, 0, 2, 2, 0, 0, 3, 10, 0, 0, 1, 46, 0, 0, 1, 255, 0, 0x80};
static const u8 em2a_anim21[] = {
    35, 5, 0, 1, 36, 7, 0, 1, 38, 255, 0, 0, 39, 255, 0, 0, 35, 4, 0, 1, 36, 6, 0, 1,
    36, 255, 0, 0x80,
};
static const u8 em2a_anim3[] = {10, 4, 0, 0, 11, 5, 0, 0, 12, 7, 0, 0, 13, 8, 0, 0, 14, 8, 0, 0, 14, 255, 0, 0x80};
static const u8 em2a_anim10[] = {17, 15, 0, 0, 18, 15, 0, 0, 21, 14, 0, 0, 22, 15, 0, 0x80, 0x10, 0};
static const u8 em2a_anim32[] = {59, 255, 0, 0x81, 4, 0};
static const u8 em2a_anim31[] = {60, 12, 0, 1, 61, 8, 0, 1, 62, 12, 0, 1, 63, 8, 0, 0x81, 0x10, 0};
extern const u8 *const em2a_anims[] = {
    em2a_anim0, em2a_anim1, em2a_anim2, em2a_anim3, em2a_anim4, em2a_anim5, em2a_anim6, em2a_anim7, em2a_anim8,
    em2a_anim9, em2a_anim10, em2a_anim11, em2a_anim12, em2a_anim13, em2a_anim14, em2a_anim15, em2a_anim16,
    em2a_anim17, em2a_anim18, em2a_anim19, em2a_anim20, em2a_anim21, em2a_anim22, em2a_anim23, em2a_anim24,
    em2a_anim25, em2a_anim26, em2a_anim27, em2a_anim28, em2a_anim29, em2a_anim30, em2a_anim31, em2a_anim32,
    em2a_anim33,
};

static const u16 em2a_wallMasks[] = {0xe, 0xe000, 0xe0, 0xe00};
static const u8 em2a_hitbox[] = {0, 0, 0, 0, 0, 0, 14, 14};
static const u8 *em2a_healthTable[] = {em2a_health0, em2a_health1, em2a_health2, em2a_health3};
static const u8 em2a_hitboxType1[] = {0, 0, 0, 0, 0, 0, 8, 8};
static const u8 em2a_corePartHitbox1[] = {8, 0, 0, 0, 0, 0, 4, 4};
static const u8 em2a_corePartHitbox3[] = {0xf8, 0, 0, 0, 0, 0, 4, 4};
static const EntityFunc em2a_actions[] = {
    em2a_init, em2a_demowait, em2a_jumpmove2, em2a_move2land, em2a_move, em2a_boyon, em2a_buttobi, em2a_buttobiwait,
    em2a_ice, em2a_coreapper, em2a_corewait, em2a_coremove, em2a_move3, em2a_move3wait, em2a_biribiri,
    em2a_coreapperwait, em2a_coredemomove,
};
static const u8 em2a_landTimers0[] = {20, 24, 26, 30};
static const u8 em2a_corePartHitbox2[] = {0, 0xf8, 0, 0, 0, 0, 4, 4};
static const u8 em2a_hitboxType2[] = {0, 0, 0, 0, 0, 0, 12, 12};
// Type of the four parts, by formation
static const u8 em2a_corePartTypes[][4] = {
    {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 3, 0, 2}, {1, 3, 2, 0},
    {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1},
};
static const u8 em2a_debrisItems[][6] = {
    {1, 1, 1, 1, 1, 0xff}, {2, 2, 3, 3, 0xff, 0}, {3, 3, 3, 6, 0xff, 0}, {6, 6, 6, 0xff, 0, 0}, {9, 8, 8, 8, 0xff, 0},
};
static const u8 em2a_corePartHitbox0[] = {0, 8, 0, 0, 0, 0, 4, 4};
static const s8 em2a_shadowOffsets[] = {0, -32, 32, -32, 32, 0, 32, 32, 0, 32, -32, 32, -32, 0, -32, -32};
static const u8 em2a_subtimers[] = {3, 4, 5, 3, 4, 6, 3, 4};
// Per type table of the four landing subtimers
static const u8 *em2a_landTimerTables[] = {em2a_landTimers0, em2a_landTimers1, em2a_landTimers2};
// Pattern of a part, by its type
static const u8 em2a_corePatterns[][4] = {
    {0, 0xff, 0xff, 0xff}, {0, 0xff, 0xff, 0xff}, {0, 0xff, 0xff, 0xff}, {0, 0xff, 0xff, 0xff}, {1, 0, 0xff, 0xff},
    {1, 0, 0xff, 0xff}, {1, 0, 0xff, 0xff}, {1, 0, 0xff, 0xff}, {1, 2, 0, 0xff}, {2, 0, 1, 0xff}, {1, 2, 0, 0xff},
    {2, 0, 1, 0xff}, {2, 0, 3, 1}, {3, 2, 0, 1}, {1, 3, 0, 2}, {2, 3, 1, 0},
};
static const u16 em2a_waitTimes[] = {240, 180, 240, 120, 180, 300, 360, 240};
static const u8 em2a_coreHitbox[] = {0, 0, 28, 26, 26, 28, 6, 6};
// Indexed by the part number in timer
static const void *em2a_corePartHitboxes[] = {
    em2a_corePartHitbox0, em2a_corePartHitbox1, em2a_corePartHitbox2, em2a_corePartHitbox3,
};

// em02 divides: two em03 that are partners appear beside it, the spawner's count goes up, and it removes itself.
void em02_div(Entity *e) {
    s8 count = 0;
    Entity *first = GetEnemyWork(3);
    if (first != NULL) {
        count++;
        first->iframes = 0xf0;
    }
    Entity *second = GetEnemyWork(3);
    if (second != NULL) {
        second->x.HALF.HI -= 6;
        second->iframes = 0xf0;
        count++;
    }
    EmDivPosSet(e, first, second);
    if (count == 2) {
        first->parent = second;
        second->parent = first;
    }
    Entity *counter = V(e)->linked;
    if (counter != NULL) {
        VARS(Vars_Counter, counter)->hitCount += count;
    }
    Entity *fx = GetSetWork(0xf, 2, 0);
    if (fx != NULL) {
        fx->x.HALF.HI = e->x.HALF.HI - 4;
        fx->y.HALF.HI = e->y.HALF.HI;
        fx->layer = e->layer;
    }
    PutObjWork(e);
}

// Puts the player into state 6 (this ends their move), and also the player linked with them by hitFlags. (Provisional
// name.)
void em2a_setPlayerState(int index) {
    playerWork[index].state = 6;
    playerWork[index].stateTimer = 1;
    PlayerData *other = NULL;
    if (playerWork[index].hitFlags & 0x80) {
        other = V(playerWork[index].entity)->playerData;
    } else if (playerWork[index].hitFlags & 0x20) {
        other = (PlayerData *)V(playerWork[index].entity)->linked;
    }
    if (other != NULL && other->state != 6 && other->entity->action != 6) {
        other->state = 6;
        other->stateTimer = 1;
    }
}

// Per-frame update. Core parts and shadow copies run their own code; the body handles the hits (a kind 0x10 hit from
// the left knocks it to the right) and runs its action.
void Em2a(Entity *e) {
    if (e->type2 & 0x80) {
        em2a_core(e);
        return;
    }
    if (e->type2 & 0x40) {
        em2a_secondaryActions[e->action](e);
        if (e->timer == 0) {
            return;
        }
        if (e->z.WORD != 0) {
            return;
        }
        if (!(e->contactFlags & 0x80)) {
            return;
        }
        if ((e->contactFlags & 0x7f) != 0x10) {
            return;
        }
        Entity *hitter = e->contactedEntity;
        playerWork[hitter->type].state = 6;
        playerWork[hitter->type].stateTimer = 1;
        e->iframes = 0xfe;
        if (hitter->animationState != 2) {
            return;
        }
        e->parent->x.WORD = e->x.WORD;
        e->parent->y.WORD = e->y.WORD;
        e->parent->z.WORD = 0;
        e->parent->statusFlags |= 0x80;
        e->parent->spriteSettings.draw = 1;
        e->parent->speed = 0x200;
        e->parent->zVelocity = 0x18000;
        e->parent->direction = 8;
        InitAnimationForceUpdate(e->parent, 0xe);
        e->parent->action = 6;
        V(e->parent)->hitLevel = 0;
        V(e->parent)->hitWindow = 0x1e;
        em2a_ruppyset(e->parent);
        SoundReq(0xa6);
        SoundReq(0xa3);
        PutObjWork(e);
        return;
    }
    if (e->type >= 4) {
        if (e->health == 0) {
            EmDie(e);
            e->type = 5;
            return;
        }
    } else {
        if (V(e)->effectTimer != 0) {
            V(e)->effectTimer--;
        }
        if (e->action != 8 && e->z.WORD == 0 && e->type != 0 && (e->contactFlags & 0x80) && (e->contactFlags & 0x7f) != 0) {
            if ((e->contactFlags & 0x7f) == 0x10) {
                Entity *hitter = e->contactedEntity;
                playerWork[hitter->type].state = 6;
                playerWork[hitter->type].stateTimer = 1;
                e->iframes = 0xfe;
                if (hitter->animationState == 2) {
                    e->spriteSettings.draw = 1;
                    e->speed = 0x200;
                    e->zVelocity = 0x18000;
                    e->direction = 8;
                    InitAnimationForceUpdate(e, (e->type - 1) * 10 + 4);
                    if (V(e)->hitWindow != 0) {
                        V(e)->hitLevel++;
                    } else {
                        V(e)->hitLevel = 0;
                    }
                    V(e)->hitWindow = 0x1e;
                    em2a_ruppyset(e);
                    e->action = 6;
                    SoundReq(0xa6);
                }
                if (e->type == 3 && e->action != 2 && e->action != 6 && e->action != 7) {
                    SoundReq(0xa3);
                }
            } else {
                e->iframes = 0xd8;
                InitAnimationForceUpdate(e, (e->type - 1) * 10 + 5);
                V(e)->savedAction = e->action;
                e->action = 5;
            }
        }
    }
    em2a_actions[e->action](e);
}

// Starts the intro: camera on the boss, status display off, and a number of hits to wake it that grows with the
// players.
void em2a_init(Entity *e) {
    Entity *child = GetSetWork(0x65, 0, 0);
    if (child != NULL) {
        child->parent = e;
    }
    e->spriteSettings.palette++;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    e->action = 1;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 6);
    e->timer = gameState.playerCount * 3;
    e->subtimer = 0xb4;
    V(e)->effectTimer = 0x2a30;
    e->speed = 0x300;
    e->groundFxOffsetY = 8;
    e->spriteSettings.shadowType = 3;
    e->drawFlags.shadowMode = 2;
    e->hitbox = em2a_hitbox;
    e->deathType = 1;
    e->hitType = 0x48;
    e->child = mapState.target;
    mapState.target = e;
    CockpitOff();
}

// Intro: gives the camera back, then counts hits; after the last one the fight starts with a big jump.
void em2a_demowait(Entity *e) {
    if (e->subtimer != 0) {
        if (e->subtimer == 0x3c) {
            mapState.target = e->child;
        } else if (e->subtimer == 0x1e) {
            CockpitOn();
        }
        BindPlayers();
        e->subtimer--;
    }
    if (!(e->contactFlags & 0x80)) {
        return;
    }
    switch (e->contactFlags & 0x7f) {
        case 0x10:
            em2a_setPlayerState(e->contactedEntity->type);
        case 4:
        case 8:
        case 0xc:
            break;
        default:
            return;
    }
    e->iframes = 0xe8;
    if (--e->timer == 0) {
        e->spriteSettings.palette = e->spriteSettings.basePalette - 1;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        bigjumpinit(e);
    }
    efectset(e);
}

// Big jump: flies to the arena centre (0x1f8, 0x1f8), lands there and shakes the screen. The first landing starts form
// 1.
void em2a_jumpmove2(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        return;
    }
    if (e->frame & 0x40) {
        SoundReq(0xa8);
    }
    MoveDir(e);
    s16 dx = e->x.HALF.HI - 0x1f8;
    s16 dy = e->y.HALF.HI - 0x1f8;
    if (dx <= 3 && dx >= -3) {
        e->x.HALF.HI = 0x1f8;
        e->subtimer |= 1;
    }
    if (dy <= 3 && dy >= -3) {
        e->y.HALF.HI = 0x1f8;
        e->subtimer |= 2;
    }
    if (e->subtimer == 3) {
        if (e->timer != 0) {
            e->timer--;
            e->direction = 0xff;
            e->zVelocity = 0;
            return;
        }
        if (UpdateGravity(e, 0x2000) != 0) {
            return;
        }
        e->action++;
        if (e->type != 0) {
            GetSetWork(0x61, 0, 0);
        } else {
            e->type = 1;
            lifeset(e);
            SoundReq(0x19c);
        }
        InitAnimationForceUpdate(e, (e->type - 1) * 10 + 8);
        jumpefectSet(e);
        YureSet(0x10, 3);
        return;
    }
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1f8);
    if (e->zVelocity == 0) {
        return;
    }
    UpdateGravity(e, 0x1000);
}

// em2a_move2land (0x0203120c): once the jump animation reports its frame, picks a random side and a subtimer from the
// type's table, starts the landing and plays the sound of the form (the shadow form hides instead).
void em2a_move2land(Entity *e) {
    const u8 *table;

    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        return;
    }
    e->action = 4;
    e->type2 = Random() & 1;
    if (e->type2 != 0) {
        e->direction = 0x10;
    } else {
        e->direction = 0;
    }
    e->timer = 1;
    V(e)->extraHop = 1;
    table = em2a_landTimerTables[e->type - 1];
    e->subtimer = table[Random() & 3];
    e->speed = 0x100;
    e->zVelocity = 0x30000;
    InitAnimationForceUpdate(e, (u8)((e->type - 1) * 0xa + 1));
    if (e->type == 2) {
        V(e)->shadowLandMask = 0;
        e->statusFlags &= 0x7f;
        e->spriteSettings.draw = 0;
        shadowSet(e);
        return;
    }
    if (e->type == 3) {
        V(e)->flashPlayer = GetRandomPlayerIndex();
        SoundReq(0xa1);
    }
    SoundReq(0x31);
}

// Circles by hopping, turning a quarter every second hop. When the hops are used up it goes on to hop at a player.
void em2a_move(Entity *e) {
    flashcheck(e);
    if (e->type == 2 && V(e)->shadowLandMask != 0xf) {
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        MoveDir(e);
        if (UpdateGravity(e, 0x2000) == 0) {
            e->frameDuration = 1;
            e->timer--;
            e->subtimer--;
            if (e->timer == 0) {
                if (e->type2) {
                    e->direction = (e->direction - 8) & 0x1f;
                } else {
                    e->direction = (e->direction + 8) & 0x1f;
                }
            }
            jumpefectSet(e);
            return;
        }
        if (e->zVelocity == 0) {
            e->frameDuration = 1;
        }
        return;
    }
    if (!(e->frame & 0x80)) {
        return;
    }
    if (e->type == 2) {
        V(e)->shadowLandMask = 0;
    }
    if (e->subtimer != 0) {
        if (e->timer == 0) {
            if (V(e)->extraHop) {
                V(e)->extraHop = 0;
                e->timer = 1;
            } else {
                e->timer = 2;
            }
        }
        e->zVelocity = 0x30000;
        InitAnimationForceUpdate(e, (e->type - 1) * 10 + 1);
        return;
    }
    e->action = 0xc;
    e->timer = 0xff;
    if ((e->timer = move3search(e)) == 0xff) {
        bigjumpinit(e);
        return;
    }
    e->subtimer = em2a_subtimers[Random() & 7];
    move3Init(e);
}

// Hops at the player. When the time is over it rests, or after the last round makes a big jump.
void em2a_move3(Entity *e) {
    flashcheck(e);
    if (e->type == 2 && V(e)->shadowLandMask != 0xf) {
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (V(e)->waitTimer != 0) {
        V(e)->waitTimer--;
    }
    if (e->frame == 0) {
        MoveDir(e);
        if (UpdateGravity(e, 0x2000) == 0) {
            e->frameDuration = 1;
            jumpefectSet(e);
        } else if (e->zVelocity == 0) {
            e->frameDuration = 1;
        }
    } else if (e->frame & 0x80) {
        if (V(e)->waitTimer != 0) {
            if (e->type == 2) {
                V(e)->shadowLandMask = 0;
            }
            move3Init(e);
        } else if (--e->subtimer != 0) {
            e->action = 0xd;
            V(e)->waitTimer = 0xb4;
            InitAnimationForceUpdate(e, (e->type - 1) * 10);
        } else {
            bigjumpinit(e);
        }
    }
    em2a_areaCheck(e);
}

// Rests, then picks the next player to hop at.
void em2a_move3wait(Entity *e) {
    flashcheck(e);
    if (V(e)->waitTimer != 0) {
        if (e->animIndex != 0) {
            InitAnimationForceUpdate(e, (e->type - 1) * 10);
        } else {
            UpdateAnimationSingleFrame(e);
        }
        V(e)->waitTimer--;
        return;
    }
    e->action = 0xc;
    if ((e->timer = move3search(e)) == 0xff) {
        bigjumpinit(e);
        return;
    }
    if (e->type == 2) {
        V(e)->shadowLandMask = 0;
    }
    move3Init(e);
}

// Wobbles (boyon) after a hit that does no harm, then resumes the saved action.
void em2a_boyon(Entity *e) {
    flashcheck(e);
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = V(e)->savedAction;
    }
}

// Knocked to the right. Reaching the right edge makes it stuck and vulnerable (action 8), else it lands and lies for a
// while.
void em2a_buttobi(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->x.HALF.HI <= 0x184) {
        e->x.HALF.HI = 0x184;
    }
    if (e->y.HALF.HI >= 0x24b) {
        e->y.HALF.HI = 0x24b;
    }
    if (e->y.HALF.HI <= 0x1a3) {
        e->y.HALF.HI = 0x1a3;
    }
    if (e->x.HALF.HI > 0x2a8) {
        e->iframes = 0xe0;
        e->hitType = 0x48;
        e->x.HALF.HI = 0x2a8;
        InitAnimationForceUpdate(e, (e->type - 1) * 10 + 6);
        e->action = 8;
        e->zVelocity = 0;
        e->spriteSettings.palette = e->spriteSettings.basePalette + 1;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        V(e)->waitTimer = 0x168;
        SoundReq(0xa9);
        return;
    }
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    InitAnimationForceUpdate(e, (e->type - 1) * 10 + 9);
    e->subtimer = 0x5a;
    e->action = 7;
    jumpefectSet(e);
}

// Lies after landing, then jumps back to the centre.
void em2a_buttobiwait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->hitWindow != 0) {
        V(e)->hitWindow--;
    }
    if (e->subtimer-- != 0) {
        return;
    }
    bigjumpinit(e);
}

// Stuck and vulnerable for up to 360 frames: hits take health. At 0 it goes to the next form, or to the core phase
// after the last one.
void em2a_ice(Entity *e) {
    UpdateGravity(e, 0x2000);
    if (e->contactFlags & 0x80) {
        switch (e->contactFlags & 0x7f) {
            case 0x10:
                em2a_setPlayerState(e->contactedEntity->type);
            case 4:
            case 8:
            case 0xc:
            case 0x18:
                e->health--;
                e->iframes = 0xd0;
                efectset(e);
                SoundReq(0x2d);
                break;
        }
        e->contactFlags = 0;
        if (e->health == 0) {
            e->type++;
            PutVGroup(e);
            if (gameState.level + 1 == e->type) {
                e->type = 4;
            }
            lifeset(e);
            if (e->type < 4) {
                if (e->type == 2) {
                    PutObjColor(0x13);
                    GetVGroup(e, 8);
                    e->spriteSettings.basePalette = GetObjColor(0x15);
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    e->spriteSettings.shadowType = 2;
                    e->hitbox = em2a_hitboxType2;
                } else {
                    PutObjColor(0x15);
                    GetVGroup(e, 9);
                    e->spriteSettings.basePalette = GetObjColor(0x16);
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    e->spriteSettings.shadowType = 0;
                    e->hitbox = em2a_hitboxType1;
                }
                bigjumpinit(e);
                return;
            }
            PutObjColor(0x16);
            GetVGroup(e, 7);
            e->spriteSettings.basePalette = GetObjColor(0x17);
            e->spriteSettings.palette = e->spriteSettings.basePalette;
            e->action = 0xf;
            e->statusFlags &= 0x7f;
            e->spriteSettings.draw = 0;
            e->z.WORD = 0;
            return;
        }
    }
    V(e)->waitTimer--;
    if (V(e)->waitTimer != 0) {
        return;
    }
    e->spriteSettings.palette = e->spriteSettings.basePalette - 1;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    bigjumpinit(e);
}

// Core phase start: shows itself and creates the four core parts.
void em2a_coreapperwait(Entity *e) {
    e->spriteSettings.draw = 1;
    e->action = 9;
    InitAnimationForceUpdate(e, 0x1e);
    coreSet(e);
    coreSync(e);
}

// Waits for the appearing animation to end, then heads for the arena centre.
void em2a_coreapper(Entity *e) {
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->speed = 0x200;
        e->action = 0x10;
        e->timer = 0x20;
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1f8);
        e->hitbox = em2a_coreHitbox;
    }
    coreSync(e);
}

// Flies for 32 frames, then waits.
void em2a_coredemomove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->timer != 0) {
        e->timer--;
    } else {
        e->action = 0xa;
        e->timer = 0;
    }
    coreSync(e);
}

// Waits, then moves for 240 frames, away from the nearest player.
void em2a_corewait(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->action = 0xb;
    e->timer = 0xf0;
    InitAnimationForceUpdate(e, 0x1f);
    nearplcheck(e);
}

// Moves about, turning at walls with regard to the player it flees; then rests.
void em2a_coremove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        LinearMoveUpdate(e);
        if (e->wallFlags & em2a_wallMasks[e->direction >> 3]) {
            u8 targetDir = CalculateDirectionToEntity(playerWork[e->subtimer].entity, e);
            if (e->direction != targetDir) {
                e->direction ^= 0x10;
            } else {
                e->direction = (e->direction + 8) & 0x1f;
                if (e->wallFlags & em2a_wallMasks[e->direction >> 3]) {
                    e->direction = (e->direction - 0x10) & 0x1f;
                }
            }
        }
    } else {
        e->action = 0xa;
        e->timer = 0xf0;
        InitAnimationForceUpdate(e, 0x20);
    }
    coreSync(e);
}

// Shocked (biribiri): holds the shock animation until the timer runs out, then rests.
void em2a_biribiri(Entity *e) {
    if (e->timer-- == 0) {
        e->action = 0xa;
        e->timer = 0xf0;
        InitAnimationForceUpdate(e, 0x20);
    }
    if (e->animIndex != 0x20) {
        InitAnimationForceUpdate(e, 0x20);
    }
    coreSync(e);
}

// Core part of the boss: reacts to hits and follows the parent (em2a_core, 0x02031cb0).
void em2a_core(Entity *e) {
    Entity *spawn;
    Entity *parent;
    s32 health;
    s32 amount;
    u8 owner;

    if (e->action == 2) {
        if (e->contactFlags & 0x80) {
            e->iframes = 0xf0;
            if (e->contactedEntity->type == (e->type2 & 0xf)) {
                switch (e->contactFlags & 0x7f) {
                case 0:
                    break;
                case 0x10:
                    playerWork[e->contactedEntity->type].state = 6;
                    playerWork[e->contactedEntity->type].stateTimer = 1;
                case 4:
                case 8:
                case 0xc:
                case 0x18:
                    e->parent->iframes = 0x18;
                    e->iframes = 0x18;
                    health = e->parent->health - e->contactedEntity->attackDamage;
                    if (health <= 0) {
                        health = 0;
                    }
                    e->parent->health = health;
                    e->spriteSettings.palette = (e->type2 & 0xf) + 7;
                    e->spriteSettings.basePalette = e->spriteSettings.palette;
                    SoundReq(0x2d);
                    break;
                }
            } else {
                switch (e->contactFlags & 0x7f) {
                case 4:
                case 8:
                case 0xc:
                case 0x10:
                    if (e->parent->action == 0x10) {
                        break;
                    }
                    if (playerWork[e->contactedEntity->type].entity->iframes == 0) {
                        amount = 4 - playerWork[e->contactedEntity->type].nutBits.defense;
                        if (amount <= 1) {
                            amount = 1;
                        }
                        AddHeart(playerWork[e->contactedEntity->type].entity, (s16)-amount);
                    }
                    e->contactedEntity->iframes = 0x18;
                    if (e->parent->action != 0xe) {
                        spawn = GetSetWork(0x60, 0, 0);
                        if (spawn != NULL) {
                            spawn->spriteIndex = 0x81;
                            spawn->animIndex = 0x21;
                            spawn->x.HALF.HI = e->parent->x.HALF.HI;
                            spawn->y.HALF.HI = e->parent->y.HALF.HI + 1;
                            spawn->spriteSettings.palette = e->parent->spriteSettings.basePalette + 1;
                            spawn->spriteSettings.basePalette = spawn->spriteSettings.palette;
                            spawn->spriteSettings.drawList = e->parent->spriteSettings.drawList;
                            spawn->spriteSettings.oamPriority = e->parent->spriteSettings.oamPriority;
                            spawn->spriteSettings.tileHi = e->parent->spriteSettings.tileHi;
                            spawn->tileLo = e->parent->tileLo;
                            spawn->timer = 0x78;
                        }
                    }
                case 0:
                    parent = e->parent;
                    if (parent->action != 0xe) {
                        if (parent->action == 0x10) {
                            break;
                        }
                        parent->timer = 0x78;
                        e->parent->action = 0xe;
                    }
                    if (playerWork[e->contactedEntity->type].entity->iframes == 0) {
                        playerWork[e->contactedEntity->type].entity->iframes = 0x18;
                        PlSetElectricShock(e->contactedEntity);
                    }
                    break;
                }
            }
        }
        if (e->iframes == 0) {
            owner = localPlayerIndex;
            if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                owner = *Knife_Single_SinglePlay_GetInstance();
            }
            if (owner == VCP(e)->ownerIndex) {
                e->spriteSettings.palette = (e->type2 & 0xf) + 7;
                e->spriteSettings.basePalette = e->spriteSettings.palette;
            } else {
                e->spriteSettings.palette = e->parent->spriteSettings.palette + 1;
                e->spriteSettings.basePalette = e->spriteSettings.palette;
            }
        }
        if (e->parent->health == 0) {
            EmDie(e);
        }
    } else {
        if (e->parent->action == 9) {
            e->action = 1;
            e->statusFlags &= 0x7f;
            e->spriteSettings.draw = 1;
            e->layer = e->parent->layer;
            e->spriteSettings.palette = (e->timer & 0xf) + 7 + e->type;
            if (e->spriteSettings.palette > 10) {
                e->spriteSettings.palette -= 4;
            }
            if (e->subtimer-- == 0) {
                if (VCP(e)->subtimerStart != 0) {
                    e->subtimer = VCP(e)->subtimerStart = VCP(e)->subtimerStart - 1;
                } else {
                    e->subtimer = 1;
                }
                e->type = (e->type + 1) & 3;
            }
        } else {
            e->action = 2;
            e->statusFlags |= 0x80;
            owner = localPlayerIndex;
            if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                owner = *Knife_Single_SinglePlay_GetInstance();
            }
            if (owner == VCP(e)->ownerIndex) {
                e->spriteSettings.palette = (e->type2 & 0xf) + 7;
                e->spriteSettings.basePalette = e->spriteSettings.palette;
            } else {
                e->spriteSettings.palette = e->parent->spriteSettings.palette + 1;
                e->spriteSettings.basePalette = e->spriteSettings.palette;
            }
            e->hitbox = em2a_corePartHitboxes[e->timer];
        }
    }
    e->x.WORD = e->parent->x.WORD;
    e->y.WORD = e->parent->y.WORD;
    if (e->parent->frame & (1 << (e->timer & 0xf))) {
        e->y.WORD++;
    } else {
        e->drawFlags.sortPriority = 1;
    }
}

typedef struct Vars_BossCore {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *corePart0;
    /* 68 */ u8 unk_68[0xc];
    /* 74 */ Entity *corePart1;
    /* 78 */ Entity *corePart2;
    /* 7c */ Entity *corePart3;
} Vars_BossCore;
#define VC(e) VARS(Vars_BossCore, e)

typedef struct Vars_BossPart {
    /* 00 */ u8 unk_00[0x72];
    /* 72 */ u8 slot;
    /* 73 */ u8 pattern;
    /* 74 */ u8 subtimerStart;
} Vars_BossPart;
#define VP(e) VARS(Vars_BossPart, e)

// Sets up a shadow copy of form 2 from the parent's picture; only the real one (timer not 0) can be hit.
void em2a_shadowinit(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    Entity *parent = e->parent;
    e->layer = parent->layer;
    e->spriteSettings.palette = parent->spriteSettings.palette;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    e->spriteSettings.tileHi = parent->spriteSettings.tileHi;
    e->tileLo = parent->tileLo;
    e->x.WORD = parent->x.WORD;
    e->y.WORD = parent->y.WORD;
    if (e->timer == 0) {
        e->statusFlags = 0;
    } else {
        e->groundFxOffsetY = 8;
        e->spriteSettings.shadowType = 3;
        e->drawFlags.shadowMode = 2;
    }
    e->hitbox = em2a_hitboxType2;
    shadowmoveset(e);
}

// Starts the copy's hop to the next of the eight spots around the parent.
void shadowmoveset(Entity *e) {
    VH(e)->targetX = e->parent->x.HALF.HI + em2a_shadowOffsets[VH(e)->shadowStep * 2];
    VH(e)->targetY = e->parent->y.HALF.HI + em2a_shadowOffsets[VH(e)->shadowStep * 2 + 1];
    e->subtimer = 0;
    e->speed = 0x300;
    e->zVelocity = 0x30000;
    InitAnimationForceUpdate(e, 0xb);
}

// Hops a copy to its spot and reports the landing in the parent's shadowLandMask. Copies disappear when the parent
// jumps or is knocked away; the real one hands over its position.
void em2a_shadowmove(Entity *e) {
    Entity *parent = e->parent;
    if (parent->action == 6 || parent->action == 2) {
        if (e->timer != 0) {
            parent->x.WORD = e->x.WORD;
            e->parent->y.WORD = e->y.WORD;
        }
        PutObjWork(e);
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        MoveDir(e);
        s16 dx = e->x.HALF.HI - VH(e)->targetX;
        s16 dy = e->y.HALF.HI - (s16)VH(e)->targetY;
        if (dx <= 3 && dx >= -3) {
            e->x.HALF.HI = VH(e)->targetX;
            e->subtimer |= 1;
        }
        if (dy <= 3 && dy >= -3) {
            e->y.HALF.HI = VH(e)->targetY;
            e->subtimer |= 2;
        }
        if (e->subtimer == 3) {
            e->direction = 0xff;
            if (UpdateGravity(e, 0x2000) == 0) {
                e->frameDuration = 1;
                if (e->timer != 0) {
                    Entity *fx = GetSetWork(0x60, 0, 0);
                    if (fx != NULL) {
                        fx->spriteIndex = 0x81;
                        fx->animIndex = 0xd;
                        fx->x.HALF.HI = e->x.HALF.HI;
                        fx->y.HALF.HI = e->y.HALF.HI;
                        fx->spriteSettings.palette = e->spriteSettings.palette + 1;
                        fx->spriteSettings.drawList = e->spriteSettings.drawList;
                        fx->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
                        fx->spriteSettings.tileHi = e->spriteSettings.tileHi;
                        fx->tileLo = e->tileLo;
                        fx->drawFlags.sortPriority = 0;
                    }
                    SoundReq(0xa7);
                }
                V(e->parent)->shadowLandMask |= (u8)(1 << (e->type2 & 0xf));
            }
        } else {
            e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, VH(e)->targetX, (s16)VH(e)->targetY);
            if (e->zVelocity == 0) {
                e->frameDuration = 2;
            } else {
                UpdateGravity(e, 0x1000);
            }
        }
    } else if (e->frame & 0x80) {
        if (V(e->parent)->shadowLandMask == 0) {
            VH(e)->shadowStep = (VH(e)->shadowStep + 1) & 7;
            shadowmoveset(e);
        }
    }
    e->subtimer |= em2a_areaCheck(e);
}

// Keeps the pictures of the four core parts in step with the body.
void coreSync(Entity *e) {
    VC(e)->corePart0->frameIndex = e->frameIndex + 0xf;
    VC(e)->corePart1->frameIndex = e->frameIndex + 0x1c;
    VC(e)->corePart2->frameIndex = e->frameIndex + 0x29;
    VC(e)->corePart3->frameIndex = e->frameIndex + 0x36;
}

// Creates the four core parts in a random formation and pattern.
void coreSet(Entity *e) {
    if ((VC(e)->corePart0 = GetEnemyWork(0x2a)) != NULL) {
        VC(e)->corePart0->parent = e;
        VC(e)->corePart0->type = 1;
        VC(e)->corePart0->timer = 0;
        VP(VC(e)->corePart0)->subtimerStart = 0xf;
        VC(e)->corePart0->subtimer = VP(VC(e)->corePart0)->subtimerStart;
        VC(e)->corePart0->spriteSettings.tileHi = e->spriteSettings.tileHi;
        VC(e)->corePart0->tileLo = e->tileLo;
    }
    if ((VC(e)->corePart1 = GetEnemyWork(0x2a)) != NULL) {
        VC(e)->corePart1->parent = e;
        VC(e)->corePart1->type = 1;
        VC(e)->corePart1->timer = 1;
        VP(VC(e)->corePart1)->subtimerStart = 0xf;
        VC(e)->corePart1->subtimer = VP(VC(e)->corePart1)->subtimerStart;
        VC(e)->corePart1->spriteSettings.tileHi = e->spriteSettings.tileHi;
        VC(e)->corePart1->tileLo = e->tileLo;
    }
    if ((VC(e)->corePart2 = GetEnemyWork(0x2a)) != NULL) {
        VC(e)->corePart2->parent = e;
        VC(e)->corePart2->type = 1;
        VC(e)->corePart2->timer = 2;
        VP(VC(e)->corePart2)->subtimerStart = 0xf;
        VC(e)->corePart2->subtimer = VP(VC(e)->corePart2)->subtimerStart;
        VC(e)->corePart2->spriteSettings.tileHi = e->spriteSettings.tileHi;
        VC(e)->corePart2->tileLo = e->tileLo;
    }
    if ((VC(e)->corePart3 = GetEnemyWork(0x2a)) != NULL) {
        VC(e)->corePart3->parent = e;
        VC(e)->corePart3->type = 1;
        VC(e)->corePart3->timer = 3;
        VP(VC(e)->corePart3)->subtimerStart = 0xf;
        VC(e)->corePart3->subtimer = VP(VC(e)->corePart3)->subtimerStart;
        VC(e)->corePart3->spriteSettings.tileHi = e->spriteSettings.tileHi;
        VC(e)->corePart3->tileLo = e->tileLo;
    }
    u8 formation = Random() & 0xf;
    VC(e)->corePart0->type2 = em2a_corePartTypes[formation][0] | 0x80;
    VC(e)->corePart1->type2 = em2a_corePartTypes[formation][1] | 0x80;
    VC(e)->corePart2->type2 = em2a_corePartTypes[formation][2] | 0x80;
    VC(e)->corePart3->type2 = em2a_corePartTypes[formation][3] | 0x80;
    u8 rnd = Random() & 3;
    u8 idx = rnd + (gameState.playerCount - 1) * 4;
    VP(VC(e)->corePart0)->pattern = em2a_corePatterns[idx][VC(e)->corePart0->type2 & 0xf];
    VP(VC(e)->corePart1)->pattern = em2a_corePatterns[idx][VC(e)->corePart1->type2 & 0xf];
    VP(VC(e)->corePart2)->pattern = em2a_corePatterns[idx][VC(e)->corePart2->type2 & 0xf];
    VP(VC(e)->corePart3)->pattern = em2a_corePatterns[idx][VC(e)->corePart3->type2 & 0xf];
    SoundReq(0xa3);
}

// Creates the four copies of form 2 and picks the real one.
void shadowSet(Entity *e) {
    u8 i;
    u8 pick = Random() & 3;
    u8 flip = Random() & 1;
    for (i = 0; i < 4; i++) {
        Entity *part = GetEnemyWork(0x2a);
        if (part != NULL) {
            part->type = 1;
            part->type2 = i | 0x40;
            VP(part)->slot = flip + i * 2;
            part->parent = e;
            if (i == pick) {
                part->timer = 0xff;
            } else {
                part->timer = 0;
            }
        }
    }
    SoundReq(0xa1);
}

// Takes the nearest player and points the direction away from them.
void nearplcheck(Entity *e) {
    int playerIndex = ObjNearPlCheck(e, 0, 0);
    e->subtimer = playerIndex;
    e->direction = CalculateDirectionToEntity(playerWork[playerIndex].entity, e);
}

// Spawns the jump effect and sound (not for a hidden form 2).
void jumpefectSet(Entity *e) {
    if (e->type == 2 && e->spriteSettings.draw == 0) {
        return;
    }
    Entity *fx = GetSetWork(0x60, 0, 0);
    if (fx != NULL) {
        fx->spriteIndex = 0x81;
        fx->animIndex = (e->type - 1) * 10 + 3;
        fx->x.HALF.HI = e->x.HALF.HI;
        fx->y.HALF.HI = e->y.HALF.HI;
        fx->spriteSettings.palette = e->spriteSettings.palette + 1;
        fx->spriteSettings.drawList = e->spriteSettings.drawList;
        fx->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
        fx->spriteSettings.tileHi = e->spriteSettings.tileHi;
        fx->tileLo = e->tileLo;
        fx->drawFlags.sortPriority = 0;
    }
    SoundReq(0xa7);
}

// Starts the big jump back to the centre.
void bigjumpinit(Entity *e) {
    e->spriteSettings.draw = 1;
    e->hitType = 0x3d;
    e->statusFlags |= 0x80;
    V(e)->hitWindow = 0;
    e->speed = 0x300;
    e->zVelocity = 0x30000;
    e->action = 2;
    e->timer = 0x20;
    e->subtimer = 0;
    if (e->type > 1) {
        InitAnimationForceUpdate(e, (e->type - 1) * 10 + 2);
    } else {
        InitAnimationForceUpdate(e, 2);
    }
}

// Sets the health for the form and the number of players.
void lifeset(Entity *e) {
    e->health = em2a_healthTable[gameState.playerCount - 1][e->type - 1];
}

// Drops items after a knock to the right, more for knocks in quick succession (hitLevel); only while effectTimer runs.
void em2a_ruppyset(Entity *e) {
    if (V(e)->effectTimer == 0) {
        return;
    }
    if (V(e)->hitLevel >= 5) {
        V(e)->hitLevel = 4;
    }
    for (u8 i = 0; em2a_debrisItems[V(e)->hitLevel][i] != 0xff; i++) {
        Entity *debris = ItemSet(e, em2a_debrisItems[V(e)->hitLevel][i]);
        if (debris != NULL) {
            debris->x.HALF.HI -= 8;
            debris->z.HALF.HI = -0x10;
            debris->direction = ((Random() & 7) + 0x14) | 0x80;
            debris->type2 = 1;
        }
    }
}

// Starts a hop towards the player in timer.
void move3Init(Entity *e) {
    V(e)->waitTimer = em2a_waitTimes[Random() & 7];
    e->direction = CalculateDirectionToEntity(e, playerWork[e->timer].entity) & 0x18;
    e->speed = 0x100;
    e->zVelocity = 0x20000;
    InitAnimationForceUpdate(e, (e->type - 1) * 10 + 1);
}

// Keeps the enemy inside the arena, starting a big jump when it gets too far right. Returns bit 0 when x and bit 1 when
// y was limited.
u8 em2a_areaCheck(Entity *e) {
    u8 result = 0;
    if (e->x.HALF.HI < 0x198) {
        e->x.HALF.HI = 0x198;
        result = 1;
    } else if (e->x.HALF.HI > 0x250) {
        if (!(e->type2 & 0x40) && e->z.WORD == 0) {
            bigjumpinit(e);
        }
        if (e->x.HALF.HI > 0x298) {
            e->x.HALF.HI = 0x298;
            result = 1;
        }
    }
    if (e->y.HALF.HI < 0x1a8) {
        e->y.HALF.HI = 0x1a8;
        result |= 2;
    } else if (e->y.HALF.HI > 0x248) {
        e->y.HALF.HI = 0x248;
        result |= 2;
    }
    return result;
}

// Returns the player to hop at next: not the current one (timer) nor one right of x 0x250, or 0xff when there is none.
u8 move3search(Entity *e) {
    u8 i;
    u8 best;
    u16 bestDist = 0xffff;
    best = 0xff;
    for (i = 0; i < gameState.playerCount; i++) {
        if (e->timer != i) {
            Entity *player = playerWork[i].entity;
            if (player->x.HALF.HI < 0x250) {
                s16 dx = player->x.HALF.HI - e->x.HALF.HI;
                s16 dy = player->y.HALF.HI - e->y.HALF.HI;
                dx = -dx;
                dy = -dy;
                if (best == 0xff) {
                    bestDist = dy + dx;
                    best = i;
                } else if (bestDist > (u16)(dy + dx)) {
                    bestDist = dy + dx;
                    best = i;
                }
            }
        }
    }
    return best;
}

// Form 3 is drawn only for one player (flashPlayer).
void flashcheck(Entity *e) {
    if (e->type != 3) {
        return;
    }
    u8 player = localPlayerIndex;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        player = *Knife_Single_SinglePlay_GetInstance();
    }
    if (player == V(e)->flashPlayer) {
        e->spriteSettings.draw = 1;
    } else {
        e->spriteSettings.draw = 0;
    }
}

// Scatters four effect pieces from the position in random directions.
void efectset(Entity *e) {
    for (u8 i = 0; i < 4; i++) {
        Entity *fx = GetSetWork(0xf, 0xd, 0x20);
        if (fx != NULL) {
            ObjPosCopy(e, fx);
            fx->y.HALF.HI -= 0x10;
            fx->speed = (Random() & 0x1f) << 8;
            fx->direction = Random() & 0x1f;
            MoveDir(fx);
        }
    }
}
