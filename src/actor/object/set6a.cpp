#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// Actor set6a: spawns debris and runs the spawn scripts of mgr.cpp. With objId 0x72 it first waits for switch bits and
// ends after a set time.

typedef struct Vars_Set6a {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // bits from ParseTypeBits(type), tested against em12_typeMasks[areaIndex]
    /* 64 */ u8 unk_64[0xe];
    /* 72 */ u16 counter72; // frames until the next step (reloaded with 0x2d0 / 0xf0)
    /* 74 */ const u16 *statePtr; // points at a u16 that set6a_move2 waits on (0xffff)
    /* 78 */ u16 t78; // countdown in set6a_move, preset to timer * 0x3c by set6a_init
    /* 7c */ Entity *next; // link used to keep the set on a stack of set entities
} Vars_Set6a;

extern const EntityFunc set6a_actions[]; // indexed by e->action
#include "engine/effect_state.h"
#include "engine/em12_type_masks.h"
extern u32 flagBits[]; // one mask per type2
#include "engine/frame_counter.h"
#include "engine/map_state.h"

void getDebu(Entity *e);
void getMgrInfo(Entity *e);
void mgrMove(Entity *e);

// Runs the handler of the current action; paused while effectState.subPhase is not 0 (not for objId 0x72).
void Set6a(Entity *e) {
    if (effectState.subPhase != 0 && e->objId != 0x72) {
        return;
    }
    set6a_actions[e->action](e);
}

// Sets the first interval. objId 0x72 reads its bits and time limit; any other starts at set6a_noop and takes the
// camera.
void set6a_init(Entity *e) {
    if (e->objId == 0x72) {
        e->action = 1;
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1f8;
        VARS(Vars_Set6a, e)->counter72 = 0xf0;
        VARS(Vars_Set6a, e)->typeBits = ParseTypeBits(e->type);
        VARS(Vars_Set6a, e)->t78 = e->timer * 0x3c;
    } else {
        e->action = 3;
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1f8;
        VARS(Vars_Set6a, e)->counter72 = 0xf0;
        mapState.target = e;
    }
}

// Spawns debris every 16 frames; after the interval picks a script and goes to set6a_move2. objId 0x72 waits for its
// bits first, holds the camera, and at the time limit sets the bit of type2 and ends.
void set6a_move(Entity *e) {
    u32 bits;

    if (e->objId == 0x72) {
        bits = VARS(Vars_Set6a, e)->typeBits;
        if (bits != (bits & em12_typeMasks[e->areaIndex])) {
            return;
        }
        if (VARS(Vars_Set6a, e)->t78 == 0) {
            SoundReq(0x10);
            mapState.target = VARS(Vars_Set6a, e)->next;
            em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
            PutObjWork(e);
            return;
        }
        if (VARS(Vars_Set6a, e)->t78 == (u16)(e->timer * 0x3c)) {
            VARS(Vars_Set6a, e)->next = mapState.target;
            mapState.target = e;
            SoundReq(0x800d01a7);
        }
        VARS(Vars_Set6a, e)->t78--;
        if ((frameCounter.frame & 0xf) == 0) {
            getDebu(e);
        }
        VARS(Vars_Set6a, e)->counter72--;
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            return;
        }
        VARS(Vars_Set6a, e)->counter72 = 0x2d0;
        e->action = 2;
        getMgrInfo(e);
    } else {
        if ((frameCounter.frame & 0xf) == 0) {
            getDebu(e);
        }
        VARS(Vars_Set6a, e)->counter72--;
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            return;
        }
        VARS(Vars_Set6a, e)->counter72 = 0x2d0;
        e->action = 2;
        getMgrInfo(e);
    }
}

// Runs the script. Once it has ended, goes back to set6a_move after the interval, else picks another script.
void set6a_move2(Entity *e) {
    if (e->objId == 0x72) {
        if (VARS(Vars_Set6a, e)->t78 != 0) {
            VARS(Vars_Set6a, e)->t78--;
        }
        mgrMove(e);
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            VARS(Vars_Set6a, e)->counter72--;
        }
        if (*VARS(Vars_Set6a, e)->statePtr != 0xffff) {
            return;
        }
        if (VARS(Vars_Set6a, e)->counter72 == 0) {
            e->action = 1;
            VARS(Vars_Set6a, e)->counter72 = 0xf0;
            return;
        }
        getMgrInfo(e);
    } else {
        mgrMove(e);
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            VARS(Vars_Set6a, e)->counter72--;
        }
        if (*VARS(Vars_Set6a, e)->statePtr != 0xffff) {
            return;
        }
        if (VARS(Vars_Set6a, e)->counter72 == 0) {
            e->action = 1;
            VARS(Vars_Set6a, e)->counter72 = 0xf0;
            return;
        }
        getMgrInfo(e);
    }
}

// Empty: the actor waits here. (Provisional name.)
void set6a_noop(Entity *e) {
}
