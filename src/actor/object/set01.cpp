#include "engine/functions.h"
#include "actor/object/set01.h"
#include "global.h"

// Set object 1 (module set01): what a dying enemy leaves (EmDie): the puff with its item drop, and the longer explosion
// of a boss. type is the enemy, type2 its deathType.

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

extern const s8 set01_bossEffectOffsets[]; // (dx, dy) pairs, indexed by subtimer, moved to the child each frame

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
        ObjPosCopyOfs32(e, child, set01_bossEffectOffsets[e->subtimer * 2] << 16, set01_bossEffectOffsets[e->subtimer * 2 + 1] << 16);
    } else {
        e->timer--;
    }
}
