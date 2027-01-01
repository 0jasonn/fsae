#include "engine/functions.h"
#include "global.h"
#include "actor/object/set43.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"
#include "actor/object/set43_actions.h"
#include "actor/object/object_handlers.h"
#include "actor/object/getarea_api.h"
#include "engine/player.h"

// Actor set43: a wind source that pushes players. It can wait for switch bits, speeds its animation up, blows and slows
// down again. The helpers measure the area it blows into, push the players in it, test its switch and make the gusts.

void set43_init(Entity *e);
void set43_wait(Entity *e);
void set43_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set43_anim6[] = {4, 2, 1, 0, 5, 2, 1, 0, 6, 2, 1, 0, 7, 2, 1, 0x80, 0x10, 0};

static const u16 set43_speeds[] = {192, 256, 320, 384}; // speed by (type >> 4) & 3
// Indexed by action
static const EntityFunc set43_actions[] = {set43_init, set43_wait, set43_kasoku, set43_move, set43_gensoku};
static const s8 setwind_offsets[] = {0, 12, -12, 0, 0, -12, 12, 0}; // (x, y) of the gust per type
static const u16 setwind_speeds[] = {448, 576, 704, 832}; // indexed by subtimer

static const u8 set43_anim0[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0x80, 0x10, 0};
static const u8 set43_anim1[] = {0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0x80, 0x10, 0};
static const u8 set43_anim2[] = {0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0x80, 0x10, 0};
static const u8 set43_anim3[] = {0, 1, 0, 0, 1, 1, 0, 0, 2, 1, 0, 0, 3, 1, 0, 0x80, 0x10, 0};
static const u8 set43_anim4[] = {4, 4, 1, 0, 5, 4, 1, 0, 6, 4, 1, 0, 7, 4, 1, 0x80, 0x10, 0};
static const u8 set43_anim5[] = {4, 3, 1, 0, 5, 3, 1, 0, 6, 3, 1, 0, 7, 3, 1, 0x80, 0x10, 0};
static const u8 set43_anim12[] = {4, 4, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0, 7, 4, 0, 0x80, 0x10, 0};
static const u8 set43_anim7[] = {4, 1, 1, 0, 5, 1, 1, 0, 6, 1, 1, 0, 7, 1, 1, 0x80, 0x10, 0};
static const u8 set43_anim8[] = {0, 4, 2, 0, 1, 4, 2, 0, 2, 4, 2, 0, 3, 4, 2, 0x80, 0x10, 0};
static const u8 set43_anim9[] = {0, 3, 2, 0, 1, 3, 2, 0, 2, 3, 2, 0, 3, 3, 2, 0x80, 0x10, 0};
static const u8 set43_anim10[] = {0, 2, 2, 0, 1, 2, 2, 0, 2, 2, 2, 0, 3, 2, 2, 0x80, 0x10, 0};
static const u8 set43_anim11[] = {0, 1, 2, 0, 1, 1, 2, 0, 2, 1, 2, 0, 3, 1, 2, 0x80, 0x10, 0};
static const u8 set43_anim15[] = {4, 1, 0, 0, 5, 1, 0, 0, 6, 1, 0, 0, 7, 1, 0, 0x80, 0x10, 0};
static const u8 set43_anim13[] = {4, 3, 0, 0, 5, 3, 0, 0, 6, 3, 0, 0, 7, 3, 0, 0x80, 0x10, 0};
static const u8 set43_anim14[] = {4, 2, 0, 0, 5, 2, 0, 0, 6, 2, 0, 0, 7, 2, 0, 0x80, 0x10, 0};

extern const u8 *const set43_anims[] = {
    set43_anim0, set43_anim1, set43_anim2, set43_anim3, set43_anim4, set43_anim5, set43_anim6, set43_anim7,
    set43_anim8, set43_anim9, set43_anim10, set43_anim11, set43_anim12, set43_anim13, set43_anim14, set43_anim15,
};

// Runs the handler of the current action.
void Set43(Entity *e) {
    set43_actions[e->action](e);
}

