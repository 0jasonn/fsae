#ifndef ENGINE_ENTITY_H
#define ENGINE_ENTITY_H

#include "types.h"

// Hitbox of an object (Entity.hitbox, 8 bytes; field names provisional)
typedef struct Hitbox {
    s8 offsetX;         // 0x00: center, from the position of the object
    s8 offsetY;         // 0x01
    u8 sideHalfWidth;   // 0x02: distance and half height of the wall check to the left and right (em28)
    u8 sideHalfHeight;  // 0x03
    u8 frontHalfWidth;  // 0x04: half width and distance of the wall check up and down
    u8 frontHalfHeight; // 0x05
    u8 halfWidth;       // 0x06
    u8 halfHeight;      // 0x07
} Hitbox;

// Hitbox of an object with statusFlags 0x10: it also has a size in z. The others count as 5.
typedef struct ZHitbox {
    Hitbox box;
    u8 halfZ;           // 0x08
} ZHitbox;

// 16.16 fixed point value whose integer half is also accessed on its own
typedef union FixedPoint {
    s32 WORD;
    struct {
        u16 LO;
        s16 HI;
    } HALF;
} FixedPoint;

typedef struct OBJ_WORK_ Entity; // original name OBJ_WORK_
typedef void (*EntityFunc)(Entity *e);
typedef void (*VoidFunc)(void); // a function without arguments or result (state tables, callbacks)

// Game object shared by the actor update functions. From unk_64 on the bytes depend on the kind of actor (see the Vars
// structs); the fields named there are the ones the shared enemy code uses.
typedef struct OBJ_WORK_ {
    /* 00 */ Entity *prev; // links of the object list (EntityNode)
    /* 04 */ Entity *next; // NULL once the object was freed
    /* 08 */ u8 objKind;
    /* 09 */ u8 objId;
    /* 0a */ u8 type;
    /* 0b */ u8 type2;
    /* 0c */ s32 speed; // speed
    /* 10 */ s32 zVelocity;
    /* 14 */ u8 action; // action
    /* 15 */ u8 subAction; // subaction
    /* 16 */ u8 unk_16;
    /* 17 */ u8 timer; // timer
    /* 18 */ u8 subtimer;
    /* 19 */ u8 flags; // bit 0: the init function ran (EnemyInit)
    /* 1a */ u8 carryFlags; // high nibble: carry offset table (PlLiftSync, throwinit); low nibble: carried state
    /* 1b */ u8 spriteIndex; // row of the animation and graphics tables
    /* 1c */ struct {
        u32 draw : 2;        // 0: not drawn, 1: map coordinates, 2 or 3: screen coordinates (not scrolled)
        u32 flipX : 1;       // horizontal flip (boots_plsync, magneMove)
        u32 flipY : 1;       // vertical flip
        u32 shadowType : 2;  // one of 4 shadow sprites
        u32 tileHi : 2;      // bits 8-9 of the OBJ tile number, see tileLo
        u32 affineMode : 2;  // bits 8-13 go unchanged into OAM attribute 0: affine / double-size mode (type2_piyori sets 2)
        u32 objMode : 2;     // OBJ mode (1: translucent)
        u32 mosaic : 1;
        u32 colors256 : 1;
        u32 drawList : 2;    // which of the 4 draw lists DrawEntity adds the object to
        u32 palette : 4;     // OBJ palette in use
        u32 basePalette : 4; // palette that is put back after flashing
        u32 drawWhileHidden : 1; // still drawn while frameState.unk_04 hides the other objects (the carried pot, the shield)
        u32 affineSlot : 5;  // OAM affine parameter group (AllocAffineSlot, FreeAffineSlot)
        u32 oamPriority : 2; // priority against the BG layers
    } spriteSettings;
    /* 20 */ u8 tileLo; // low byte of the OBJ tile number, the high bits are spriteSettings.tileHi
    /* 21 */ u8 frameIndex; // graphics frame shown, from the animation; 0xff: not drawn
    /* 22 */ u8 prevFrameIndex; // frameIndex before the last animation step; graphics are only loaded when it changed
    /* 23 */ u8 animIndex; // animation set by InitAnimationForceUpdate
    /* 24 */ const u8 *animPtr; // next animation record: frameIndex, frameDuration, frameFlip, frame
    /* 28 */ u8 frameDuration; // animation steps left for this frame
    /* 29 */ u8 frame;
    /* 2a */ u8 animationState; // animation state
    /* 2b */ u8 direction; // direction
    /* 2c */ u16 wallFlags;
    /* 2e */ u8 groundFxOffsetY; // signed y offset of the grass or ripple under the object; 0: neither these nor a shadow
    /* 2f */ u8 frameFlip; // flip bits of the animation frame, xored with flipX and flipY
    /* 30 */ FixedPoint x; // x
    /* 34 */ FixedPoint y; // y
    /* 38 */ FixedPoint z; // z
    /* 3c */ u8 statusFlags;
    /* 3d */ u8 iframes;
    /* 3e */ u8 knockbackDirection; // away from what it touched last (hit routine 0x02083fcc)
    /* 3f */ u8 hitType; // how it reacts to hits: with the hurtType of the other side it selects the hit_* handler
    /* 40 */ u8 hurtType; // kind of attack: goes to the contactFlags of what it hits
    /* 41 */ u8 contactFlags;
    /* 42 */ u8 knockbackDuration; // signed, frames of knockback left (along knockbackDirection)
    /* 43 */ u8 confusedTime; // frames the object stays stunned (0xf0 from the stop hits)
    /* 44 */ u8 attackDamage;
    /* 45 */ u8 health;
    /* 46 */ s8 attackKnockback;
    /* 47 */ u8 interactPlayer; // number + 1 of the player that touched the object (set21, set38, set41); 0: none
    /* 48 */ const void *hitbox;
    /* 4c */ Entity *contactedEntity;
    /* 50 */ u16 layer;
    /* 52 */ u8 areaIndex;
    /* 53 */ u8 vgroupIndex; // entry of vgroupSlots that holds the graphics; 0: none
    /* 54 */ Entity *parent;
    /* 58 */ Entity *child;
    /* 5c */ u16 collisionMask; // collision groups it can hit (group: statusFlags & 0xf); two bits per player at the bottom
    /* 5e */ struct {
        u8 sortPriority : 2; // sorts before y inside a draw list
        u8 shadowMode : 2;   // bit 0: shadow also while standing on the ground; bit 1 has no effect in the draw code
        u8 inCheckList : 1;  // has a check slot (AddCheckSlot, RemoveCheckSlot)
        u8 b5 : 3;
    } drawFlags;
    /* 5f */ u8 shadowSlot; // 1 + shadow record saved for the second draw pass; 0: none
    /* 60 */ Entity *linkedEntity;
    /* 64 */ u8 unk_64[4];
    /* 68 */ u8 spawnSlot; // enemies: 1 + bit in the childFlags of the spawner (linkedEntity); 0: none
    /* 69 */ u8 unk_69;
    /* 6a */ u8 deathType; // type of the object EmDie leaves; 0: the normal one, bit 7: already made
    /* 6b */ u8 unk_6b;
    /* 6c */ u8 unk_6c[0x20]; // depends on the kind of actor, see each actor's Vars struct
} Entity;

// Accesses the actor-specific fields of an entity through the file's own struct
#define VARS(type, e) ((type *)(e))


#endif
