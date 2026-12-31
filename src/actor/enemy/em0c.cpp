#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em00.h"
#include "actor/enemy/em12.h"
#include "game/em0c_3.h"

// Actor em0c, a fixed shooter that fires at a player inside its sensor box; event flags start, stop or remove it.

void em0c_init(Entity *e);
void em0c_stop(Entity *e);
void em0c_wait(Entity *e);

static const EntityFunc em0c_actions[] = {em0c_init, em0c_stop, em0c_wait, em0c_shoot};
// Em0c timer table, indexed by the low nibble of the placed timer byte
static const u8 em0c_timers[] = {0x30, 0x60, 0x80, 0xb0};

// Main of em0c: the same check of the counter as Em0a and Em0b, then the handler of the current action.
void Em0c(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em0c_actions[e->action](e);
}

// em0c_init(OBJ_WORK_*), 0x0202c5fc: the placed timer byte holds the type (high nibble) and an index into the timer
// table (low nibble); the low six bits of the placed x are the direction and those of the placed y select the entry in
// the area's info table, which gives the spawn cell and the sensor box. The action starts at 1 (type bit 0 set) or 2;
// the subtimer is the timer, plus a random 0..3 when direction bit 5 is set.
void em0c_init(Entity *e) {
    s16 y;
    Em0cSensor *sensor = VARS(Em0cSensor, e);

    sensor->typeBits = ParseTypeBits(e->type);
    sensor->typeBits2 = ParseTypeBits(e->type2);
    e->type = (e->timer >> 4) & 0xf;
    e->timer = em0c_timers[e->timer & 0xf];
    e->direction = e->x.HALF.HI & 0x3f;
    y = e->y.HALF.HI;
    const u8 *info = GetInfoAdrs(e->areaIndex, (y >> 6) & 0x3f);
    s32 infoIndex = (e->y.HALF.HI & 0x3f) * 6;
    const u8 *entry = info + infoIndex;
    e->x.HALF.HI = (entry[0] << 4) + 8 + areaOrigins[e->areaIndex * 2];
    e->y.HALF.HI = (entry[1] << 4) + 8 + areaOriginsY[e->areaIndex * 2];
    ResolveCollisionLayer(e);

    sensor->boxX = areaOrigins[e->areaIndex * 2] + (entry[2] << 4);
    sensor->boxY = areaOriginsY[e->areaIndex * 2] + (entry[3] << 4);
    sensor->boxWidth = (entry[4] << 4) + 0x10;
    sensor->boxHeight = (entry[5] << 4) + 0x10;

    if ((e->type & 1) == 0) {
        e->action = 2;
    } else {
        e->action = 1;
        e->subtimer = e->timer + (Random() & 3);
    }
    if ((e->direction & 0x20) == 0) {
        e->subtimer = e->timer;
    } else {
        e->subtimer = e->timer + (Random() & 3);
    }
}

// Stop: when the flags at 0x74 are all inside the mask of the area, the action becomes 2.
void em0c_stop(Entity *e) {
    u32 flags;
    u32 masked;

    flags = *(u32 *)((u8 *)e + 0x74);
    masked = flags & em12_typeMasks[e->areaIndex];
    if (flags == masked) {
        e->action = 2;
    }
}

// Counts the subtimer down (action 3 at zero). Type bit 1: removed once the flags at 0x78 are all inside the mask of
// the area. Type 1: back to action 1 when the flags at 0x74 are no longer inside the mask.
void em0c_wait(Entity *e) {
    u32 flags;
    u32 masked;

    e->subtimer -= 1;
    if (e->subtimer == 0) {
        e->action = 3;
    }
    if ((e->type & 2) != 0) {
        flags = *(u32 *)((u8 *)e + 0x78);
        masked = flags & em12_typeMasks[e->areaIndex];
        if (flags != masked) {
            return;
        }
        PutObjWork(e);
        return;
    }
    if (e->type != 1) {
        return;
    }
    flags = *(u32 *)((u8 *)e + 0x74);
    masked = flags & em12_typeMasks[e->areaIndex];
    if (flags != masked) {
        e->action = 1;
    }
}

// em0c_shoot(e) (0x0202c80c): when the target player is inside the sensor box of the actor and the player area check
// fails, the actor fires a shot (EmGetTama) in the direction it faces (or at the target when bit 0x20 of the direction
// is set) and steps its action back. In a wireless game the target is chosen by the frame counter, otherwise by the
// single-player index; the single-player case uses areacheck2.
void em0c_shoot(Entity *e) {
    Entity *target;
    Entity *shot;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        target = playerWork[frameCounter.frame & 3].entity;
        if (target == NULL) {
            return;
        }
        if ((u32)(target->x.HALF.HI - VARS(Em0cSensor, e)->boxX) > VARS(Em0cSensor, e)->boxWidth ||
            (u32)(target->y.HALF.HI - VARS(Em0cSensor, e)->boxY) > VARS(Em0cSensor, e)->boxHeight) {
            return;
        }
        if (areacheck(e) == 0) {
            return;
        }
        shot = EmGetTama(e, 1, 0);
        if (shot == NULL) {
            return;
        }
        if (!(e->direction & 0x20)) {
            shot->direction = e->direction;
            e->subtimer = e->timer;
        } else {
            shot->direction = GetFacingDirection(e, target);
            e->subtimer = e->timer + (Random() & 3);
        }
        e->action -= 1;
    } else {
        target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        if (target == NULL) {
            return;
        }
        if ((u32)(target->x.HALF.HI - VARS(Em0cSensor, e)->boxX) > VARS(Em0cSensor, e)->boxWidth ||
            (u32)(target->y.HALF.HI - VARS(Em0cSensor, e)->boxY) > VARS(Em0cSensor, e)->boxHeight) {
            return;
        }
        if (areacheck2(e) == 0) {
            return;
        }
        shot = EmGetTama(e, 1, 0);
        if (shot == NULL) {
            return;
        }
        if (!(e->direction & 0x20)) {
            shot->direction = e->direction;
            e->subtimer = e->timer;
        } else {
            shot->direction = GetFacingDirection(e, target);
            e->subtimer = e->timer + (Random() & 3);
        }
        e->action -= 1;
    }
}