// set43_init, 0x0206c8b0: sets up the wind/current area from the type bits: counter, map cell attribute pointer, speed,
// direction, and the area rectangle (a 0x10 wide strip in front of the actor).
void set43_init(Entity *e) {
    u8 type;
    Vars_Set43 *v = VARS(Vars_Set43, e);
    BG_BUFF_ *bg;

    e->spriteSettings.draw = 1;
    v->savedCounter = 0x3c * e->timer;
    v->waitCounter = v->savedCounter;
    e->timer = 0x10;
    e->subtimer = 0;
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    v->cellAttr = &bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    v->limit = (e->type >> 4) & 3;
    e->speed = set43_speeds[v->limit];
    if ((e->type & 8) == 0) {
        e->action = 2;
    } else {
        e->action = 1;
        v->typeBits = ParseTypeBits(e->type2);
    }
    type = e->type;
    v->flag = (type >> 6) & 1;
    v->reverse = (type >> 2) & 1;
    e->type = 3 & type;
    e->direction = ((e->type) ^ 2) << 3;
    InitAnimationForceUpdate(e, e->type << 2);
    switch (e->type) {
    case 0:
    case 2:
        v->areaX = e->x.HALF.HI - 0x10;
        v->areaY = e->y.HALF.HI;
        v->areaWidth = 0x20;
        break;
        break;
    case 1:
    case 3:
        v->areaX = e->x.HALF.HI;
        v->areaY = e->y.HALF.HI - 0x10;
        v->areaHeight = 0x20;
    }
}

// Waits for its switch (switchcheck), then starts blowing; with flag it stays on for good.
void set43_wait(Entity *e) {
    if (switchcheck(e) != 0) {
        e->action = 2;
        if (VARS(Vars_Set43, e)->flag != 0) {
            e->linkedEntity = NULL;
        }
    }
}

