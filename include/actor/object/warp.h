#ifndef ACTOR_OBJECT_WARP_H
#define ACTOR_OBJECT_WARP_H

#include "engine/functions.h"
#include "engine/player.h"
#include "knife/comm/singleplay_warp_api.h"

// First 0x80 bytes of an Entity (the part the SinglePlay warp code saves and restores)
typedef struct EntityHead {
    /* 00 */ u32 prev;
    /* 04 */ u32 next;
    /* 08 */ u8 objKind;
    /* 09 */ u8 objId;
    /* 0a */ u8 type;
    /* 0b */ u8 type2;
    /* 0c */ s32 speed;
    /* 10 */ s32 zVelocity;
    /* 14 */ u8 action;
    /* 15 */ u8 subAction;
    /* 16 */ u8 unk_16;
    /* 17 */ u8 timer;
    /* 18 */ u8 subtimer;
    /* 19 */ u8 flags;
    /* 1a */ u8 carryFlags;
    /* 1b */ u8 spriteIndex;
    /* 1c */ u32 spriteWord;
    /* 20 */ u8 tileLo;
    /* 21 */ u8 frameIndex;
    /* 22 */ u8 prevFrameIndex;
    /* 23 */ u8 animIndex;
    /* 24 */ u32 animPtr;
    /* 28 */ u8 frameDuration;
    /* 29 */ u8 frame;
    /* 2a */ u8 animationState;
    /* 2b */ u8 direction;
    /* 2c */ u16 wallFlags;
    /* 2e */ u8 groundFxOffsetY;
    /* 2f */ u8 frameFlip;
    /* 30 */ s32 x;
    /* 34 */ s32 y;
    /* 38 */ s32 z;
    /* 3c */ u8 statusFlags;
    /* 3d */ u8 iframes;
    /* 3e */ u8 knockbackDirection;
    /* 3f */ u8 hitType;
    /* 40 */ u8 hurtType;
    /* 41 */ u8 contactFlags;
    /* 42 */ u8 knockbackDuration;
    /* 43 */ u8 confusedTime;
    /* 44 */ u8 attackDamage;
    /* 45 */ u8 health;
    /* 46 */ u8 attackKnockback;
    /* 47 */ u8 interactPlayer;
    /* 48 */ const void *hitbox;
    /* 4c */ Entity *contactedEntity;
    /* 50 */ u16 layer;
    /* 52 */ u8 areaIndex;
    /* 53 */ u8 vgroupIndex;
    /* 54 */ Entity *parent;
    /* 58 */ Entity *child;
    /* 5c */ u16 collisionMask;
    /* 5e */ u8 drawFlags;
    /* 5f */ u8 shadowSlot;
    /* 60 */ u32 rest[8];
} EntityHead;

// First bytes of the SinglePlay instance
typedef struct SinglePlayWarpHead {
    /* 00 */ u8 contNo;
    /* 01 */ u8 unk_01[4];
    /* 05 */ u8 stopWarpCount;
    /* 06 */ u8 unk_06[6];
    /* 0c */ u8 unk_0c;
    /* 0d */ u8 playerMask;
} SinglePlayWarpHead;

extern "C" {
BOOL Knife_Single_SinglePlay_CheckShell(void *self, Entity *e, int a);
BOOL Knife_Single_SinglePlay_WarpPartner(void *self, PlayerData *player0, PlayerData *player1);
BOOL Knife_Single_SinglePlay_WarpPartnerToTarget(void *self, PlayerData *player0, PlayerData *player1, s16 x, s16 y);
}

#endif
