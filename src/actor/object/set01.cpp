#include "engine/functions.h"
#include "actor/object/set01.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Set object 1 (module set01): what a dying enemy leaves (EmDie): the puff with its item drop, and the longer explosion
// of a boss. type is the enemy, type2 its deathType.

void set01_init(Entity *e);
void set01_boss(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set01_anim[] = {
    0, 2, 0, 0, 1, 4, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0,
    6, 2, 0, 0, 6, 255, 0, 0x80, 4, 0,
};

// (dx, dy) pairs, indexed by subtimer
static s8 set01_bossEffectOffsets[] = {0, 0, 16, 16, -16, -12, -8, 20, 20, -16, 16, 16, -16, -12, 0, 0};
extern const u8 *const set01_anims[] = {set01_anim};

// 8 items per row: two rows (timer parity) for each stage level 0..3
static const u8 set01_bossDropTypes[] = {
    1, 1, 1, 1, 2, 2, 2, 3, 1, 1, 1, 2, 2, 2, 2, 6, 1, 1, 1, 2, 2, 2, 2, 3, 1, 1, 1, 2, 2, 2, 3, 3, 1, 1, 1, 2, 2, 2,
    3, 3, 1, 1, 2, 2, 2, 3, 3, 6, 1, 1, 2, 2, 2, 3, 3, 3, 1, 1, 2, 2, 2, 3, 3, 6,
};
// Handler of every action
static const EntityFunc set01_actions[] = {set01_init, set01_spawnRandom, set01_boss, set01_boss2};
static u8 set01_bossDropZVelocities[] = {48, 64, 80, 96}; // z velocity (<< 12) of the dropped items
// (x, y) pairs by stage, for the objects that follow the boss
static const u16 set01_bossChildPositions[] = {504, 504, 504, 504, 504, 432, 504, 424, 504, 504, 504, 504, 504, 504};

// Runs the handler of the current action.
void Set01(Entity *e) {
    set01_actions[e->action](e);
}

// Sets up the puff (timer: the player whose item level is used). With type2 bit 0 sets up the boss explosion instead
// and picks the drop row from the time played (under 1, 3 or 5 minutes).
void set01_init(Entity *e) {
    Entity *child;
    if ((e->type2 & 1) != 0) {
        e->action = 2;
        e->timer = 0x1e;
        e->subtimer = 8;
        SoundReq(0x80010000);
        SoundReq(0x2e);
        if (gameState.frameCount < 0xe10) {
            VSET01(e)->stageLevel = 3;
            return;
        }
        if (gameState.frameCount < 0x2a30) {
            VSET01(e)->stageLevel = 2;
            return;
        }
        if (gameState.frameCount < 0x4650) {
            VSET01(e)->stageLevel = 1;
        }
        return;
    }
    e->action = 1;
    e->spriteSettings.draw = 1;
    if (e->timer != 0xff) {
        e->timer = (u32)e->timer % gameState.playerCount; // unsigned divide in the original
    }
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(5);
    if (e->type == 0x12) {
        e->spriteSettings.draw = 0;
        child = GetSetWork(0x20, 0, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
        }
    }
}

// At the end of the puff drops the item picked from the drop table of the enemy and the player's item level, then
// removes itself.
void set01_spawnRandom(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0x80) {
        if (e->timer < 4) {
            u8 randomIndex = Random() & 0x1f;
            u8 slot = set01_dropTables[set01_dropTableByType[e->type]][gameState.itemLevel[e->timer]][randomIndex];
            if (slot != 0xff && e->type2 == 0) {
                Entity *child = GetSetWork(0, slot, 1);
                if (child != NULL) {
                    ObjPosCopy(e, child);
                }
            }
        }
        PutObjWork(e);
    }
}

// Boss explosion: a puff every 10 frames at the next offset; after the last one removes the boss (child) and goes on to
// the drops.
void set01_boss(Entity *e) {
    Entity *child;

    if (e->timer == 0) {
        child = GetSetWork(0xf, 1, 0x20);
        if (child == NULL) {
            return;
        }
        e->timer = 10;
        e->subtimer--;
        if (e->subtimer == 0) {
            e->action = 3;
            e->timer = 2;
            SoundReq(0x10);
            PutObjWork(e->child);
        }
        ObjPosCopyOfs32(e, child, set01_bossEffectOffsets[e->subtimer * 2] << 16,
                        set01_bossEffectOffsets[e->subtimer * 2 + 1] << 16);
    } else {
        e->timer--;
    }
}

// Drops two rings of 8 items, then creates the objects that follow the boss at the place of the stage, four more items,
// sets bit 0 of the flags of area 0 and removes itself.
void set01_boss2(Entity *e) {
    Entity *child;
    const u8 *row;
    u8 i;
    u8 index;

    if (e->timer != 0) {
        e->timer--;
        row = set01_bossDropTypes + ((VSET01(e)->stageLevel << 4) + ((e->timer & 1) << 3));
        index = Random() & 7;
        for (i = 0; i < 8; i++) {
            child = GetSetWork(0, row[index], 1);
            if (child != NULL) {
                child->direction = (((i * 2) + (e->timer << 4)) & 0x1f) | 0x80;
                child->speed = 0x60;
                child->zVelocity = set01_bossDropZVelocities[Random() & 3] << 12;
                ObjPosCopy(e, child);
            }
            index = (index + 1) & 7;
        }
        return;
    }
    if (e->type == 0x2c) {
        child = GetSetWork(0x67, 1, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
        }
    }
    if (e->type != 0xf) {
        child = GetSetWork(4, 0, 0);
    } else {
        child = GetSetWork(0x66, 0, 0);
    }
    if (child != NULL) {
        child->x.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2];
        child->y.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2 + 1];
        child->layer = 0x4000;
    }
    for (i = 0; i < 4; i++) {
        child = GetSetWork(0, 7, 1);
        if (child != NULL) {
            child->x.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2];
            child->y.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2 + 1];
            child->layer = 0x4000;
        }
    }
    em12_typeMasks[0] |= 1;
    PutObjWork(e);
}