// set43_kasoku (0x0206ca4c): after the wait counter ran out it steps the animation up every 16 frames until
// subtimer reaches the limit, then switches to action 3.
void set43_kasoku(Entity *e) {
    u8 current;

    if (VARS(Vars_Set43, e)->waitCounter != 0) {
        VARS(Vars_Set43, e)->waitCounter--;
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        current = e->subtimer;
        e->timer = 0x10;
        if (current >= VARS(Vars_Set43, e)->limit) {
            e->action = 3;
            e->subtimer = VARS(Vars_Set43, e)->limit;
        } else {
            e->subtimer++;
            InitAnimationForceUpdate(e, (e->type << 2) + e->subtimer);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// While blowing: spawns a wind effect every 64 frames and pushes players. Slows down when the switch turns off.
void set43_move(Entity *e) {
    if ((frameCounter.frame & 0x3f) == 0) {
        setwind(e);
    }
    if (e->linkedEntity != NULL) {
        if (switchcheck(e) == 0) {
            e->action = 4;
        }
    }
    plmove(e);
    UpdateAnimationSingleFrame(e);
}

// Steps the animation back down every 16 frames (gensoku: slowing down), then returns to action 1.
void set43_gensoku(Entity *e) {
    if (--e->timer == 0) {
        e->timer = 0x10;
        if (0 == e->subtimer) {
            e->action = 1;
            VARS(Vars_Set43, e)->waitCounter = VARS(Vars_Set43, e)->savedCounter;
        } else {
            e->subtimer--;
            InitAnimationForceUpdate(e, (e->type << 2) + e->subtimer);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// getarea (0x0206cb84): searches the area table from e->areaTable in one direction chosen by e->type (records
// 0x40 bytes or 1 byte apart), stores the distance as (distance >> 2) - 8 or (distance << 4) - 8, and keeps its high
// nibble as areaResult.

typedef struct Vars_Getarea {
    /* 00 */ u8 unk_00[0x6c];
    /* 6c */ u8 unk_6c[7];
    /* 73 */ u8 areaResult;     // result of getarea: high nibble of the offset
    /* 74 */ u8 *areaTable;     // record table; records are 0x40 or 1 byte apart
    /* 78 */ u8 unk_78[4];
    /* 7c */ u16 scaledOffset;  // (distance << 4) - 8, used by cases 1 and 3
    /* 7e */ u16 shiftedOffset; // (distance >> 2) - 8, used by cases 0 and 2
} Vars_Getarea;

// Walks the map from areaTable down, left, up or right (type 0 to 3) until a byte that is 0xff or 1 to 0x1f, and stores
// the distance in pixels less 8 (and that value / 16 in areaResult).
void getarea(Entity *e) {
    u8 *p;
    u8 *base;

    base = VARS(Vars_Getarea, e)->areaTable;
    p = base;
    switch (e->type) {
    case 0:
        do {
            p += 0x40;
        } while (*p != 0xff && (u8)(*p - 1) >= 0x1f);
        VARS(Vars_Getarea, e)->shiftedOffset = (((u32)p - (u32)base) >> 2) - 8;
        VARS(Vars_Getarea, e)->areaResult = VARS(Vars_Getarea, e)->shiftedOffset >> 4;
        return;
    case 1:
        do {
            p -= 1;
        } while (*p != 0xff && (u8)(*p - 1) >= 0x1f);
        VARS(Vars_Getarea, e)->scaledOffset = (((u32)base - (u32)p) << 4) - 8;
        VARS(Vars_Getarea, e)->areaResult = VARS(Vars_Getarea, e)->scaledOffset >> 4;
        return;
    case 2:
        do {
            p -= 0x40;
        } while (*p != 0xff && (u8)(*p - 1) >= 0x1f);
        VARS(Vars_Getarea, e)->shiftedOffset = (((u32)base - (u32)p) >> 2) - 8;
        VARS(Vars_Getarea, e)->areaResult = VARS(Vars_Getarea, e)->shiftedOffset >> 4;
        return;
    case 3:
        do {
            p += 1;
        } while (*p != 0xff && (u8)(*p - 1) >= 0x1f);
        VARS(Vars_Getarea, e)->scaledOffset = (((u32)p - (u32)base) << 4) - 8;
        VARS(Vars_Getarea, e)->areaResult = VARS(Vars_Getarea, e)->scaledOffset >> 4;
        return;
    }
}

// plmove (0x0206cc9c): the actor moves with the player-hit test against each of the four players. Vars hold the
// base point (0x78, 0x7a) and the half-range (0x7c, 0x7e) of the actor.
typedef struct Vars_PlMove {
    u8 unk_00[0x78];
    s16 baseX;
    s16 baseY;
    u16 rangeX;
    u16 rangeY;
} Vars_PlMove;

// Pushes each player on e's layer and inside its rectangle (rangeX by rangeY; it extends left for type 1 and up for
// type 2) with e->speed in e->direction.
void plmove(Entity *e) {
    Vars_PlMove *vars;
    s32 x;
    s32 y;

    getarea(e);
    vars = VARS(Vars_PlMove, e);
    switch (e->type) {
    case 0:
    case 3:
        x = vars->baseX;
        y = vars->baseY;
        break;
    case 1:
        x = (s16)((u16)vars->baseX - vars->rangeX);
        y = vars->baseY;
        break;
    case 2:
        x = vars->baseX;
        y = (s16)((u16)vars->baseY - vars->rangeY);
        break;
    }
    if (PlCanRidePlatform(playerWork[0].entity) != 0) {
        if ((playerWork[0].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[0].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[0].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[0].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[1].entity) != 0) {
        if ((playerWork[1].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[1].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[1].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[1].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[2].entity) != 0) {
        if ((playerWork[2].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[2].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[2].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[2].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[3].entity) != 0) {
        if ((playerWork[3].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[3].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[3].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[3].entity, e->speed, e->direction);
                }
            }
        }
    }
}

typedef struct Vars_Switch {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;
    /* 64 */ u8 unk_64[0xe];
    /* 72 */ u8 inverted;
} Vars_Switch;

// Tells whether the actor's switch is on: all its type bits are set in the area mask, or, when inverted, not all of
// them.
int switchcheck(Entity *e) {
    if (VARS(Vars_Switch, e)->inverted) {
        if (VARS(Vars_Switch, e)->typeBits != (VARS(Vars_Switch, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return TRUE;
        }
    } else {
        if (VARS(Vars_Switch, e)->typeBits == (VARS(Vars_Switch, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return TRUE;
        }
    }
    return FALSE;
}

// Creates a gust (set actor 0x4a) beside the actor, blowing by the actor's type at the speed of its subtimer.
void setwind(Entity *e) {
    // Never read, but part of the data of the original
    static const s8 setwind_unusedOffsets[] = {0, -12, 12, 0, 0, 12, -12, 0};
    Entity *wind;

    wind = GetSetWork(0x4a, 0, 0);
    if (wind == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, wind, setwind_offsets[e->type * 2] << 16, setwind_offsets[e->type * 2 + 1] << 16);
    wind->direction = (e->type ^ 2) << 3;
    wind->speed = setwind_speeds[e->subtimer];
}
