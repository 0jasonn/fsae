#ifndef ACTOR_OBJECT_SWORD_MOVE_H
#define ACTOR_OBJECT_SWORD_MOVE_H

#include "engine/entity.h"

// Sword actor helpers called by sword_move
extern const s8 swordSpawnOffsets[]; // 0x020dc73c, (dx, dy) pair per sword animation frame (Entity::frameIndex)
extern const s8 sword_hitEffectOffsets[];     // swordEvent: (dx, dy) of the spark, indexed by the animation state of the sword
extern const s8 sword_eventOffsets[];     // swordEvent: (dx, dy) of the sword tip per frame of the swing
extern s8 sword_sweepStep;             // swordEvent: distance between the two cells compared along the swing

void sword_init(Entity *e);              // 0x0207af94 (sword_init(OBJ_WORK_*), C++ linkage)

extern "C" {
void swordEvent(Entity *e);            // 0x0207b908
}

// Flip bit of the sprite settings word (bit 2 on its own)
typedef struct SwordFlipView {
    u32 low : 2;
    u32 flipX : 1;
    u32 high : 29;
} SwordFlipView;

#endif
