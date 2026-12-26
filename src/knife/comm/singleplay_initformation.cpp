#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "types.h"
#include "knife/comm/single_play.h"

// Knife::Single::SinglePlay initializers and the warp info setter, 0x02099cec to 0x02099da8. The log list is the C++
// member SinglePlayLogList::Initialize at 0x0209a060 (mangled in symbols.txt).


// SinglePlay::InitializeFormation() (0x02099cec): clears the formation state and initializes the log list
void Knife_Single_SinglePlay_InitializeFormation(void *self) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    sp->partnerState = 0;
    sp->stateArg2 = 0;
    sp->stateArg1 = 0;
    sp->stateArg0 = 0;
    sp->unk_0c = 0;
    sp->unk_0b = 0;
    sp->partnerCell = 0xffff;
    sp->unk_0f = 0;
    ((Knife::Single::SinglePlay::SinglePlayLogList *)sp->logList)->Initialize();
}

// SinglePlay::InitializeCont() (0x02099d28): clears the controller state, the log list and the player fields
void Knife_Single_SinglePlay_InitializeCont(void *self) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    sp->formationChanging = 0;
    sp->unk_0b = 0;
    sp->partnerState = 0;
    sp->stateArg2 = 0;
    sp->stateArg1 = 0;
    sp->stateArg0 = 0;
    sp->partnerCell = 0xffff;
    sp->unk_0f = 0;
    ((Knife::Single::SinglePlay::SinglePlayLogList *)sp->logList)->Initialize();
    playerWork[0].interactDelay = 0;
    playerWork[1].interactDelay = 0;
    sp->objMoveY = 0;
    sp->objMoveX = 0;
    sp->moveObj = NULL;
    sp->objMoveMask = 0;
}

// SinglePlay::SetWarpInfo(unsigned char, unsigned char) (0x02099d88): stores the pair when none is set yet or the
// player bit of the controller matches the first value
void Knife_Single_SinglePlay_SetWarpInfo(void *self, u8 first, u8 second) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    if (sp->warpPlayerMask == 0 || first == (1 << sp->contNo)) {
        sp->warpPlayerMask = first;
        sp->warpId = second;
    }
}
