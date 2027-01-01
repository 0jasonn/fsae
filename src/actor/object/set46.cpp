#include "engine/functions.h"
#include "global.h"
#include "actor/object/set46.h"
#include "actor/object/kumo_big.h"
#include "actor/object/tenku_kumo.h"
#include "actor/object/ss.h"
#include "actor/object/effect_tuto0.h"
#include "actor/object/effect_tori.h"
#include "actor/object/effect_mori.h"
#include "actor/object/effect_cave2.h"
#include "engine/display_state.h"
#include "engine/irq.h"
#include "engine/player.h"
#include "actor/object/key_3.h"
#include "actor/object/effect_init.h"
#include "engine/objaffine.h"
#include "actor/object/ssel_tobira_api.h"
#include "knife/app/knife_app.h"

// Set actor 0x46: the pictures and effects of the stage select screen and of the scenes around it, a handler per type:
// clouds, the panel and cursor, the effects that show what a stage looks like (bird, forest, cave, sky, volcano and
// so on), the keys, the particles and beams of the memory scenes, the stage doors. set_pos puts an actor at the fixed
// position of its type. The empty set actor 0x47 follows the handlers.

void effect_thunder_init(Entity *e);
void effect_thunder_move(Entity *e);
void effect_beam2_init(Entity *e);
void effect_beam2_move(Entity *e);
void effect_pika_init(Entity *e);
void effect_pika_move(Entity *e);
void effect_omoide_end_init(Entity *e);
void effect_omoide_end_move(Entity *e);
void effect_rock_init(Entity *e);
void effect_rock_move(Entity *e);
void effect_omoideon_init(Entity *e);
void effect_omoideon_move(Entity *e);
void pleasewait(Entity *e);
void effect_tenku(Entity *e);
void effect_kazan(Entity *e);
void effect_mori2(Entity *e);
void effect_tokishin(Entity *e);
void effect_syurenjyo(Entity *e);
void effect_thunder(Entity *e);
void effect_rock(Entity *e);
void effect_omoideon(Entity *e);
void effect_particle(Entity *e);
void effect_beam1(Entity *e);
void effect_beam2(Entity *e);
void effect_beam3(Entity *e);
void effect_pika(Entity *e);
void effect_omoide_end(Entity *e);
void ssel_tobira(Entity *e);
void effect_mori2_move(Entity *e);
void effect_beam3_init(Entity *e);
void effect_beam3_move(Entity *e);
void effect_particle_init(Entity *e);
void effect_particle_move(Entity *e);
void ssel_tobira_move(Entity *e);
void effect_tokishin_move(Entity *e);
void effect_syurenjyo_move(Entity *e);
void effect_beam1_init(Entity *e);
void effect_beam1_move(Entity *e);

static EntityFunc effectThunderTable[] = {effect_thunder_init, effect_thunder_move};
// (x, y) of the cursor by stage select entry, used when it is set up
static u16 ssCurAnimBoundsA[] = {230, 142, 176, 114, 58, 118, 96, 48, 136, 104, 232, 104, 208, 40};
static EntityFunc effectBeam2Table[] = {effect_beam2_init, effect_beam2_move};
// (x, y) of the cursor by stage select entry, used when it slides to another entry
static u16 ssCurAnimBoundsB[] = {230, 142, 176, 114, 58, 118, 96, 48, 136, 104, 232, 104, 208, 40};
static EntityFunc effectPikaTable[] = {effect_pika_init, effect_pika_move};
static EntityFunc tenkuKumoTable[] = {tenku_kumo_init, tenku_kumo_move}; // indexed by action
static EntityFunc kumoBig1Table[] = {kumo_big0_init, kumo_big1_move}; // indexed by action
static EntityFunc effectOmoideEndTable[] = {effect_omoide_end_init, effect_omoide_end_move};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set46_anim9[] = {13, 16, 0, 0, 14, 16, 0, 0, 15, 16, 0, 0, 14, 16, 0, 0x80, 0x10, 0};

static EntityFunc effectRockTable[] = {effect_rock_init, effect_rock_move};
// Key marks, by stage select cursor: shift and mask of the key bits in fieldBits
static u8 keyTypeShiftTable[] = {0, 2, 0, 4, 0, 0, 0};
static u8 keyTypeMaskTable[] = {0, 12, 3, 48, 0, 0, 0};
static EntityFunc kumoBig0Table[] = {kumo_big0_init, kumo_big0_move}; // indexed by action

static u8 set46_anim13[] = {
    25, 24, 0, 0, 26, 32, 0, 0, 27, 32, 0, 0, 28, 32, 0, 0, 29, 32, 0, 0, 30, 16, 0, 0,
    31, 16, 0, 0x80, 8, 0,
};
static u8 set46_anim16[] = {39, 8, 0, 0, 40, 8, 0, 0, 41, 8, 0, 0, 42, 8, 0, 0x80, 4, 0};
static u8 set46_anim3[] = {3, 255, 0, 0x80, 4, 0};

