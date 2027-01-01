#include "engine/functions.h"
#include "actor/object/set0c.h"
#include "global.h"
#include "actor/object/crystal.h"
#include "actor/object/plate.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "game/cockpitdata.h"
#include "ui/stagesel_common.h"
#include "engine/irq.h"
#include "actor/object/coin.h"
#include "actor/object/setcommon.h"

// Set0d actor (module set0d): the objects of the ranking screen, selected by type through set0d_typeActions: the two
// crystals, the plate, the rupee digits, the coin, the rank plate, the sparkle and the center piece.

extern "C" void coin_init(Entity *e);
void coin_move(Entity *e);
void coin_wait(Entity *e);
void cry1_init(Entity *e);
void cry1_move(Entity *e);
void crystal0(Entity *e);
void crystal1(Entity *e);
void cry1_plate(Entity *e);
void rupee1(Entity *e);
void rupee10(Entity *e);
void rupee100(Entity *e);
void rupee1000(Entity *e);
void rupee10000(Entity *e);
void coin(Entity *e);
void rank_plate(Entity *e);
void center(Entity *e);
void plate_move(Entity *e);
void cry0_init(Entity *e);
void cry0_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set0d_anim0[] = {0, 255, 0, 0x80};
static u8 set0d_anim1[] = {1, 255, 0, 0x80};
static u8 set0d_anim2[] = {2, 255, 0, 0x80};
static u8 set0d_anim3[] = {3, 255, 0, 0x80};
static u8 set0d_anim4[] = {4, 255, 0, 0x80};
static u8 set0d_anim5[] = {5, 255, 0, 0x80};
static u8 set0d_anim6[] = {6, 255, 0, 0x80};
static u8 set0d_anim7[] = {7, 255, 0, 0x80};
static u8 set0d_anim8[] = {8, 255, 0, 0x80};
static u8 set0d_anim9[] = {9, 255, 0, 0x80};
static u8 set0d_anim10[] = {10, 255, 0, 0x80};
static u8 set0d_anim11[] = {11, 255, 0, 0x80};
static u8 set0d_anim12[] = {12, 255, 0, 0x80};
static u8 set0d_anim13[] = {13, 255, 0, 0x80};
static u8 set0d_anim14[] = {14, 255, 0, 0x80};
static u8 set0d_anim15[] = {15, 255, 0, 0x80};
static u8 set0d_anim16[] = {16, 255, 0, 0x80};
static u8 set0d_anim17[] = {17, 255, 0, 0x80};
static u8 set0d_anim18[] = {18, 255, 0, 0x80};
static u8 set0d_anim19[] = {19, 255, 0, 0x80};
static u8 set0d_anim20[] = {20, 255, 0, 0x80};
static u8 set0d_anim21[] = {21, 255, 0, 0x80};
static u8 set0d_coinAnim[] = {
    0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0,
    6, 4, 0, 0, 7, 4, 0, 0, 8, 4, 0, 0, 9, 4, 0, 0, 10, 4, 0, 0, 11, 3, 0, 0,
    11, 1, 0, 0x80, 0x34, 0,
};

static EntityFunc coin_actions[] = {coin_init, coin_move, coin_wait}; // indexed by e->action

static u8 set0d_coinStillAnim[] = {0, 255, 0, 0x80};

static EntityFunc crystal1_actions[] = {cry1_init, cry1_move}; // indexed by e->action

// Indexed by e->type
static EntityFunc set0d_typeActions[] = {
    crystal0, crystal1, cry1_plate, rupee1, rupee10, rupee100, rupee1000, rupee10000, coin, rank_plate, kirakira,
    center,
};
u8 *set0d_coinAnims[] = {set0d_coinAnim, set0d_coinStillAnim};

