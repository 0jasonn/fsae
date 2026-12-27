#include "engine/functions.h"

#include "actor/enemy/em29.h"
#include "global.h"

// Actor em31: the movement along its script. Its other handlers are in em30.cpp and em31_init.cpp.

extern const EntityFunc em29_stateTable[];
extern const u16 em29_scrollLimitsIn[];
extern const s8 em29_restZ[];
extern const s8 em29_sinkZ[];
extern const u16 em29_scrollLimitsOut[];
extern u8 encntSharedState[];
extern const u8 em31_typeFx[];
extern const u8 em31_randomFx[];
extern const EntityFunc em31_stateTable[];
extern const EntityFunc em31_handlerTable[];
extern const u8 em30_type0Hitbox[];

// Animates and moves by its script (honyaMove); removed when it leaves the box 0x168-0x287 by 0x190-0x25f.
void em31_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    honyaMove(e);
    if ((u16)(e->x.HALF.HI - 0x168) < 0x120) {
        if ((u16)(e->y.HALF.HI - 0x190) < 0xd0) {
            return;
        }
    }
    PutObjWork(e);
}

