#include "engine/draw_list.h"
#include "engine/frame_counter.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/oam_ring.h"
#include "engine/vblank_request.h"
#include "ui/stagesel_common.h"

// C++ version of the sprite part of src/gba/gba_screen.s (0x020830ec to 0x0208365c) for the portable build: sorts the objects of the 4 draw lists
// and writes their sprites, shadows and ground effects to the OAM buffer. Same behaviour as the assembly, not the same bytes.

#define OAM_COUNT 104      // entries for objects, the 24 in front of them belong to the HUD
#define OAM_HIDDEN 0xc0    // y of an unused entry, below the screen
#define SCREEN_HEIGHT 0xc0
#define MAX_SAVED_SPRITES 0xff

// OAM attributes 0 and 1 as one word
#define ATTR01_DOUBLE_SIZE 0x200
#define ATTR01_WIDE 0x4000
#define ATTR01_SIZE_16 0x40000000 // 16 x 16, or 32 x 8 when it is wide
#define ATTR01_FLIP_SHIFT 28
#define ATTR2_PALETTE_SHIFT 12
#define ATTR2_PRIORITY 0xc00
#define ATTR2_PRIORITY_1 0x400
#define ATTR2_PRIORITY_2 0x800

#define FLIP_X 1
#define FLIP_Y 2

// Sprite data, loaded to sselCellBlock. It starts with an offset for each Entity.spriteIndex to a list with an offset for each
// Entity.frameIndex to a SpriteFrame. All offsets count from the start of the block.
typedef struct SpritePart {
    /* 00 */ s8 x; // upper left corner, from the position of the object
    /* 01 */ s8 y;
    /* 02 */ u8 tileHi : 2;
    u8 flip : 2;
    u8 size : 2;
    u8 shape : 2; // 0: square, 1: wide, 2: tall
    /* 03 */ u8 tile; // from the first tile of the object
    /* 04 */ u8 palette : 7; // only 4 bits count
    u8 ownPalette : 1;       // palette is used and not that of the object
} SpritePart;

typedef struct SpriteFrame {
    u8 partCount;
    SpritePart parts[1];
} SpriteFrame;

// Sprite under an object that stands in grass or shallow water
typedef struct GroundFxPart {
    s16 x;
    s16 y;
    u16 attr1;
    u16 attr2;
} GroundFxPart;

typedef struct GroundFx {
    u16 count;
    GroundFxPart parts[2];
} GroundFx;

#define ACT_TILE_SHALLOW_WATER 0x13
#define ACT_TILE_GRASS 0x23

typedef struct ShadowShape {
    u32 attr01;
    u16 attr2;
    u16 halfWidth;
} ShadowShape;

static DrawList *const drawLists[4] = {&data_0212d888, &data_0212db0c, &data_0212d380, &data_0212d604};

// Sides of the wide and tall sprites by size
static const u8 oamLongSides[4] = {16, 32, 32, 64};
static const u8 oamShortSides[4] = {8, 8, 16, 32};

// By (x ^ y) & 3, so that it changes while the object walks
static const GroundFx grassFx[4] = {
    {2, {{-8, -4, 0x1000, 0x230e}, {0, -4, 0x0000, 0x230e}}},
    {2, {{-8, -4, 0x1000, 0x230f}, {0, -4, 0x0000, 0x230f}}},
    {2, {{-8, -4, 0x1000, 0x2310}, {0, -4, 0x0000, 0x2310}}},
    {2, {{-8, -4, 0x0000, 0x2310}, {0, -4, 0x1000, 0x2310}}},
};
// By time, the first one is empty
static const GroundFx rippleFx[4] = {
    {0},
    {2, {{-8, -2, 0x0000, 0x130b}, {0, -2, 0x1000, 0x130b}}},
    {2, {{-8, -2, 0x0000, 0x130c}, {0, -2, 0x1000, 0x130c}}},
    {2, {{-8, -2, 0x0000, 0x130d}, {0, -2, 0x1000, 0x130d}}},
};

