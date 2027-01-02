#ifdef __MWERKS__
#pragma optimize_for_size on // it has to fit into the space of the assembly
#endif
#include "engine/anim_tables.h"
#include "engine/draw_list.h"
#include "engine/functions.h"
#include "engine/irq.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "engine/sfx_queue.h"
#include "engine/sine_table.h"
#include "engine/sound/sound_api.h"
#include "game/multiplay.h"

// C++ version of the animation, gravity and sound part of src/gba/gba_object.s for the portable build: steps an animation and loads its
// graphics, hands objects to the draw lists, lets them fall and bounce, turns them. Same behaviour as the assembly, not the same bytes.

// Draw entry and sounds

// Puts a sound into the queue for DrawEntity. When it is full, nothing happens.
void EnqueueSFX(int sfx) {
    u8 count = data_021348dc;

    if (count < SFX_QUEUE_SIZE) {
        data_021348dc = count + 1;
        data_02134944[count] = sfx;
    }
}

// Plays a sound at the place of an object, when that is on the screen.
void SoundReqClipped(Entity *e, u32 sfx) {
    if (CheckPosOnScreen(e)) {
        PlSoundReq(e, sfx);
    }
}

// Entity.spriteSettings.draw
#define DRAW_SCREEN 2 // bit 1: the position is on the screen, not in the map

static BOOL isOnScreen(Entity *e) {
    if (e->frameIndex == 0xff) {
        return FALSE;
    }
    return (e->spriteSettings.draw & DRAW_SCREEN) || CheckPosOnScreen(e);
}

// FALSE while frameState hides the objects, except for the own player and what it carries.
static BOOL isShown(const Entity *e) {
    return frameState.unk_04 == 0 || e->spriteSettings.drawWhileHidden || (e->objKind == 1 && e->type == localPlayerIndex);
}

static DrawList *const entityDrawListTable[] = {&data_0212d888, &data_0212db0c, &data_0212d380, &data_0212d604}; // by drawList

// Every object calls this at the end of its frame: adds it to its draw list when it can be seen and plays the sounds that were queued
// since the last object. The sounds are lost when the object is not drawn.
void DrawEntity(Entity *e) {
    int sounds = data_021348dc;
    DrawList *list;

    data_021348dc = 0;
    if (e->spriteSettings.draw == 0) {
        return;
    }
    if (frameState.unk_05 == 0 && !(isShown(e) && isOnScreen(e))) {
        return;
    }
    list = entityDrawListTable[e->spriteSettings.drawList];
    if (list->count < 160) {
        list->entities[list->count++] = e;
    }
    for (int i = 0; i < sounds; i++) {
        PlSoundReq(e, data_02134944[i]);
    }
}

// Animation

#define FRAME_JUMP 0x80   // bit 7 of AnimRecord.frame: the animation goes on at another record
#define FRAME_HIDDEN 0xff // frameIndex without graphics

static void nextFrame(Entity *e) {
    const AnimRecord *record = (const AnimRecord *)e->animPtr;
    const u8 *next = (const u8 *)(record + 1);

    e->prevFrameIndex = e->frameIndex;
    e->frameIndex = record->frameIndex;
    e->frameDuration = record->duration;
    e->frameFlip = record->flip;
    e->frame = record->frame;
    if (record->frame & FRAME_JUMP) {
        next -= *(const s16 *)next;
    }
    e->animPtr = next;
}

// One step of the animation. Nearly every object uses it.
void UpdateAnimationSingleFrame(Entity *e) {
    if (--e->frameDuration == 0) {
        nextFrame(e);
    }
}

// Four steps at once, for the dash of em16, em19 in panic and enemies that fall into a pit. What is left of the four steps at the end
// of a frame gets lost.
void UpdateAnimationFourFrames(Entity *e) {
    u8 duration = e->frameDuration;

    e->frameDuration = duration - 4;
    if (duration < 4) {
        nextFrame(e);
    }
}

// Starts an animation with its first frame, also when it is running already.
void InitAnimationForceUpdate(Entity *e, u8 anim) {
    e->animIndex = anim;
    e->animPtr = animTables[e->spriteIndex][anim];
    nextFrame(e);
}

#define OBJ_TILES 0x06400000 // OBJ character memory
#define TILE_SIZE 32

// Copies the tiles of the frame to the place in the OBJ memory that the object draws from, with the next DMA queue.
static void loadFrame(Entity *e, u32 set) {
    u32 row = gfxSetRowOffsets[gameState.themeNo] / 4;
    const u32 *archive = (const u32 *)zeldaData; // pairs of offset and size
    u32 entry = gfxSetTable[row + set];
    const u16 *tiles = gfxFrameTables[(row + set) & 3][e->frameIndex]; // number, first tile

    if (tiles[0] != 0) {
        u32 destTile = e->spriteSettings.tileHi << 8 | e->tileLo;

        QueueDma(OBJ_TILES + destTile * TILE_SIZE, zeldaData + archive[entry * 2] + tiles[1] * TILE_SIZE, tiles[0] * TILE_SIZE);
    }
}