u8 *set0d_anims[] = {
    set0d_anim0, set0d_anim1, set0d_anim2, set0d_anim3, set0d_anim4, set0d_anim5, set0d_anim6, set0d_anim7,
    set0d_anim8, set0d_anim9, set0d_anim10, set0d_anim11, set0d_anim12, set0d_anim13, set0d_anim14, set0d_anim15,
    set0d_anim16, set0d_anim17, set0d_anim18, set0d_anim19, set0d_anim20, set0d_anim21,
};

static EntityFunc cry1_plate_actions[] = {plate_init_058460, plate_move}; // indexed by e->action
static EntityFunc crystal0_actions[] = {cry0_init, cry0_move}; // indexed by e->action

// Set0d, the dispatcher of the types.
void set0d_typeDispatch(Entity *e) {
    set0d_typeActions[e->type](e);
}

// Runs the handler of the current action.
void crystal0(Entity *e) {
    crystal0_actions[e->action](e);
}

// Sets up the first crystal piece below the player of type2, in that player's colour and translucent.
void cry0_init(Entity *e) {
    u8 action = e->action;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 3;
    e->action = action + 1;
    e->spriteSettings.oamPriority = 3;
    e->spriteSettings.palette = 8 + playerWork[e->type2].paletteBits.color;
    VCRY(e)->spriteWord = (VCRY(e)->spriteWord & ~0xc00) | 0x400;
    e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
    e->y.HALF.HI = playerWork[e->type2].entity->y.HALF.HI + 0x18;
    VCRY(e)->anchorY = e->y.HALF.HI + 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Once, when the piece has risen 0x38 above its anchor, adds the next crystal piece 0x40 below it.
void set_crystal_child(Entity *e) {
    Entity *child;
    if (e->unk_16 != 0) {
        return;
    }
    if (e->y.HALF.HI >= VCRY(e)->anchorY - 0x38) {
        return;
    }
    e->unk_16 = 1;
    child = GetSetWork(0xd, 1, 0);
    if (child == NULL) {
        return;
    }
    child->x.HALF.HI = e->x.HALF.HI;
    child->y.HALF.HI = e->y.HALF.HI + 0x40;
    child->parent = e;
}

// Keeps the first piece 0x18 below its player.
void cry0_move(Entity *e) {
    e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
    e->y.HALF.HI = playerWork[e->type2].entity->y.HALF.HI + 0x18;
    set_crystal_child(e);
}

// Further crystal piece: runs the handler of the current action.
void crystal1(Entity *e) {
    crystal1_actions[e->action](e);
}

// Sets the piece up with the palette of the piece above (parent) and its starting y as anchor.
void cry1_init(Entity *e) {
    u8 action = e->action;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 3;
    e->action = action + 1;
    VCRY(e)->spriteWord = (VCRY(e)->spriteWord & ~0xc00) | 0x400;
    e->spriteSettings.palette = e->parent->spriteSettings.palette;
    VCRY(e)->anchorY = e->y.HALF.HI;
    InitAnimationForceUpdate(e, 1);
}

// Stays 0x40 below the piece above.
void cry1_move(Entity *e) {
    e->x.HALF.HI = e->parent->x.HALF.HI;
    e->y.HALF.HI = e->parent->y.HALF.HI + 0x40;
    set_crystal_child(e);
}

// Rupee count plate of a player: runs the handler of the current action.
void cry1_plate(Entity *e) {
    cry1_plate_actions[e->action](e);
}

// Keeps the plate 0x28 above its player, within screen y 0x10 to 0x90. When the player is above that, the plate stays
// at the top with another animation.
void plate_posY_set(Entity *e) {
    s16 screenY = e->parent->y.HALF.HI - mapState.scrollY;

    if (screenY < 0x10) {
        e->y.HALF.HI = 0x10;
        if (e->animIndex >= 7) {
            return;
        }
        InitAnimationForceUpdate(e, e->animIndex + 5);
    } else {
        e->y.HALF.HI = screenY - 0x28;
        if (e->y.HALF.HI < 0x10) {
            e->y.HALF.HI = 0x10;
        }
        if (e->y.HALF.HI > 0x90) {
            e->y.HALF.HI = 0x90;
        }
    }
}

// plate_init_058460 (0x02058460): sets up the plate actor of player type2: position under the carried actor, the
// animation and the palette bytes of its sprites (the local player of a wireless game gets its own), then spawns five
// child sets
void plate_init_058460(Entity *e) {
    s32 *tbl;
    s32 palette;
    u8 *dst;

    e->action++;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 0;
    e->parent = playerWork[e->type2].entity;
    e->x.HALF.HI = e->parent->x.HALF.HI;
    plate_posY_set(e);
    tbl = (s32 *)(sselCellBlock + *(s32 *)(sselCellBlock + 0x48));
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && e->parent->type == localPlayerIndex) {
        InitAnimationForceUpdate(e, 6);
        dst = sselCellBlock + tbl[6];
        dst[0xf] = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        dst[0xa] = dst[0xf];
        dst = sselCellBlock + tbl[11];
        dst[0xf] = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        dst[0xa] = dst[0xf];
    } else {
        InitAnimationForceUpdate(e, e->parent->type + 2);
        palette = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        *(u8 *)(sselCellBlock + (tbl + e->type2)[2] + 0xa) = palette;
        palette = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        *(u8 *)(sselCellBlock + (tbl + e->type2)[7] + 0xa) = palette;
    }
    VPLATE(e)->limit = gameState.rupees[e->type2];
    VPLATE(e)->count = 0;
    GetSetWork(13, 3, 0)->parent = e;
    GetSetWork(13, 4, 0)->parent = e;
    GetSetWork(13, 5, 0)->parent = e;
    GetSetWork(13, 6, 0)->parent = e;
    GetSetWork(13, 7, 0)->parent = e;
}

