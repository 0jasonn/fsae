#include "engine/functions.h"
#include "global.h"
#include "engine/misc.h"
#include "engine/effect_state.h"
#include "engine/display_state.h"
#include "actor/object/zeldafade.h"
#include "actor/object/key.h"
#include "game/keyclear_api.h"
#include "game/circlewindow.h"
#include "engine/irq.h"
#include "engine/sine_table.h"

// Actor set31, the objects of the door select screen: silver doors, cursor, keys, cloud, lever, button prompts and the
// left/right cursor. Most of them are placed from set31_placeByType (x, y and frame per type).

void door_silver_init(Entity *e);
void door_silver_wait(Entity *e);
void door_silver_vanish(Entity *e);
void door_silver_fade(Entity *e);
void door_silver(Entity *e);
void door_cursor(Entity *e);
void key_silver(Entity *e);
void key_plate(Entity *e);
void kumo0(Entity *e);
void key_kazan(Entity *e);
void lever(Entity *e);
void abutton(Entity *e);
void pwait(Entity *e);
void breturn(Entity *e);
void lr_cursor(Entity *e);
void kumo0_init(Entity *e);
void kumo0_move(Entity *e);
void cursor_init(Entity *e);
void cursor_move(Entity *e);
void cursor_effect(Entity *e);
void cursor_wait(Entity *e);
void key_init(Entity *e);
void key_move(Entity *e);
void key_plate_init(Entity *e);
void plate_appear(Entity *e);
void plate_wait(Entity *e);
void plate_out(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set31_anim0[] = {9, 6, 0, 0, 10, 6, 0, 0, 11, 6, 0, 0, 12, 6, 0, 0x80, 0x10, 0};
static const u8 set31_anim1[] = {13, 6, 0, 0, 14, 6, 0, 0, 15, 6, 0, 0, 16, 6, 0, 0x80, 0x10, 0};
static const u8 set31_anim2[] = {17, 8, 0, 0, 18, 8, 0, 0, 19, 8, 0, 0, 18, 8, 0, 0x80, 0x10, 0};
static const u8 set31_anim3[] = {0, 6, 0, 0, 1, 6, 0, 0, 2, 6, 0, 0, 3, 6, 0, 0x80, 0x10, 0};
static const u8 set31_anim4[] = {4, 8, 0, 0, 5, 8, 0, 0, 6, 8, 0, 0, 7, 8, 0, 0x80, 0x10, 0};

// Start x, start y, animation per type2
static u8 cursor_initByType2[][3] = {{161, 74, 0}, {128, 44, 1}, {94, 74, 0}};
// Indexed by action
static EntityFunc door_silver_actions[] = {door_silver_init, door_silver_wait, door_silver_vanish, door_silver_fade};
extern const u8 *const set31_anims[] = {set31_anim0, set31_anim1, set31_anim2, set31_anim3, set31_anim4};

static EntityFunc cursor_actions[] = {cursor_init, cursor_move, cursor_effect, cursor_wait}; // indexed by action
static EntityFunc kumo0_actions[] = {kumo0_init, kumo0_move}; // indexed by action
static EntityFunc key_kazanActions[] = {key_init, key_move}; // indexed by action
// X, y and frame of every type
static s16 set31_placeByType[] = {
    160, 88, 1,     96, 88, 0,      128, 72, 2,     161, 74, 0,     128, 44, 1,     128, 120, 7,
    128, 120, 8,    128, 120, 4,    128, -16, 3,    120, 8, 5,      120, 8, 6,      0, 0, 0,
    271, 192, 0,    232, 176, 0,    128, 88, 0,     0, 176, 0,      0, 176, 0,
};
static EntityFunc plate_actions[] = {key_plate_init, plate_appear, plate_wait, plate_out}; // indexed by action
static u8 key_paletteByType2[] = {0, 2, 1}; // palette offset per type2 in scene 1
// Indexed by type
static EntityFunc set31_typeHandlers[] = {
    door_silver, door_silver, door_silver, door_cursor, NULL, key_silver, key_silver, key_silver, key_plate, kumo0,
    kumo0, key_kazan, lever, abutton, pwait, breturn, lr_cursor,
};

// Set31: runs the handler of e->type.
void Set31(Entity *e) {
    set31_typeHandlers[e->type](e);
}

// Runs the handler of the silver door's current action.
void door_silver(Entity *e) {
    door_silver_actions[e->action](e);
}

// door_silver_init (0x020692a8): advances the action, sets the sprite priority bits and places the door from the
// per-type position table.
void door_silver_init(Entity *e) {
    e->action++;
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = 2;
    e->spriteSettings.draw = 2;
    s16 *row = &set31_placeByType[e->type * 3];
    e->x.HALF.HI = row[0];
    e->y.HALF.HI = row[1];
    e->frameIndex = row[2];
}

// Once effectState.progress is 3 or more and this door is the selected one, makes it translucent, starts a 16-frame
// fade out and plays sound 0x7f.
void door_silver_wait(Entity *e) {
    if (effectState.progress < 3) {
        return;
    }
    if (effectState.selection != e->type2) {
        return;
    }
    e->action++;
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
    displayState.blendCnt = 0x3f40;
    displayState.blendAlpha = 0x10;
    e->timer = 0x10;
    SoundReq(0x7f);
}

// door_silver_vanish, 0x02069378. Fades the display for the 16 frames of the timer; when it ends the door hides, moves
// to the position given by type2 and the effect state is set to 4.
void door_silver_vanish(Entity *e) {
    static u8 door_silver_endPositions[] = {152, 72, 120, 56, 88, 72}; // (x, y) per type2

    displayState.blendAlpha = e->timer | ((0x10 - e->timer) << 8);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action++;
    *(u32 *)&e->spriteSettings &= ~0xc00;
    e->spriteSettings.draw = 0;
    e->x.HALF.HI = door_silver_endPositions[e->type2 * 2];
    e->y.HALF.HI = door_silver_endPositions[e->type2 * 2 + 1];
    effectState.progress = 4;
}

// door_silver_fade, 0x020693fc: when the door-silver flag reaches 5, start the fade and count it up.
void door_silver_fade(Entity *e) {
    if (effectState.progress != 5) {
        return;
    }
    ZeldaFadeSet(e, 0);
    effectState.progress++;
}

// Actor fields of the cursor.
typedef struct Vars_Cursor {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u16 circleRadius; // grows by 4 per frame while the circle window opens
} Vars_Cursor;

// Cursor of the door select screen: runs the handler of the current action.
void door_cursor(Entity *e) {
    cursor_actions[e->action](e);
}

// Places the cursor and starts its animation from cursor_initByType2[type2].
void cursor_init(Entity *e) {
    u8 nextAction = e->action + 1;
    u8 *init;
    e->action = nextAction;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    init = cursor_initByType2[e->type2];
    e->x.HALF.HI = init[0];
    e->y.HALF.HI = init[1];
    InitAnimationForceUpdate(e, init[2]);
}

// Shown only while effectState.selection equals its type2; removed when effectState.progress is 1.
void cursor_move(Entity *e) {
    u32 flag;
    if (effectState.selection == e->type2) {
        flag = 2;
    } else {
        flag = 0;
    }
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~3) | (flag & 3);
    UpdateAnimationSingleFrame(e);
    if (effectState.progress == 1) {
        PutObjWork(e);
    }
}