static EntityFunc effectOmoideonTable[] = {effect_omoideon_init, effect_omoideon_move};
static EntityFunc effectCave2Table[] = {effect_tuto0_init, effect_cave2_move}; // indexed by action
// (x, y) pairs indexed by type
static const s16 set46PosTable[] = {
    64, 120, 192, 120, 208, 24, 208, 40, 232, 72, 120, 152, 128, 168, 230, 142, 232, 128, 224, 160, 192, 104, 192, 96,
    48, 128, 64, 40, 168, 104, 64, 72, 48, 88, 0, 0, 0, 0, 168, 104, 0, 0, 0, 0, 120, 88, 216, 80, 64, 64, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
// Indexed by type
static EntityFunc set46Table[] = {
    kumo_big0, kumo_big1, tenku_kumo, tenku_kumo, tenku_kumo, pleasewait, ss_panel, ss_cursor, effect_tuto0,
    effect_tuto0, effect_tuto0, effect_tori, effect_tuto0, effect_tuto0, effect_mori, effect_tuto0, effect_cave2,
    effect_tenku, effect_kazan, effect_mori2, key_frame, key_child, effect_tokishin, effect_syurenjyo, effect_thunder,
    effect_rock, effect_omoideon, effect_particle, effect_beam1, effect_beam2, effect_beam3, effect_pika,
    effect_omoide_end, ssel_tobira,
};
static EntityFunc effectMori2Table[] = {effect_tuto0_init, effect_mori2_move};
static EntityFunc effectTuto0Table[] = {effect_tuto0_init, effect_tuto0_move}; // indexed by action
// Frame of the key mark by stage select cursor
static u8 keyTypeFrameIndexTable[] = {0, 59, 60, 58, 0, 0, 0};
// x, y, direction and speed of the birds that take off
static BirdRecord effect_mori_birdRecords[] = {
    {168, 80, 16, 64}, {136, 120, 4, 64}, {200, 104, 28, 64}, {200, 104, 23, 64},
};
// (dx, dy) of the 24 scroll steps of the sky
static s8 effect_tenku_scrollSteps[] = {
    -2, -1, -4, -2, -6, -2, -8, -3, -9, -1, -10, 0, -9, 1, -8, 3, -6, 2, -4, 2, -2, 1, 0, 0, 2, -1, 4, -2, 6, -2, 8,
    -3, 9, -1, 10, 0, 9, 1, 8, 3, 6, 2, 4, 2, 2, 1, 0, 0,
};
static EntityFunc effectBeam3Table[] = {effect_beam3_init, effect_beam3_move};
static EntityFunc effectParticleTable[] = {effect_particle_init, effect_particle_move};
static EntityFunc sselTobiraTable[] = {ssel_tobira_init, ssel_tobira_move};
static EntityFunc effectTokishinTable[] = {effect_tokishin_init, effect_tokishin_move};
// Frame of the key frame (minus the player count) by stage select cursor
static u8 keyFrameBaseTable[] = {52, 52, 52, 52, 52, 52, 52};
static EntityFunc effectMoriTable[] = {effect_mori_init, effect_mori_wait, effect_mori_move}; // indexed by action
static EntityFunc effectSyurenjyoTable[] = {effect_syurenjyo_init, effect_syurenjyo_move};
static EntityFunc effectToriTable[] = {effect_tori_init, effect_tori_move}; // indexed by action

static u8 set46_anim15[] = {34, 12, 0, 0, 35, 12, 0, 0, 36, 12, 0, 0, 37, 12, 0, 0, 38, 12, 0, 0x80, 0x14, 0};
static u8 set46_anim18[] = {
    6, 4, 0, 0, 7, 4, 0, 0, 8, 4, 0, 0, 9, 4, 0, 0, 10, 4, 0, 0, 11, 4, 0, 0,
    12, 4, 0, 0, 13, 4, 0, 0x80, 0x20, 0,
};

static EntityFunc ssCursorTable[] = {ss_cur_init, ss_cur_move}; // indexed by action
// Palette of the key mark: by the key bits (0 to 2), then by stage select cursor (from 4)
static u8 keyTypeBankTable[] = {0, 14, 4, 0, 0, 2, 1, 0, 0, 0, 0};
static EntityFunc effectBeam1Table[] = {effect_beam1_init, effect_beam1_move};

// Runs the handler of its type.
void Set46(Entity *e) {
    set46Table[e->type](e);
}

// Moves the actor to the position of its type in set46PosTable.
void set_pos(Entity *e) {
    e->x.HALF.HI = set46PosTable[e->type * 2];
    e->y.HALF.HI = set46PosTable[e->type * 2 + 1];
}

// Big clouds of the stage select screen (kumo = cloud): one drifts off to the left, one to the right.

// Left cloud: runs the handler of the current action.
void kumo_big0(Entity *e) {
    kumoBig0Table[e->action](e);
}

// Places the cloud by type (set_pos) with a delay of 0x1e frames; also the init of the right cloud.
void kumo_big0_init(Entity *e) {
    u8 nextAction = e->action + 1;

    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0x1e;
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// After the delay moves 2 pixels a frame to the left and is removed past x -0x78.
void kumo_big0_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->x.HALF.HI -= 2;
    if (e->x.HALF.HI > -0x78) {
        return;
    }
    PutObjWork(e);
}

// Right cloud: runs the handler of the current action.
void kumo_big1(Entity *e) {
    kumoBig1Table[e->action](e);
}

// After the delay moves 2 pixels a frame to the right and is removed at x 0x198.
void kumo_big1_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->x.HALF.HI += 2;
    if (e->x.HALF.HI < 0x198) {
        return;
    }
    PutObjWork(e);
}

// The clouds of a sky scene (tenku: sky, kumo: cloud).

// Runs the handler of the current action.
void tenku_kumo(Entity *e) {
    tenkuKumoTable[e->action](e);
}