// Follows the player and counts the shown rupees up (taskSubStep 1) or shows the total at once (2 and up); removed on
// removeFlag.
void plate_move(Entity *e) {
    plate_posY_set(e);
    if (taskSubStep == 1) {
        if (VPLATE(e)->count < VPLATE(e)->limit) {
            VPLATE(e)->count++;
        }
    } else if (taskSubStep >= 2) {
        VPLATE(e)->count = VPLATE(e)->limit;
    }
    if (effectState.removeFlag != 0) {
        PutObjWork(e);
    }
}

// Common setup of the digit objects of the plate.
void rupee_init(Entity *e) {
    e->action++;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 0;
}

// Puts the digit at offset dx on its plate and shows the digit (count / divisor) % 10.
void rupee_move(Entity *e, s8 dx, u32 divisor) {
    e->spriteSettings.draw = 2;
    e->x.HALF.HI = e->parent->x.HALF.HI + dx - 1;
    e->y.HALF.HI = e->parent->y.HALF.HI + 4;
    if (e->parent->animIndex >= 7) {
        e->y.HALF.HI += 5;
    }
    InitAnimationForceUpdate(e, (VPLATE(e->parent)->count / divisor) % 10 + 0xc);
    if (effectState.removeFlag != 0) {
        PutObjWork(e);
    }
}

// Ones digit of the plate.
void rupee1(Entity *e) {
    if (e->action == 0) {
        rupee_init(e);
    }
    rupee_move(e, 0xc, 1);
}

// Tens digit of the plate.
void rupee10(Entity *e) {
    if (e->action == 0) {
        rupee_init(e);
    }
    rupee_move(e, 0x6, 10);
}

// Hundreds digit of the plate.
void rupee100(Entity *e) {
    if (e->action == 0) {
        rupee_init(e);
    }
    rupee_move(e, 0, 100);
}

// Thousands digit of the plate.
void rupee1000(Entity *e) {
    if (e->action == 0) {
        rupee_init(e);
    }
    rupee_move(e, -6, 1000);
}

