#include "actor/object/boomerang.h"
#include "engine/functions.h"
#include "engine/obj_list.h"
#include "engine/player.h"
#include "game/player.h"

// C++ version of the boomerang in src/gba/gba_screen.s (0x02083988 to 0x02083b1c) for the portable build: its update function and the actions
// before it flies. The flight is in gba_cell_boomerang.cpp. Same behaviour as the assembly, not the same bytes.

#define SPRITE_BOOMERANG 9
#define BOOMERANG_TILE 0x3d4  // its graphics in the OBJ tiles
#define ANIM_HELD 0xb         // while the player winds up; the flight uses animation 0
#define HURT_BOOMERANG 0x14
#define SFX_BOOMERANG 1       // plays every SFX_INTERVAL frames
#define SFX_INTERVAL 0x10

#define FLIGHT_SPEED 0x280
#define FLIGHT_TIME 30

#define FRAME_THROW 1 // Entity.frame of the player: bit 0 set when the boomerang leaves the hand, the rest is the frame of the boomerang

// Actions of the player in which the boomerang can be thrown (plActionTable)
#define PL_ACTION_NORMAL 1
#define PL_ACTION_BOAT 0x13 // PlRideBoat

// Point in front for each of the 8 directions. The last one should be -4, -4.
const s8 boomerangProbeOffsets[8][2] = {{0, -4}, {4, -4}, {4, 0}, {4, 4}, {0, 4}, {-4, 4}, {-4, 0}, {-4, 0}};
const u16 boomerangHitSfx[] = {0x236};

// Cell kinds that projectiles fly over, each with the value 1 for LookupPairValue. 0 is the end.
const u16 projectilePassCells[] = {
    269, 1, 270, 1, 213, 1, 214, 1, 1186, 1, 0, 0,
};

// Where the boomerang starts, from the player, by the direction the player looks to
static const s16 boomerangStartOffsets[4][2] = {{0, -8}, {8, 0}, {0, 8}, {-8, 0}};

static const EntityFunc boomerangStepTable[] = {boomerang_init, boomerang_wait, boomerang_move, boomerang_return};

// The boomerang, object 2 of objDispatchTable.
void Boomerang(Entity *e) {
    if (objActionsFrozen != 0) {
        return;
    }
    boomerangStepTable[e->action](e);

    // The action may have given the object back. Its fields are still used then, as in the original.
    if (e->spriteSettings.draw == 0) {
        return;
    }
    // A mistake: this should be animIndex (0x23) != ANIM_HELD (0xb), but the two numbers are swapped. type2 is 0 or 1, so the animation always runs.
    if (e->type2 != 0x23) {
        UpdateAnimationSingleFrame(e);
    }
    e->subtimer--;
    if (e->subtimer % SFX_INTERVAL == 0) {
        EnqueueSFX(SFX_BOOMERANG);
    }
    DrawEntity(e);
    PlWeaponFireCheck(e);
}

// Action 0: starts in the hand of the player that uses it, in the direction of the keys or else the one the player looks to.
void boomerang_init(Entity *e) {
    PlayerData *player;
    Entity *owner;
    s8 direction;

    e->action++;
    e->spriteIndex = SPRITE_BOOMERANG;
    e->speed = FLIGHT_SPEED;
    e->timer = FLIGHT_TIME;
    e->hitbox = data_021166a4;
    e->attackDamage = 3;
    e->attackKnockback = 10;
    e->hurtType = HURT_BOOMERANG;
    e->hitType = 4;

    player = &playerWork[e->type];
    player->weapon = e;
    direction = player->inputDirection;
    owner = player->entity;
    e->parent = owner;
    if (direction < 0) { // no direction key
        direction = owner->animationState << 2;
    }
    e->direction = direction;
    e->animIndex = ANIM_HELD;
    e->layer = owner->layer;
    if ((e->layer & 0xc000) == 0x8000) {
        e->type2 = 1; // stays on this layer, see boomerang_hitCell
    }
    e->spriteSettings.palette = 0;
    e->spriteSettings.basePalette = 0;
    CopyPosition(e, owner);
    AddCheckSlot(e);
    boomerang_wait(e);
}

// TRUE while the player still winds up for the throw.
static inline BOOL isThrowing(const PlayerData *player) {
    u8 action;

    if (player->attackStatus == 0 || player->attackStatus & 8 || player->itemsBlocked != 0 || player->actionFlags != 0) {
        return FALSE;
    }
    action = player->entity->action;
    return action == PL_ACTION_NORMAL || action == PL_ACTION_BOAT;
}

// Action 1: waits for the frame of the player's animation that throws it, then starts to fly with the sprite settings of the player. It is
// removed when the player stops before that.
void boomerang_wait(Entity *e) {
    PlayerData *player = &playerWork[e->type];
    Entity *owner;
    int side;

    if (!isThrowing(player)) {
        player->weapon = NULL;
        RemoveCheckSlot(e);
        PutObjWork(e);
        return;
    }

    owner = e->parent;
    if (!(owner->frame & FRAME_THROW)) {
        e->frameIndex = owner->frame >> 1;
        e->frameDuration = owner->frame >> 1; // also the frame number, looks like a mistake
        return;
    }

    e->spriteSettings = owner->spriteSettings;
    e->statusFlags = owner->statusFlags + 1; // the collision group after that of the player
    e->collisionMask = (e->collisionMask & 0xff00) | (owner->collisionMask & 0xff); // only the groups of the players
    side = owner->animationState >> 1;
    e->x.HALF.HI += boomerangStartOffsets[side][0];
    e->y.HALF.HI += boomerangStartOffsets[side][1];
    e->spriteSettings.draw = 1;
    e->spriteSettings.palette = 0;
    e->spriteSettings.basePalette = 0;
    e->spriteSettings.tileHi = BOOMERANG_TILE >> 8;
    e->tileLo = (u8)BOOMERANG_TILE;
    e->action++;
    InitAnimationForceUpdate(e, 0);
    player->weapon = NULL;
}