// Sets up a translucent (type 4: opaque) cloud of its type, shifted by the scroll offset.
void tenku_kumo_init(Entity *e) {
    int nextAction = e->action + 1;
    u32 settings = *(u32 *)&e->spriteSettings;

    settings = (settings & ~3) | 1;
    settings = (settings & ~0xc000) | 0x8000;
    settings = (settings & ~0xc0000000) | 0x80000000;
    settings = (settings & ~0xf0000) | 0x50000;
    *(u32 *)&e->spriteSettings = settings;
    if (e->type != 4) {
        *(u32 *)&e->spriteSettings = (settings & ~0xc00) | 0x400;
    }
    e->action = nextAction;
    set_pos(e);
    e->x.HALF.HI += effectState.tenkuScroll;
    InitAnimationForceUpdate(e, e->type);
}

// Follows the scroll offset; the cloud turns opaque while a zelda fade is not finished.
void tenku_kumo_move(Entity *e) {
    set_pos(e);
    e->x.HALF.HI += effectState.tenkuScroll;
    if (ZeldaFadeFlagGet() == 0) {
        *(u32 *)&e->spriteSettings &= ~0xc00;
    }
}

// pleasewait, 0x0206d7dc: the "please wait" blinker. The first frame it sets up its sprite and moves 8 pixels
// down-right; afterwards it shows itself while subtimer is set and flips subtimer every 17 frames.
void pleasewait(Entity *e) {
    if (e->action == 0) {
        e->spriteSettings.oamPriority = 0;
        e->action++;
        e->spriteIndex = 0x4e;
        e->spriteSettings.drawList = 0;
        e->drawFlags.sortPriority = 3;
        e->tileLo = 0x80;
        e->x.HALF.HI += 8;
        e->y.HALF.HI += 8;
        e->timer = 0;
        e->subtimer = 0;
        e->spriteSettings.draw = 0;
    }
    e->spriteSettings.palette = 0;
    if (0 != e->subtimer) {
        e->spriteSettings.draw = 2;
    } else {
        e->spriteSettings.draw = 0;
    }
    e->timer++;
    if (e->timer > 0x10) {
        e->subtimer ^= 1;
        e->timer = 0;
    }
}

// Panel and cursor actors of the stage select (ss).