// Ten thousands digit of the plate.
void rupee10000(Entity *e) {
    if (e->action == 0) {
        rupee_init(e);
    }
    rupee_move(e, -12, 10000);
}

// Coin that drops on a player: runs the handler of the current action.
void coin(Entity *e) {
    coin_actions[e->action](e);
}

// coin_init (0x020588ac): sets up the coin's sprite, speed and position (above the screen over its player).
extern "C" void coin_init(Entity *e) {
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->action++;
    e->spriteSettings.drawList = 0;
    e->spriteIndex = 0x93;
    e->drawFlags.sortPriority = 2;
    e->direction = 0x10;
    e->speed = 0x40;
    e->tileLo = 0x80;
    e->spriteSettings.tileHi = 1;
    e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
    e->y.HALF.HI = -0x10;
    InitAnimationForceUpdate(e, 0);
    SoundReq(0x215);
}

// Every 8 frames creates a sparkle near e (kirakira = glitter).
void kirakira_set(Entity *e) {
    Entity *child;
    if ((frameState.frameCount & 7) != 0) {
        return;
    }
    child = GetSetWork(0xd, 0xa, 0);
    if (child == NULL) {
        return;
    }
    child->x.HALF.HI = e->x.HALF.HI + (Random() & 7) - 3;
    child->y.HALF.HI = e->y.HALF.HI + (Random() & 7) - 3;
}

// Falls with sparkles and flashing; at y 0x34 it arrives, sets state 4 (item get) for the player and plays two sounds.
void coin_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->y.HALF.HI > 0x34) {
        e->action++;
        InitAnimationForceUpdate(e, 1);
        playerWork[e->type2].state = 4;
        playerWork[e->type2].stateTimer = 0xff;
        SoundReq(0x216);
        SoundReq(0x216 - 0x73);
    }
    kirakira_set(e);
    e->spriteSettings.palette = ((frameState.frameCount & 2) == 0) ? 0 : 3;
}

// Stays flashing and sparkling.
void coin_wait(Entity *e) {
    kirakira_set(e);
    e->spriteSettings.palette = ((frameState.frameCount & 2) == 0) ? 0 : 3;
}

// Rank plate of a player (type2: bits 0-1 player, bits 4-5 rank): appears after (rank + 1) * 0x1e frames with a sound.
void rank_plate(Entity *e) {
    u8 rank;

    if (e->action == 0) {
        e->action++;
        rank = (e->type2 >> 4) & 3;
        e->type2 &= 3;
        e->frameIndex = rank + 0x16;
        e->unk_16 = rank;
        e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
        e->y.HALF.HI = playerWork[e->type2].entity->y.HALF.HI - mapState.scrollY + 0x14;
        e->timer = (rank + 1) * 0x1e;
    }

    if (e->timer == 0) {
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        e->spriteSettings.draw = 2;
        SoundReq(0x217);
    }
}

// One sparkle: falls slowly until its animation ends.
void kirakira(Entity *e) {
    if (e->action == 0) {
        e->action++;
        e->spriteIndex = 0x2a;
        e->drawFlags.sortPriority = 3;
        e->direction = 0x10;
        e->speed = 0x20;
        e->tileLo = 0x3c;
        e->spriteSettings.draw = 2;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.tileHi = 3;
        e->spriteSettings.palette = 1;
        InitAnimationForceUpdate(e, 7);
    }
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if ((e->frame & 0x80) != 0) {
        PutObjWork(e);
    }
}

// Center piece at x 0x98: takes the height of player 0 while the flags of area 0 are clear, then rises to y 0x68.
void center(Entity *e) {
    e->action = 1;
    e->x.HALF.HI = 0x98;
    if (em12_typeMasks[0] != 0) {
        if (e->y.HALF.HI > 0x68) {
            e->y.HALF.HI--;
        }
    } else {
        e->y.HALF.HI = playerWork[0].entity->y.HALF.HI;
    }
}