// Opens a circle window around the cursor, the radius growing 4 pixels a frame up to 0x12c, together with a fade; then
// goes to the next action.
void cursor_effect(Entity *e) {
    Vars_Cursor *v = VARS(Vars_Cursor, e);
    UpdateAnimationSingleFrame(e);
    switch (e->subAction) {
    case 0:
        InitCircleWindow(0x1f, 0x3f);
        MakeCircleWindow(e->x.HALF.HI, e->y.HALF.HI, 0);
        v->circleRadius = 0;
        FadeSet(2, 8);
        e->subAction++;
        break;
    case 1:
        if (v->circleRadius < 0x12c) {
            v->circleRadius += 4;
            MakeCircleWindow(e->x.HALF.HI, e->y.HALF.HI, v->circleRadius);
        } else {
            u8 nextAction = e->action + 1;
            e->subAction = 0;
            e->action = nextAction;
            StopEffectWindow();
        }
        break;
    }
}

// Animates until effectState.progress reaches 2, then removes itself.
void cursor_wait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (effectState.progress < 2) {
        return;
    }
    PutObjWork(e);
}


void key_pos_set(Entity *e);

// On its first frame places itself and takes its frame from the entry of its type (set31_placeByType).
void key_silver(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action != 0) {
        return;
    }
    nextAction = action + 1;
    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 1;
    pos = set31_placeByType + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// Runs the handler of the current action.
void key_plate(Entity *e) {
    plate_actions[e->action](e);
}

// Takes its position and frame from the entry of its type (set31_placeByType).
void key_plate_init(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    nextAction = action + 1;
    e->action = nextAction;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.draw = 2;
    pos = set31_placeByType + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// Moves down 4 pixels a frame to y = 8, then starts a wait of 0x5a frames.
void plate_appear(Entity *e) {
    e->y.HALF.HI += 4;
    if (e->y.HALF.HI < 8) {
        return;
    }
    e->y.HALF.HI = 8;
    e->action++;
    e->timer = 0x5a;
}

// Counts the timer down and then goes to the next action.
void plate_wait(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action++;
    }
}

// Moves up 4 pixels a frame and is removed above y = -0x20.
void plate_out(Entity *e) {
    e->y.HALF.HI -= 4;
    if (e->y.HALF.HI >= -0x20) {
        return;
    }
    PutObjWork(e);
}