// Shows the panel on the first frame, then animates it.
void ss_panel(Entity *e) {
    if (e->action == 0) {
        u8 nextAction = e->action + 1;

        e->action = nextAction;
        e->spriteSettings.draw = 2;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        set_pos(e);
        InitAnimationForceUpdate(e, e->type);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

// Runs the handler of the current action.
void ss_cursor(Entity *e) {
    ssCursorTable[e->action](e);
}

// Sets the cursor up at the current entry, still hidden, with its child (set actor 0x46).
void ss_cur_init(Entity *e) {
    u8 nextAction = e->action + 1;

    e->action = nextAction;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 1;
    e->unk_16 = KNIFE_CURSOR_INDEX();
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
    ObjAnimMoveSet(e, &ssCurAnimBoundsA[KNIFE_CURSOR_INDEX() * 2], 1);
    e->spriteSettings.draw = 0;
    e->child = GetSetWork(0x46, 0x14, 0);
    e->child->parent = e;
}

// Slides the cursor when the entry changes; once it has arrived shows the child for entries 1 to 5.
void ss_cur_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->spriteSettings.draw = 1;
    if (e->unk_16 != KNIFE_CURSOR_INDEX()) {
        e->unk_16 = KNIFE_CURSOR_INDEX();
        ObjAnimMoveSet(e, &ssCurAnimBoundsB[KNIFE_CURSOR_INDEX() * 2], 0x18);
        e->child->spriteSettings.draw = 0;
    }
    if (ObjAnimMoveLine(e) == 0) {
        return;
    }
    if (KNIFE_CURSOR_INDEX() == 0) {
        return;
    }
    if (KNIFE_CURSOR_INDEX() < 6) {
        e->child->spriteSettings.draw = 1;
    }
}

// Stage select effect tuto0. Its init is also used by cave2 and mori2.

// Runs the handler of the current action.
void effect_tuto0(Entity *e) {
    effectTuto0Table[e->action](e);
}

// Sets up the effect: timer 0x78, start delay of 8 frames, position and animation by type (type 0xa at a lower
// priority).
void effect_tuto0_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    int nextAction = e->action + 1;
    settings = (settings & ~0xc000) | 0xc000;
    settings = (settings & ~0xc0000000) | 0x40000000;
    *(u32 *)&e->spriteSettings = settings;
    e->action = nextAction;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        *(u32 *)&e->spriteSettings = (settings & ~0xc0000000) | 0x80000000;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// Appears after the start delay and animates; removed once the stage select cursor leaves type2.
void effect_tuto0_move(Entity *e) {
    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Stage select effect tori (tori = bird): a bird that flies across.

// Runs the handler of the current action; removes the object once type2 no longer matches the stage select cursor.
void effect_tori(Entity *e) {
    effectToriTable[e->action](e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Sets the draw priority, starts animation type and a flight time of 0xf0 frames.
void effect_tori_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    u8 action = e->action;
    int nextAction;

    settings = (settings & ~0xc000) | 0x4000;
    settings = (settings & ~0xc0000000) | 0x40000000;
    settings &= ~3;
    nextAction = action + 1;
    e->action = nextAction;
    *(u32 *)&e->spriteSettings = settings | 1;
    e->timer = 0xf0;
    InitAnimationForceUpdate(e, e->type);
}

// Flies with its speed and direction; after 0xf0 frames sets type2 to 0xff so that effect_tori removes it.
void effect_tori_move(Entity *e) {
    u8 timer;

    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->type2 = 0xff;
    }
}

// Stage select effect mori (mori = forest): birds that take off at random times.

// Runs the handler of the current action; removes the object once the stage select cursor leaves type2.
void effect_mori(Entity *e) {
    effectMoriTable[e->action](e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Sets the draw priority, position and animation by type, with a start delay of 8 frames.
void effect_mori_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    u8 action = e->action;
    int nextAction;

    settings = (settings & ~0xc000) | 0x8000;
    settings &= ~0xc0000000;
    nextAction = action + 1;
    e->action = nextAction;
    *(u32 *)&e->spriteSettings = settings | 0x40000000;
    e->timer = 1;
    e->subtimer = 8;
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// After the start delay counts timer down, then creates a bird and goes on to the animation (move).
void effect_mori_wait(Entity *e) {
    u8 timer;

    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = 0x10;
        e->action++;
        birdSet(e);
    }
}

// Spawns one bird from a random record of the table and turns its heading by a random step of -2..+2.
void birdSet(Entity *e) {
    BirdRecord *record = &effect_mori_birdRecords[Random() & 3];
    Entity *bird = GetSetWork(0x46, 0xb, e->type2);

    if (bird == NULL) {
        return;
    }
    bird->x.HALF.HI = record->x;
    bird->y.HALF.HI = record->y;
    bird->direction = record->direction;
    bird->speed = record->speed & 0xff;
    switch (Random() & 0xf) {
    case 0:
        bird->direction += 1;
        break;
    case 1:
        bird->direction -= 1;
        break;
    case 2:
        bird->direction += 2;
        break;
    case 3:
        bird->direction -= 2;
        break;
    }
    bird->direction &= 0x1f;
}

// Animates; after timer frames goes back to the wait with a random new time of 0 to 120 frames.
void effect_mori_move(Entity *e) {
    u8 timer = e->timer;

    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = (Random() & 0xf) << 3;
        e->action--;
    }
    UpdateAnimationSingleFrame(e);
}

// Stage select effect cave2: an animation that repeats while the cursor is on its entry.

// Runs the handler of the current action.
void effect_cave2(Entity *e) {
    effectCave2Table[e->action](e);
}

// Appears after the start delay (subtimer) and restarts its animation every 0x78 frames; removed once the stage select
// cursor leaves type2.
void effect_cave2_move(Entity *e) {
    u8 timer;

    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = 0x78;
        InitAnimationForceUpdate(e, e->type);
    }
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// effect_tenku, 0x0206de60: after a 0xc frame delay scrolls the sky layer (BG1) by the step table every frame and
// moves to the next step every 16th frame; it removes itself when its type2 no longer matches the cursor index.
void effect_tenku(Entity *e) {
    if (e->subtimer < 0xc) {
        e->subtimer++;
        return;
    }
    if (e->action == 0) {
        e->action = 1;
        e->timer = 0;
    }
    displayState.bg[1].scrollX += effect_tenku_scrollSteps[e->timer * 2];
    displayState.bg[1].scrollY += effect_tenku_scrollSteps[e->timer * 2 + 1];
    if ((frameState.frameCount & 0xf) == 0) {
        e->timer = e->timer == 0x17 ? 0 : e->timer + 1;
    }
    if (e->type2 != KNIFE_CURSOR_INDEX()) {
        PutObjWork(e);
    }
}

// Stage select effect kazan (kazan = volcano): palette animation of the background.

// Loads the next of 6 palettes into palette slot 0xf every 12 frames. Once the stage select cursor leaves type2, puts
// the normal palette back and removes itself.
void effect_kazan(Entity *e) {
    // Offsets of the palette blocks inside the resource, indexed by subtimer
    static u16 kazanPalOffsetTable[] = {96, 64, 32, 0, 32, 64};
    u8 timer;

    if (e->action == 0) {
        e->action = e->action + 1;
        e->timer = 0xc;
        e->subtimer = 0;
    }
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        u8 *resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x34);
        CgPalletSet((u16 *)(resource + kazanPalOffsetTable[e->subtimer]), 0xf, 1);
        e->timer = 0xc;
        e->subtimer = (e->subtimer == 5) ? 0 : e->subtimer + 1;
    }
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    CgPalletSet((u16 *)(KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x33) + 0x1e0), 0xf, 1);
    PutObjWork(e);
}

// Stage select effect mori2: a second forest animation.

// Runs the handler of the current action.
void effect_mori2(Entity *e) {
    effectMori2Table[e->action](e);
}

