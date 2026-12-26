#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "knife/comm/singleplay_work_api.h"

// Knife::Single::SinglePlay::SinglePlayWork (the warp pair work item, not the controller singleton), 0x02099da8 to
// 0x02099ed8 and PlayerChange: the constructor, Initialize and PlayerChange. The fields are the two player pointers,
// their data pointers, the entities they point at, and the differences of their positions.

typedef struct SpWorkPair {
    PlayerData *player0;    // 0x00
    PlayerData *player1;    // 0x04
    void *data0;            // 0x08: data_0212caf0 or data_0212cb60
    void *data1;            // 0x0c
    Entity *entity0;        // 0x10: player0->entity
    Entity *entity1;        // 0x14: player1->entity
    u16 heldKeys;             // 0x18
    u16 pressedKeys;             // 0x1a
    u16 prevKeysOn;             // 0x1c
    u16 followKeys;             // 0x1e
    u16 targetX;             // 0x20
    u16 targetY;             // 0x22
    s16 diffX;              // 0x24: entity0 x minus entity1 x (negated by PlayerChange)
    s16 diffY;              // 0x26
    s16 distX;              // 0x28: absolute diffX
    s16 distY;              // 0x2a: absolute diffY
    u16 targetDiffX;             // 0x2c
    u16 targetDiffY;             // 0x2e
    u16 targetDistX;             // 0x30
    u16 targetDistY;             // 0x32
    u16 nearRangeX;             // 0x34
    u16 nearRangeY;             // 0x36
    u8 moveMode;              // 0x38
    u8 unk_39;              // 0x39
    u8 nearFlag;            // 0x3a: set when both distances are below 0x20
    u8 logAdded;              // 0x3b
    u8 speedDiffers;              // 0x3c
} SpWorkPair;

extern u8 data_0212cb60[];

// SinglePlayWork::SinglePlayWork() (0x02099da8): clears the pointers, then the halfword and byte fields
void Knife_Single_SinglePlay_SinglePlayWork_SinglePlayWork(void *self) {
    SpWorkPair *w;

    w = (SpWorkPair *)self;
    w->player0 = NULL;
    w->player1 = NULL;
    w->data0 = NULL;
    w->data1 = NULL;
    w->entity0 = NULL;
    w->entity1 = NULL;
    w->heldKeys = 0;
    w->prevKeysOn = 0;
    w->followKeys = 0;
    w->targetX = 0;
    w->targetY = 0;
    w->diffX = 0;
    w->diffY = 0;
    w->distX = 0;
    w->distY = 0;
    w->targetDiffX = 0;
    w->targetDiffY = 0;
    w->targetDistX = 0;
    w->targetDistY = 0;
    w->nearRangeX = 0;
    w->nearRangeY = 0;
    w->moveMode = 0;
    w->unk_39 = 0;
    w->nearFlag = 0;
    w->logAdded = 0;
    w->speedDiffers = 0;
}