// One step of an animation that has one place in the OBJ memory for all its frames. Loads the tiles when the frame has changed. set:
// 0 to 2 the players (their spriteIndex), 3 set42. Used by the players, kenfuri and link.
void UpdateAnimationLoadGfx(Entity *e, u8 set) {
    UpdateAnimationSingleFrame(e);
    if (e->prevFrameIndex != e->frameIndex && e->frameIndex != FRAME_HIDDEN) {
        e->prevFrameIndex = e->frameIndex;
        loadFrame(e, set);
    }
}

// Starts an animation of this kind. Used by link_disp, set42, set6b and the players.
void InitAnimationLoadGfx(Entity *e, u8 anim, u8 set) {
    InitAnimationForceUpdate(e, anim);
    if (e->frameIndex != FRAME_HIDDEN) {
        loadFrame(e, set);
    }
}

// Affine slots

// Gives an object one of the 32 OAM affine groups, from the last one down. Without a free one nothing happens.
void AllocAffineSlot(Entity *e) {
    for (int slot = 31; slot >= 0; slot--) {
        if (!(affineSlotUsedMask & 1u << slot)) {
            e->spriteSettings.affineMode |= 1;
            e->spriteSettings.affineSlot = slot;
            affineSlotUsedMask |= 1u << slot;
            return;
        }
    }
}

void FreeAffineSlot(Entity *e) {
    if (e->spriteSettings.affineMode & 1) {
        u32 slot = e->spriteSettings.affineSlot;

        e->spriteSettings.affineMode = 0;
        e->spriteSettings.affineSlot = 0;
        affineSlotUsedMask &= ~(1u << slot);
    }
}

// Gravity. z is negative above the ground, zVelocity positive on the way up.

// One step up or down. Returns the new height, 0 on the ground.
int UpdateGravity(Entity *e, int gravity) {
    e->z.WORD -= e->zVelocity;
    if (e->z.WORD < 0) {
        e->zVelocity -= gravity;
        return e->z.WORD;
    }
    e->zVelocity = 0;
    e->z.WORD = 0;
    return 0;
}

#define MIN_BOUNCE 0xc000

// The same for an object that bounces with 5/8 of its speed. Returns 2 in the air, 1 when it bounced, 0 at rest.
int GravityUpdate(Entity *e, int gravity) {
    s32 z = e->z.WORD - e->zVelocity;
    u32 bounce;

    if (z < 0) {
        e->z.WORD = z;
        e->zVelocity -= gravity;
        return 2;
    }
    e->z.WORD = 0;
    bounce = (u32)(gravity - e->zVelocity) >> 1;
    bounce += bounce >> 2;
    if (bounce < MIN_BOUNCE) {
        e->zVelocity = 0;
        return 0;
    }
    e->zVelocity = bounce;
    return 1;
}

// Directions with 32 steps

#define WALLS_X 0xee00 // bits of wallFlags to the left and right
#define WALLS_Y 0x00ee // above and below

// Turns an object away from the walls. Used by enemies, and by the assembly of the tama objects, which needs r1 kept.
void ReflectDirection(Entity *e, u16 wallFlags) {
    int direction = e->direction;

    if (wallFlags & WALLS_X) {
        direction = 0x20 - direction;
    }
    if (wallFlags & WALLS_Y) {
        direction = 0x10 - direction;
    }
    e->direction = direction & 0x1f;
}

// Turns an object by one step to the nearer side. To the opposite direction it turns to the left. An object that looks there already
// keeps its direction as it is, otherwise the bits above 0x1f are cleared.
void TurnDirectionToward(Entity *e, int direction) {
    int difference = direction - e->direction;

    if (difference != 0) {
        e->direction = (e->direction + ((difference & 0x1f) < 0x10 ? 1 : -1)) & 0x1f;
    }
}

// Angles with 256 steps

#define ANGLE_RIGHT 0x40
#define ANGLE_LEFT 0xc0
#define ANGLE_QUARTER 0x40

// Angle of the vector (dx, dy), clockwise from up. (0, 0) gives down. Used by em28, em2c_chain and wanwan for chains.
// Nearly straight up, a bit to the left (1 to the left and 82 up), the original gives 0x100 instead of 0. Its callers then read behind the
// end of the sine table, which makes one step too long (0x128 instead of 0x100). Here the u8 makes 0 of it, the right angle.
u8 CalculateAngle(s16 dx, s16 dy) {
    int angle = ANGLE_QUARTER; // from the side to up or down

    if (dx != 0) {
        u32 tangent = ((u32)(dy < 0 ? -dy : dy) << 8) / (u32)(dx < 0 ? -dx : dx);

        angle = 0;
        while (angle < ANGLE_QUARTER && tangentTable[angle] <= tangent) {
            angle++;
        }
    }
    if (dx < 0) {
        return dy < 0 ? ANGLE_LEFT + angle : ANGLE_LEFT - angle;
    }
    return dy < 0 ? ANGLE_RIGHT - angle : ANGLE_RIGHT + angle;
}