// Appears after the start delay (subtimer) and animates; removed once the stage select cursor leaves type2.
void effect_mori2_move(Entity *e) {
    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Keys of the stage select screen: the frame beside the parent object and one key mark per player in
// it.

// On the first frame creates the key marks. Then follows its parent with the picture for the selected stage and the
// player count; off screen for stage select entries 4 and 5.
void key_frame(Entity *e) {
    u8 action = e->action;

    switch (action) {
    case 0:
        e->action = action + 1;
        e->drawFlags.sortPriority = 0;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        key_child_set(e);
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    e->frameIndex = gameState.playerCount + keyFrameBaseTable[KNIFE_CURSOR_INDEX()] - 2;
    e->x.HALF.HI = e->parent->x.HALF.HI + 0x1c;
    e->y.HALF.HI = e->parent->y.HALF.HI - 8;
    if (KNIFE_CURSOR_INDEX() == 4 || KNIFE_CURSOR_INDEX() == 5) {
        e->y.HALF.HI = 0xff;
        e->x.HALF.HI = 0xff;
    }
}

// Key mark of player type2: follows the frame (parent) and shows that player's mark for the selected stage.
void key_child(Entity *e) {
    u8 action = e->action;

    switch (action) {
    case 0:
        e->action = action + 1;
        e->spriteSettings.drawList = 1;
        e->drawFlags.sortPriority = 1;
        e->spriteSettings.oamPriority = 1;
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    e->spriteSettings.draw = e->parent->spriteSettings.draw;
    e->x.HALF.HI = e->parent->x.HALF.HI + 0xa + e->type2 * 0xb;
    e->y.HALF.HI = e->parent->y.HALF.HI + 0x10;
    key_type_set(e);
}

// Creates one key mark (set object 0x46 type 0x15) for each player and makes e its parent.
void key_child_set(Entity *e) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        Entity *child = GetSetWork(0x46, 0x15, i);
        if (child != NULL) {
            child->parent = e;
        }
    }
}

// Reads the bits of player type2 for the selected stage (fieldBits) and picks the picture and palette; hidden when none
// is set.
void key_type_set(Entity *e) {
    u8 flags;

    u8 m = keyTypeMaskTable[KNIFE_CURSOR_INDEX()]; u8 k = gameState.slots[e->type2].fieldBits; flags = k & m;
    if (flags == 0) {
        e->spriteSettings.draw = 0;
        return;
    }
    flags >>= keyTypeShiftTable[KNIFE_CURSOR_INDEX()];
    e->frameIndex = keyTypeFrameIndexTable[KNIFE_CURSOR_INDEX()];
    e->spriteSettings.palette = (flags != 3) ? keyTypeBankTable[flags] : keyTypeBankTable[KNIFE_CURSOR_INDEX() + 4];
}

// Stage select effect tokishin.

// Runs the handler of the current action.
void effect_tokishin(Entity *e) {
    effectTokishinTable[e->action](e);
}

// Sets up the effect: start delay of 8 frames, position and animation by type (type 0xa is drawn at priority 2).
void effect_tokishin_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        e->spriteSettings.oamPriority = 2;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// Appears after the start delay and animates; removed once the stage select cursor leaves type2.
void effect_tokishin_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
    e->spriteIndex = 0x6a;
}

// Stage select effect syurenjyo (syurenjyo = training ground).

// Runs the handler of the current action.
void effect_syurenjyo(Entity *e) {
    effectSyurenjyoTable[e->action](e);
}

// Sets up the effect: start delay of 8 frames, position and animation by type (type 0xa is drawn at priority 2).
void effect_syurenjyo_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        e->spriteSettings.oamPriority = 2;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// Appears after the start delay and animates; removed once the stage select cursor leaves type2.
void effect_syurenjyo_move(Entity *e) {
    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 8;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
    e->spriteIndex = 0x6a;
}

// Thunder effect: a flash at one of five points.

// Runs the handler of the current action.
void effect_thunder(Entity *e) {
    effectThunderTable[e->action](e);
}

// Places the effect at the point of its type2 and starts animation type.
void effect_thunder_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    // Position by type2
    s32 xs[] = {140, 200, 230, 224, 223};
    s32 ys[] = {-4, -12, 20, 2, 0};
    e->x.HALF.HI = xs[e->type2];
    e->y.HALF.HI = ys[e->type2];
    InitAnimationForceUpdate(e, e->type);
}

// Animates and removes itself after 0x1d frames.
void effect_thunder_move(Entity *e) {
    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 7;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    e->timer = e->timer + 1;
    if (e->timer == 0x1d) {
        PutObjWork(e);
    }
}

// Falling rock effect.

// Runs the handler of the current action.
void effect_rock(Entity *e) {
    effectRockTable[e->action](e);
}

// Places the rock and starts animation type; the frame counter of type2 starts 10 frames below 0.
void effect_rock_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    effectPhaseTable[e->type2] = e->timer - 10;
    e->x.HALF.HI = 0xe0;
    e->y.HALF.HI = 0x40;
    if (e->type2 == 7) {
        e->x.HALF.HI = 0xff;
    }
    InitAnimationForceUpdate(e, e->type);
}

// Types 0 to 3 fall on their own curve, computed from the frame counter effectPhaseTable[type2], and are removed after
// 15 or 20 frames; type 7 is not drawn and only waits 0x5a frames.
void effect_rock_move(Entity *e) {
    s32 phase;

    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 7;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    switch (e->type2) {
    case 0:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xe4 - phase / 2;
        e->y.HALF.HI = 0x4e + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 20;
        if (effectPhaseTable[e->type2] > 20) {
            PutObjWork(e);
        }
        break;
    case 1:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xee + phase / 2;
        e->y.HALF.HI = 0x52 + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 10;
        if (effectPhaseTable[e->type2] > 15) {
            PutObjWork(e);
        }
        break;
    case 2:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xea + phase / 3;
        e->y.HALF.HI = 0x4a + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 30;
        if (effectPhaseTable[e->type2] > 20) {
            PutObjWork(e);
        }
        break;
    case 3:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xe0 - phase / 3;
        e->y.HALF.HI = 0x4c + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 30;
        if (effectPhaseTable[e->type2] > 15) {
            PutObjWork(e);
        }
        break;
    case 7:
        effectPhaseTable[e->type2] = effectPhaseTable[e->type2] + 1;
        if (effectPhaseTable[e->type2] > 0x5a) {
            PutObjWork(e);
        }
        return;
    default:
        break;
    }
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
}