// By spriteSettings.shadowType
static const ShadowShape shadowShapes[4] = {
    {ATTR01_WIDE, 0x1301, 8},
    {0, 0x1300, 4},
    {ATTR01_WIDE | ATTR01_SIZE_16, 0x1303, 16},
    {ATTR01_WIDE | ATTR01_SIZE_16, 0x1307, 16},
};

// State while the lists are drawn
typedef struct DrawState {
    int count;          // OAM entries in use
    DrawnSprite sprite; // the object drawn last
} DrawState;

static inline OamRecord *getOam(int index) {
    return (OamRecord *)objOamWritePtr + index;
}

static inline void setAttr01(OamRecord *oam, u32 attr01) {
    oam->attr0 = attr01;
    oam->attr1 = attr01 >> 16;
}

// Priority against the backgrounds as bits of attribute 2. Reads only the upper half of the settings like the original, see drawSprite.
static inline u32 getPriorityBits(const Entity *e) {
    return ((const u16 *)&e->spriteSettings)[1] >> 4 & ATTR2_PRIORITY;
}

// Mode and affine settings as bits of attributes 0 and 1. The upper two bits of affineSlot share their place with the flip bits.
static inline u32 getModeBits(const Entity *e) {
    return e->spriteSettings.affineMode << 8 | e->spriteSettings.objMode << 10 | e->spriteSettings.mosaic << 12 |
           e->spriteSettings.colors256 << 13 | e->spriteSettings.affineSlot << 25;
}

static inline const SpriteFrame *getSpriteFrame(const Entity *e) {
    const u8 *block = sselCellBlock;
    const s32 *frames = (const s32 *)(block + ((const s32 *)block)[e->spriteIndex]);

    return (const SpriteFrame *)(block + frames[e->frameIndex]);
}

// Writes the OAM entries for the parts of an object's sprite. Parts above or below the screen are left out.
// Returns the object for drawShadow. When there is no room for all parts, nothing is drawn, and then the original has a mistake: its pointer to
// the object is one byte too low, and state->sprite is still that of the object before, with a y that means nothing. A shadow is
// made from that. In list 0 and 1 the wrong pointer even goes into list 2 and gets a shadowSlot, which overwrites drawFlags of the object.
// This is kept here; a PC build should return NULL instead and then draw no shadow.
static Entity *drawSprite(DrawState *state, Entity *e) {
    const SpriteFrame *frame = getSpriteFrame(e);
    DrawnSprite *sprite = &state->sprite;
    const SpritePart *part = frame->parts;
    int left = frame->partCount;
    u32 flip;

    if ((u32)(state->count + left - 1) >= OAM_COUNT) {
        sprite->y = (s32)sselCellBlock;
        return (Entity *)((u8 *)e - 1);
    }

    flip = (e->spriteSettings.flipX | e->spriteSettings.flipY << 1) ^ e->frameFlip;
    sprite->attr2 = e->spriteSettings.palette << ATTR2_PALETTE_SHIFT | getPriorityBits(e) | e->spriteSettings.tileHi << 8;
    sprite->attr01 = getModeBits(e) | (flip & (FLIP_X | FLIP_Y)) << ATTR01_FLIP_SHIFT;
    sprite->x = (u16)e->x.HALF.HI;
    sprite->y = (u16)e->y.HALF.HI;
    if (!(e->spriteSettings.draw & 2)) {
        sprite->x -= (u16)mapState.scrollX;
        sprite->y -= (u16)mapState.scrollY;
    }
    sprite->y += (u16)e->z.HALF.HI;

    do {
        int width;
        int height;
        int x = part->x;
        int y = part->y;

        if (part->shape == 0) {
            width = height = 8 << part->size;
        } else if (part->shape == 1) {
            width = oamLongSides[part->size];
            height = oamShortSides[part->size];
        } else {
            width = oamShortSides[part->size];
            height = oamLongSides[part->size];
        }
        if (flip & FLIP_X) {
            x = -x - width;
        }
        if (flip & FLIP_Y) {
            y = -y - height;
        }
        if (sprite->attr01 & ATTR01_DOUBLE_SIZE) {
            x -= width >> 1;
            y -= height >> 1;
        }
        x += sprite->x;
        y += sprite->y;

        // Above the screen only the last 64 lines count, they come in from below when y wraps around
        if (y & 0x8000 ? (y & 0xff) >= 0x100 - 64 : (y & 0x1ff) <= SCREEN_HEIGHT) {
            OamRecord *oam = getOam(state->count);
            u32 attr2 = sprite->attr2 + (part->tileHi << 8) + part->tile + e->tileLo;

            setAttr01(oam, (sprite->attr01 | part->shape << 14 | part->size << 30 | (y & 0xff) | (x & 0x1ff) << 16) ^
                               part->flip << ATTR01_FLIP_SHIFT);
            if (part->ownPalette) {
                attr2 = (attr2 & 0xfff) | (part->palette & 0xf) << ATTR2_PALETTE_SHIFT;
            }
            oam->attr2 = attr2;
            state->count++;
        }
        part++;
    } while (--left != 0);
    return e;
}