// Cloud: runs the handler of the current action.
void kumo0(Entity *e) {
    kumo0_actions[e->action](e);
}

// Sets up the cloud: direction 8, a random speed from 0x40 to 0x7f and the frame of its type.
void kumo0_init(Entity *e) {
    u8 nextAction = e->action + 1;
    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 3;
    e->spriteSettings.drawList = 3;
    e->direction = 8;
    e->speed = (Random() & 0x3f) + 0x40;
    e->frameIndex = (set31_placeByType + e->type * 3)[2];
}

// Moves the cloud and wraps it from x above 0x140 to x = -0x80.
void kumo0_move(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI > 0x140) {
        e->x.HALF.HI = -0x80;
    }
}

// Runs the handler of the current action.
void key_kazan(Entity *e) {
    key_kazanActions[e->action](e);
}

// Places e on the circle around (0x80, 0x6c): radius effectState.stepTimer, angle posIndex.
void key_pos_set(Entity *e) {
    u8 index = VARS(Vars_Key, e)->posIndex;
    u8 scale = effectState.stepTimer;
    e->x.HALF.HI = ((scale * trigTable[index + 0x40]) >> 8) + 0x80;
    e->y.HALF.HI = ((scale * trigTable[index]) >> 8) + 0x6c;
}

// key_init, 0x0206983c: key of the intro; its palette depends on the scene state (effectState.selection), its start delay
// and the position on the circle on type2.
void key_init(Entity *e) {
    static u8 key_frameByType2[] = {2, 0, 1};

    Vars_Key *v = VARS(Vars_Key, e);
    e->action++;
    e->spriteIndex = 0x8d;
    e->frameIndex = key_frameByType2[e->type2];
    e->tileLo = 0x30;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.tileHi = 2;
    switch (effectState.selection) {
    case 0:
        e->spriteSettings.palette = 0xb;
        break;
    case 1:
        CgLoad(0x24);
        e->spriteSettings.palette = key_paletteByType2[e->type2] + 0xb;
        break;
    case 2:
        e->spriteSettings.palette = 0xc;
        break;
    }
    e->timer = e->type2 * 0x15 + 0x3c;
    v->posIndex = 0x6a - e->type2 * 0x2a;
    key_pos_set(e);
}

// After its delay, moves along the circle by effectState.stepIndex each frame; removed with a sound once
// effectState.progress reaches 2.
void key_move(Entity *e) {
    Vars_Key *v = VARS(Vars_Key, e);
    if (effectState.progress >= 2) {
        SoundReq(0x200);
        PutObjWork(e);
        return;
    }
    if (e->timer != 0) {
        e->timer--;
        if (e->type2 == 0) {
            SoundReq(0x7e);
        }
        return;
    }
    v->posIndex += effectState.stepIndex;
    key_pos_set(e);
}

// Shows animation 2 at the position of its type until effectState.progress reaches 1.
void lever(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->spriteSettings.palette = 5;
        pos = set31_placeByType + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 2);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Shows sprite 0x6b at the position of its type until effectState.progress reaches 1.
void abutton(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteIndex = 0x6b;
        e->tileLo = 0x40;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->spriteSettings.tileHi = 2;
        e->spriteSettings.palette = 5;
        pos = set31_placeByType + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 0);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Blinks sprite 0x4e (16 frames on, 16 off) at the position of its type until effectState.progress reaches 1.
void pwait(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->drawFlags.sortPriority = 3;
        e->spriteIndex = 0x4e;
        e->tileLo = 0x80;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.tileHi = 3;
        e->spriteSettings.palette = 1;
        pos = set31_placeByType + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
    }
    e->spriteSettings.draw = (frameState.frameCount & 0x10) ? 2 : 0;
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Shows sprite 0xb2 at (8, 0xa0) until effectState.progress reaches 1.
void breturn(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = 8;
        e->y.HALF.HI = 0xa0;
    }
    e->spriteIndex = 0xb2;
    e->spriteSettings.palette = 8;
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Cursor of choice type2: placed and animated by its type2, drawn while effectState.selection equals type2,
// removed once effectState.progress reaches 1.
void lr_cursor(Entity *e) {
    u16 xByType[] = {153, 120, 86};
    u16 yByType[] = {58, 28, 58};
    u16 animByType[] = {3, 4, 3};
    u8 nextAction;
    if (e->action == 0) {
        nextAction = e->action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = xByType[e->type2] + 8;
        e->y.HALF.HI = yByType[e->type2] + 0x10;
        InitAnimationForceUpdate(e, animByType[e->type2]);
    }
    e->spriteIndex = 0xb3;
    e->spriteSettings.palette = 6;
    e->spriteSettings.draw = (effectState.selection == e->type2) ? 2 : 0;
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}