// Effect omoideon: an animation in the middle of the screen that ends by its frame number.

// Runs the handler of the current action.
void effect_omoideon(Entity *e) {
    effectOmoideonTable[e->action](e);
}

// Places the effect at (0x78, 0x58) and starts animation type.
void effect_omoideon_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x58;
    InitAnimationForceUpdate(e, e->type);
}

// Animates until graphics frame 0x60 is reached, then removes itself.
void effect_omoideon_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->frameIndex != 0x60) {
        return;
    }
    PutObjWork(e);
}

// Particle effect: particles that circle on ellipses, one size and speed per type2.

// Runs the handler of the current action.
void effect_particle(Entity *e) {
    effectParticleTable[e->action](e);
}

// Starts animation type and clears the frame counter of type2.
void effect_particle_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Moves the particle along its ellipse (centre, radii and angle speed from the tables of type2) and removes it after
// about 0x400 frames.
void effect_particle_move(Entity *e) {
    int kind;
    int kindForY;
    int off;
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    s32 speeds[] = {4, 2, 3, 5, 4, 2, 3, 5};
    kind = e->type2;
    e->timer = e->timer + (u8)speeds[kind];
    off = ((u16)(e->timer * 255) >> 4) * 2;
    s32 xBases[] = {120, 122, 118, 114, 120, 122, 118, 114, 120, 122, 118, 114};
    s32 yBases[] = {88, 90, 86, 88, 78, 80, 76, 78, 78, 80, 76, 78};
    s32 xDivs[] = {236, 230, 240, 232, 226, 236, 230, 240, 232, 206};
    s32 yDivs[] = {254, 248, 258, 250, 234, 254, 248, 258, 250, 234};

    e->x.HALF.HI = xBases[kind] + 0x12 + sinCosTable[off + 1] / xDivs[kind];
    kindForY = e->type2;
    e->y.HALF.HI = yBases[kindForY] + 8 + sinCosTable[off] / yDivs[kindForY];
    e->spriteSettings.draw = 1;
    e->y.HALF.HI += 9;
    UpdateAnimationSingleFrame(e);
    if (effectPhaseTable[e->type2]++ > 0x400) {
        PutObjWork(e);
    }
}

// Beam effect 1: a beam that rises from one of three points.

// Runs the handler of the current action.
void effect_beam1(Entity *e) {
    effectBeam1Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam1_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    // Position by type2
    s32 xs[] = {128, 144, 136};
    s32 ys[] = {104, 104, 96};
    e->x.HALF.HI = xs[e->type2];
    e->y.HALF.HI = ys[e->type2] - 0xc;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates and moves up 8 pixels a frame; removed once above the top of the screen.
void effect_beam1_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->timer++;
    e->y.HALF.HI = e->y.HALF.HI - 8;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->y.HALF.HI >= -8) {
        return;
    }
    PutObjWork(e);
}

// Beam effect 2: beams at one of six points, the first three of them rising.

// Runs the handler of the current action.
void effect_beam2(Entity *e) {
    effectBeam2Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam2_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    // Position by type2
    s32 xs[] = {128, 144, 136, 128, 144, 136};
    s32 ys[] = {104, 104, 96, 104, 104, 96};
    e->x.HALF.HI = xs[e->type2];
    e->y.HALF.HI = ys[e->type2] - 0x8;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates; beams of type2 0 to 2 move up 8 pixels a frame and are removed once above the top of the screen.
void effect_beam2_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->timer++;
    if (e->type2 <= 2) { e->y.HALF.HI = e->y.HALF.HI - 8; }
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->y.HALF.HI >= -8) {
        return;
    }
    PutObjWork(e);
}

// Beam effect 3: a beam that stays at one of three points for a fixed time.

// Runs the handler of the current action.
void effect_beam3(Entity *e) {
    effectBeam3Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam3_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    // Position by type2
    s32 xs[] = {128, 144, 136};
    s32 ys[] = {104, 104, 96};
    e->x.HALF.HI = xs[e->type2];
    e->y.HALF.HI = ys[e->type2] - 0x4;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates in place. It is meant to remove itself after 0x258 frames, but timer is a byte, so that never happens.
void effect_beam3_move(Entity *e) {
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteIndex = 0xb0;
    e->timer = e->timer + 1;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->timer <= 0x258) {
        return;
    }
    PutObjWork(e);
}

// Effect pika (pika = flash): a sprite that rises from one of three points.

// Runs the handler of the current action.
void effect_pika(Entity *e) {
    effectPikaTable[e->action](e);
}

// Places the effect at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_pika_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    // Position by type2
    s32 xs[] = {128, 144, 136};
    s32 ys[] = {104, 104, 96};
    e->x.HALF.HI = xs[e->type2];
    e->y.HALF.HI = ys[e->type2] - 0xc;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates and moves up 8 pixels a frame; removed once above the top of the screen.
void effect_pika_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->timer++;
    e->y.HALF.HI = e->y.HALF.HI - 8;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->y.HALF.HI >= -8) {
        return;
    }
    PutObjWork(e);
}