// Draws the shadow of the object that drawSprite drew last: in the air, or always with shadowMode bit 0.
static void drawShadow(DrawState *state, const Entity *e) {
    const ShadowShape *shape = &shadowShapes[e->spriteSettings.shadowType];
    u8 height = *(const u8 *)&e->z.HALF.HI; // 256 minus the height, the position of the sprite has it too
    int halfWidth = shape->halfWidth;
    OamRecord *oam;
    u32 attr01;
    int x;
    int y;

    if (!(e->drawFlags.shadowMode & 1) && height == 0) {
        return;
    }
    if (state->count >= OAM_COUNT) {
        return;
    }
    attr01 = shape->attr01 + state->sprite.attr01;
    if (attr01 & ATTR01_DOUBLE_SIZE) {
        halfWidth *= 2;
    }
    x = state->sprite.x - halfWidth;
    y = state->sprite.y + (s8)e->groundFxOffsetY - height - 3;
    oam = getOam(state->count);
    setAttr01(oam, attr01 | (y & 0xff) | (x & 0x1ff) << 16);
    oam->attr2 = shape->attr2 | (state->sprite.attr2 & ATTR2_PRIORITY);
    state->count++;
}

// Draws the grass or ripple at the feet.
static void drawGroundFx(DrawState *state, const Entity *e, const GroundFx *fx) {
    int x = e->x.HALF.HI - mapState.scrollX;
    int y = e->y.HALF.HI - mapState.scrollY + (s8)e->groundFxOffsetY;
    const GroundFxPart *part = fx->parts;
    int i;

    for (i = 0; i < fx->count && state->count < OAM_COUNT; i++) {
        OamRecord *oam = getOam(state->count);

        oam->attr0 = (y + part->y) & 0xff;
        oam->attr1 = ((x + part->x) & 0x1ff) | part->attr1;
        oam->attr2 = part->attr2 | getPriorityBits(e);
        state->count++;
        part++;
    }
}

// Effect of the ground under an object, NULL for normal ground. groundFxOffsetY counts as unsigned here, in drawGroundFx it is signed.
static const GroundFx *getGroundFx(Entity *e) {
    switch (GetActTileRelativeToEntity(e, 0, e->groundFxOffsetY)) {
    case ACT_TILE_SHALLOW_WATER:
        return &rippleFx[frameCounter.frame >> 3 & 3];
    case ACT_TILE_GRASS:
        return &grassFx[(e->x.HALF.HI ^ e->y.HALF.HI) & 3];
    default:
        return NULL;
    }
}

