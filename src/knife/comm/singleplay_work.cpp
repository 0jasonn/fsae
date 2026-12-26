#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "knife/comm/singleplay_work_api.h"
#include "knife/comm/singleplay_2.h"

// Knife::Single::SinglePlay::SinglePlayWork (the warp pair work item, not the controller singleton), 0x02099da8 to
// 0x02099ed8 and PlayerChange: the constructor, Initialize and PlayerChange. The fields are the two player pointers,
// their data pointers, the entities they point at, and the differences of their positions.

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