// Effect omoide_end (omoide = memory): a one-time animation in the middle of the screen.

// Runs the handler of the current action.
void effect_omoide_end(Entity *e) {
    effectOmoideEndTable[e->action](e);
}

// Places the effect at (0x78, 0x61) and starts animation type.
void effect_omoide_end_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x58;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
}

// Animates and removes itself after 0xf0 frames.
void effect_omoide_end_move(Entity *e) {
    u8 timer;

    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer + 1;
    if (timer == 0xf0) {
        PutObjWork(e);
    }
}

// A door (tobira) of the stage select.

// Runs the handler of the current action.
void ssel_tobira(Entity *e) {
    sselTobiraTable[e->action](e);
}

// ssel_tobira_init (0x0206f190): stage select door. Places it and picks its animation from the flags of the
// players; the third door depends on the keys and on what all players have reached.
void ssel_tobira_init(Entity *e) {
    u16 xs[] = {160, 188, 160}; // position of the three doors
    u16 ys[] = {92, 92, 28};
    int offset = 0;
    int n = 0;
    e->action++;
    e->y.HALF.HI = ys[e->type2];
    e->timer = 0;
    e->x.HALF.HI = xs[e->type2];
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.palette = 0;
    e->spriteSettings.draw = 0;
    switch (e->type2) {
    case 0:
        if (gameState.slots[0].flags & 0x40000) {
            offset = 1;
        }
        if (gameState.slots[0].flags & 0x80000) {
            offset = 2;
        }
        break;
    case 1:
        if (gameState.slots[0].flags & 0x2000) {
            offset = 1;
        }
        if (gameState.slots[0].flags & 0x4000) {
            offset = 2;
        }
        break;
    case 2:
        offset = ClearKeyCheck();
        offset--;
        for (int i = 0; i < gameState.playerCount; i++) {
            if (gameState.slots[i].flags & 0x1000000) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset = 8;
            break;
        }
        n = 0;
        for (int j = 0; j < gameState.playerCount; j++) {
            if (gameState.slots[j].flags & 0x800000) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset += 5;
            break;
        }
        n = 0;
        for (int k = 0; k < gameState.playerCount; k++) {
            if (gameState.slots[k].flags & 0x8) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset += 3;
        }
        break;
    }
    InitAnimationForceUpdate(e, e->type + offset);
}

// ssel_tobira_move, 0x0206f354. Counts the timer up and shows the door after 11 frames; the door is removed as soon
// as the stage select cursor (KnifeApp byte 0xcb0) leaves the stage it belongs to.
void ssel_tobira_move(Entity *e) {
    u32 cursors[] = {4, 5, 6}; // cursor index of the stage select at which each door stays, indexed by type2
    e->spriteIndex = 0xb4;
    e->spriteSettings.palette = 0;
    e->timer++;
    if (e->timer >= 0xc) {
        e->spriteSettings.draw = 1;
    }
    UpdateAnimationSingleFrame(e);
    if (cursors[e->type2] != KnifeApp_getInstance()->stageCursor) {
        PutObjWork(e);
    }
}

// Set actor 0x47: does nothing. (Provisional name.)
void set47_nop(Entity *e) {
}