// Keeps the sprite drawn last and adds the object to list 2, so that its shadow is drawn with that list, behind all objects of the lists 0
// and 1. Returns FALSE when there is no room.
static BOOL saveForShadow(const DrawState *state, Entity *e) {
    DrawList *list = drawLists[2];
    u32 index = data_0212c4ec;

    if (index == MAX_SAVED_SPRITES || list->count >= 160) {
        return FALSE;
    }
    list->entities[list->count++] = e;
    data_0212ee90[index] = state->sprite;
    data_0212c4ec = index + 1;
    e->shadowSlot = index + 1;
    return TRUE;
}

// Draws one object of a list.
static void drawEntity(DrawState *state, Entity *e, int listNo) {
    if (e->groundFxOffsetY == 0) {
        drawSprite(state, e);
    } else if (e->shadowSlot != 0 && e->z.WORD != 0) {
        // Second time, only the shadow is missing. Its priority comes from the layer of the object, unless the object has priority 3.
        DrawnSprite *sprite = &state->sprite;

        *sprite = data_0212ee90[e->shadowSlot - 1];
        e->shadowSlot = 0;
        if ((sprite->attr2 & ATTR2_PRIORITY) != ATTR2_PRIORITY) {
            sprite->attr2 = (sprite->attr2 & ~ATTR2_PRIORITY) | (e->layer & 0x8000 ? ATTR2_PRIORITY_1 : ATTR2_PRIORITY_2);
        }
        drawShadow(state, e);
    } else if (e->z.WORD != 0) {
        Entity *drawn = drawSprite(state, e);

        if (listNo >= 2 || !saveForShadow(state, drawn)) {
            drawShadow(state, drawn);
        }
    } else {
        const GroundFx *fx = getGroundFx(e);

        if (fx != NULL) {
            drawGroundFx(state, e, fx);
            drawSprite(state, e);
        } else {
            drawShadow(state, drawSprite(state, e));
        }
    }
}

// Objects with a higher value are drawn first and cover the others. A saved shadow has priority 2.
static inline u32 getSortKey(const Entity *e) {
    return e->y.WORD | (e->shadowSlot != 0 ? 2 : e->drawFlags.sortPriority) << 30;
}

// Shell sort. The order of objects with the same key depends on the exact steps.
static void sortDrawList(DrawState *state, DrawList *list) {
    Entity **entities = list->entities;
    int last = list->count - 1;
    int gap;

    for (gap = last; gap != 0; gap >>= 1) {
        int i;

        for (i = 0; i < gap; i++) {
            int from;

            for (from = last - gap - i; from >= 0; from -= gap) {
                Entity *e = entities[from];
                u32 key = getSortKey(e);
                int to = from + gap;

                while (to <= last && key < getSortKey(entities[to])) {
                    entities[to - gap] = entities[to];
                    to += gap;
                }
                entities[to - gap] = e;
                // Only for the mistake in drawSprite, when the first object of the list does not fit: the original sorts with the registers of
                // the sprite. These are its last values.
                state->sprite.attr2 = key;
                state->sprite.x = 1;
            }
        }
    }
    state->sprite.attr01 = (u32)entities; // the same
}

// Sorts, draws and clears one of the 4 lists.
static void drawList(DrawState *state, int listNo) {
    DrawList *list = drawLists[listNo];
    int count;
    int i;

    if (list->count == 0) {
        return;
    }
    sortDrawList(state, list);
    count = list->count;
    list->count = 0;
    for (i = 0; i < count; i++) {
        drawEntity(state, list->entities[i], listNo);
    }
}

// Draws all objects of this frame into the OAM buffer and hides the entries that are left. Called by the scenes after the objects have moved.
void DrawEntities(void) {
    DrawState state = {0};
    int i;

    oamTransferPending[drawBufferIndex] = 1;
    data_0212c4ec = 0;
    for (i = 0; i < 4; i++) {
        drawList(&state, i);
    }
    for (i = state.count; i < OAM_COUNT; i++) {
        getOam(i)->attr0 = OAM_HIDDEN;
    }
}
