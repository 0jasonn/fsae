#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/single_play.h"
#include "game/keyread.h"

// Knife::Single::SinglePlay controller and formation requests. The object is the SinglePlay singleton (SinglePlayWork
// in single_play.h); the members are plain names, so they are extern "C" taking self.

// SinglePlay::SetContNo(unsigned char) (0x02099550): requests a controller change unless it is the current one
void Knife_Single_SinglePlay_SetContNo(void *self, u8 no) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    if (sp->contNo != no || sp->formationNo != 0) {
        sp->reqKind = 1;
        sp->reqNo = no;
    }
}

// SinglePlay::SetContNoDirect(unsigned char) (0x02099570): changes the controller now
void Knife_Single_SinglePlay_SetContNoDirect(void *self, u8 no) {
    SinglePlayWork *sp;

    u8 changing;

    sp = (SinglePlayWork *)self;
    if (sp->contNo != no) {
        sp->flags07 = sp->flags07 | 1;
        sp->lockedKeys = (keysHeld & ~keysPressed) & 0x803;
    }
    changing = sp->formationNo;
    sp->contNo = no;
    if (changing != 0) {
        sp->flags07 = sp->flags07 | 2;
    }
    sp->formationNo = 0;
    Knife_Single_SinglePlay_InitializeCont(self);
}

// SinglePlay::ChangeContPlayer() (0x020995e4): requests the next controller
void Knife_Single_SinglePlay_ChangeContPlayer(void *self) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    sp->reqKind = 1;
    sp->reqNo = 0xff;
}

// SinglePlay::ChangeContPlayerDirect() (0x020995f8): plays the sound and changes to the other controller now
void Knife_Single_SinglePlay_ChangeContPlayerDirect(void *self) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    SoundReq(0xc5);
    Knife_Single_SinglePlay_SetContNoDirect(self, (sp->contNo + 1) & 1);
}

// SinglePlay::SetFormationNo(unsigned char) (0x02099620, no original name): requests a formation change
void Knife_Single_SinglePlay_SetFormationNo(void *self, u8 no) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    sp->reqKind = 2;
    sp->reqNo = no;
}

// SinglePlay::SetFormationNoDirect(FORMATION_NO) (0x02099630): changes the formation now
void Knife_Single_SinglePlay_SetFormationNoDirect(void *self, u8 no) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    if (no != 0) {
        sp->inFormation = 1;
        if (sp->formationNo == 0) {
            sp->flags07 = sp->flags07 | 4;
        }
    } else {
        sp->inFormation = 0;
        if (sp->formationNo != 0) {
            SoundReq(0xc5);
            sp->flags07 = sp->flags07 | 2;
        }
    }
    sp->formationNo = no;
    Knife_Single_SinglePlay_InitializeFormation(self);
}

// SinglePlay::ChangeFormationNo(PL_WORK_ *, PL_WORK_ *) (0x02099694): requests the next formation
void Knife_Single_SinglePlay_ChangeFormationNo(void *self, PlayerData *player0, PlayerData *player1) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    sp->reqKind = 2;
    sp->reqNo = 0xff;
}

// SinglePlay::ChangeFormationNoDirect(PL_WORK_ *, PL_WORK_ *) (0x020996a8): starts a formation in the direction the
// controlling player faces, unless the partner already walks in one
void Knife_Single_SinglePlay_ChangeFormationNoDirect(void *self, PlayerData *player0, PlayerData *player1) {
    SinglePlayWork *sp;
    s32 facing;

    sp = (SinglePlayWork *)self;
    if (sp->formationNo == 0) {
        facing = sp->contNo != 0 ? player1->entity->animationState : player0->entity->animationState;
        sp->formationNo = ((facing >> 1) + 1) % 4 + 1;
        sp->flags07 = sp->flags07 | 4;
    } else {
        return;
    }
    sp->inFormation = 1;
    Knife_Single_SinglePlay_InitializeFormation(self);
}