// The other animation lists of the screen and the animation table.
static u8 set46_anim19[] = {2, 7, 0, 0, 3, 7, 0, 0, 4, 10, 0, 0, 3, 7, 0, 0, 2, 7, 0, 0, 5, 10, 0, 0x80, 0x18, 0};
static u8 set46_anim27[] = {20, 4, 0, 0, 20, 4, 0, 0x80, 8, 0};
static u8 set46_anim23[] = {
    14, 2, 0, 0, 15, 2, 0, 0, 16, 3, 0, 0, 17, 3, 0, 0, 18, 4, 0, 0, 19, 8, 0, 0,
    17, 4, 0, 0, 15, 4, 0, 0, 14, 4, 0, 0x80, 0x24, 0,
};
static u8 set46_anim1[] = {1, 255, 0, 0x80, 4, 0};
static u8 set46_anim2[] = {2, 255, 0, 0x80, 4, 0};
static u8 set46_anim29[] = {0, 255, 0, 0x80, 4, 0};
static u8 set46_anim30[] = {1, 255, 0, 0x80, 4, 0};
static u8 set46_anim34[] = {5, 255, 0, 0x80, 4, 0};
static u8 set46_anim22[] = {
    0, 5, 0, 0, 1, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0,
    4, 5, 0, 0, 3, 5, 0, 0, 2, 5, 0, 0, 1, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0,
    4, 5, 0, 0, 5, 5, 0, 0, 4, 5, 0, 0, 3, 5, 0, 0, 2, 5, 0, 0, 1, 5, 0, 0,
    2, 5, 0, 0, 3, 5, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0, 4, 5, 0, 0, 3, 5, 0, 0,
    2, 5, 0, 0, 1, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0,
    4, 5, 0, 0, 3, 5, 0, 0, 2, 5, 0, 0, 1, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0,
    4, 5, 0, 0, 5, 5, 0, 0, 4, 5, 0, 0, 3, 5, 0, 0, 2, 5, 0, 0, 1, 5, 0, 0,
    2, 5, 0, 0, 3, 5, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0, 4, 5, 0, 0, 3, 5, 0, 0,
    2, 5, 0, 0, 1, 5, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0,
    4, 4, 0, 0, 3, 4, 0, 0, 2, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0,
    4, 4, 0, 0, 5, 4, 0, 0, 4, 4, 0, 0, 3, 4, 0, 0, 2, 4, 0, 0, 1, 4, 0, 0,
    2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 5, 3, 0, 0, 4, 3, 0, 0, 3, 3, 0, 0,
    2, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 5, 3, 0, 0,
    4, 3, 0, 0, 3, 3, 0, 0, 2, 3, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0,
    4, 2, 0, 0, 5, 2, 0, 0, 4, 2, 0, 0, 3, 2, 0, 0, 2, 2, 0, 0, 1, 2, 0, 0,
    2, 2, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0, 4, 2, 0, 0, 3, 2, 0, 0,
    2, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0,
    4, 2, 0, 0, 3, 2, 0, 0, 2, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0,
    4, 2, 0, 0, 5, 2, 0, 0, 4, 2, 0, 0, 3, 2, 0, 0, 2, 2, 0, 0, 1, 1, 0, 0,
    2, 1, 0, 0, 3, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0,
    2, 1, 0, 0, 1, 1, 0, 0, 2, 1, 0, 0, 3, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0,
    4, 1, 0, 0, 3, 1, 0, 0, 2, 1, 0, 0, 1, 1, 0, 0, 6, 144, 0, 0x80, 0xe0, 1,
};
static u8 set46_anim14[] = {
    32, 16, 0, 0, 33, 16, 0, 0, 32, 16, 0, 0, 33, 16, 0, 0, 32, 16, 0, 0, 33, 16, 0, 0x80,
    0x18, 0,
};
static u8 set46_anim31[] = {2, 255, 0, 0x80, 4, 0};
static u8 set46_anim5[] = {5, 255, 0, 0x80, 4, 0};
static u8 set46_anim6[] = {6, 16, 0, 0, 43, 16, 0, 0, 44, 16, 0, 0, 45, 16, 0, 0x80, 0x10, 0};
static u8 set46_anim7[] = {7, 8, 0, 0, 8, 8, 0, 0, 9, 8, 0, 0, 8, 8, 0, 0x80, 0x10, 0};
static u8 set46_anim10[] = {16, 16, 0, 0, 17, 16, 0, 0, 18, 16, 0, 0x80, 0xc, 0};
static u8 set46_anim11[] = {19, 6, 0, 0, 20, 6, 0, 0, 21, 6, 0, 0, 19, 6, 0, 0x80, 0x10, 0};
static u8 set46_anim20[] = {10, 5, 0, 0, 11, 5, 0, 0, 12, 5, 0, 0, 13, 14, 0, 0x80, 0x10, 0};
static u8 set46_anim21[] = {6, 15, 0, 0, 7, 15, 0, 0, 8, 15, 0, 0, 9, 15, 0, 0x80, 0x10, 0};
static u8 set46_anim12[] = {22, 4, 0, 0, 23, 4, 0, 0, 24, 4, 0, 0x80, 0xc, 0};
static u8 set46_anim8[] = {
    10, 16, 0, 0, 11, 16, 0, 0, 12, 16, 0, 0, 11, 16, 0, 0, 10, 16, 0, 0, 11, 16, 0, 0,
    12, 16, 0, 0, 11, 16, 0, 0x80, 0x20, 0,
};
static u8 set46_anim28[] = {6, 8, 0, 0, 6, 8, 0, 0x80, 8, 0};
static u8 set46_anim0[] = {0, 255, 0, 0x80, 4, 0};
static u8 set46_anim37[] = {8, 255, 0, 0x80, 4, 0};
static u8 set46_anim38[] = {9, 255, 0, 0x80, 4, 0};
static u8 set46_anim35[] = {6, 255, 0, 0x80, 4, 0};
static u8 set46_anim36[] = {7, 255, 0, 0x80, 4, 0};
static u8 set46_anim4[] = {4, 255, 0, 0x80, 4, 0};
static u8 set46_anim24[] = {21, 4, 0, 0, 21, 4, 0, 0x80, 8, 0};
static u8 set46_anim25[] = {22, 4, 0, 0, 22, 4, 0, 0x80, 8, 0};
static u8 set46_anim26[] = {23, 4, 0, 0, 23, 4, 0, 0x80, 8, 0};
static u8 set46_anim17[] = {
    46, 24, 0, 0, 47, 6, 0, 0, 48, 6, 0, 0, 47, 6, 0, 0, 48, 12, 0, 0, 47, 8, 0, 0x80,
    0x18, 0,
};
static u8 set46_anim32[] = {3, 255, 0, 0x80, 4, 0};
static u8 set46_anim33[] = {4, 255, 0, 0x80, 4, 0};
extern const u8 *const set46_anims[] = {
    set46_anim0, set46_anim1, set46_anim2, set46_anim3, set46_anim4, set46_anim5, set46_anim6, set46_anim7,
    set46_anim8, set46_anim9, set46_anim10, set46_anim11, set46_anim12, set46_anim13, set46_anim14, set46_anim15,
    set46_anim16, NULL, NULL, set46_anim17, NULL, NULL, set46_anim18, set46_anim19, set46_anim20, set46_anim21,
    set46_anim22, set46_anim23, set46_anim24, set46_anim25, set46_anim26, set46_anim27, set46_anim28, set46_anim29,
    set46_anim30, set46_anim31, set46_anim32, set46_anim33, set46_anim34, set46_anim35, set46_anim36, set46_anim37,
    set46_anim38,
};
