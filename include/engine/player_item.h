#ifndef ENGINE_PLAYER_ITEM_H
#define ENGINE_PLAYER_ITEM_H

#include "engine/functions.h"
#include "engine/player.h"
#include "engine/player_functions.h"

// Item slots and shared routines of the player code (gba_actor.s, gba_core.s).

// A used item. Each player has four of them; the slot number runs against the order in memory: slot number 3 is the first record.
// Number 3 is for the sword and for lifting, 2 and 1 for the other items; no item uses number 0 (plItemTriggers, plItemSlotFuncs).
typedef struct PlayerItemSlot {
    /* 00 */ u8 unk_00;
    /* 01 */ u8 itemId;         // also the objId of the object that the item creates
    /* 02 */ u8 unk_02;
    /* 03 */ u8 button;         // keys that use the item, 1 stands for Y (0x800). While lifting: kind of the cell that was hit
    /* 04 */ u8 step;           // index into the step table of the item
    /* 05 */ u8 unk_05[2];
    /* 07 */ u8 timer;
    /* 08 */ u8 counter;
    /* 09 */ u8 priority;       // as it was started (plItemTriggers); 0: the slot is free
    /* 0a */ u8 animationState; // of the player when the item was started
    /* 0b */ u8 direction;
    /* 0c */ u8 animIndex;      // motionId with the facing, and the frame of that animation
    /* 0d */ u8 frameDuration;
    /* 0e */ u8 frame;
    /* 0f */ u8 animPriority;   // the player shows the motion of the slot with the highest one, if it is above PlayerData.animPriority
    /* 10 */ u16 motionId;      // high byte: spriteIndex
    /* 12 */ u8 frameIndex;
    /* 13 */ u8 unk_13[5];
    /* 18 */ Entity *target;    // object that is gripped, lifted or carried
} PlayerItemSlot;               // size 0x1c

typedef struct PlayerItemMotion {
    u16 motionId;
    u8 flags; // low nibble: animPriority; 0x80: the item attacks (PlSetSlotAttackBits)
    u8 unk_03;
} PlayerItemMotion;

typedef struct PlayerReach {
    u8 x;
    u8 y;
} PlayerReach;

typedef struct PlayerFacingWall {
    u16 wallFlags;
    s8 y;
    s8 x;
} PlayerFacingWall;

// Fields of Entity that only the players use
typedef struct PlayerVars {
    /* 00 */ u8 entity[0x60];
    /* 60 */ PlayerData *pusher; // boots: the player that pushes this one
    /* 64 */ PlayerData *pushed; // boots: the player in front that is pushed along
    /* 68 */ u8 unk_68[4];
    /* 6c */ Entity *carried;    // object made by PlStartLift for what is lifted
} PlayerVars;

extern PlayerItemMotion plItemMotionTable[];
extern PlayerReach plCarryReach[];
extern PlayerReach plCarryPlayerReach[];
extern PlayerReach plPushPlayerReach[];
extern PlayerFacingWall plFacingWallTable[];
extern u8 plSlotBits[];
extern u8 plFacingKeys[];
extern u16 plFloorTypeTable[];
extern VoidFunc plFloorHandlerTable[];
extern u8 plKeyDirections[];
extern s8 plLedgeProbeOffsets[][2];
extern u16 *plLedgeTileLists[];

extern PlayerItemSlot *playerItemSlots[4]; // gba_core.s
extern Entity *data_0212d100[];            // objects that can be lifted this frame (RegisterCarryEntity), data_0212c4e8 is their number
extern const s8 plBootsProbeOffsets[][2];  // gba_misc.s
extern const u16 plSlopeTiles[];           // gba_misc.s

extern "C" {
// gba_actor_item.cpp
void PlEndItem(PlayerItemSlot *slot, PlayerData *player, int slotNo);
void PlSetSlotAttackBits(PlayerData *player, int slotNo);
void PlSetSlotMoveLock(PlayerData *player, int slotNo);
void PlClearSlotMoveLock(PlayerData *player, int slotNo);
void PlSetSlotFacingLock(PlayerData *player, int slotNo);
void PlClearSlotFacingLock(PlayerData *player, int slotNo);
Entity *PlFindItemObj(PlayerItemSlot *slot, PlayerData *player, int slotNo);
Entity *PlCreateItemObjOnce(Entity *owner, int objId);
Entity *PlCreateItemObj(PlayerItemSlot *slot, PlayerData *player);
Entity *PlTryCreateItemObj(PlayerItemSlot *slot, PlayerData *player, int slotNo, Entity **existing);
void PlEnsureSwordObj(PlayerItemSlot *slot, PlayerData *player);
void PlSetWeaponObj(PlayerItemSlot *slot, PlayerData *player, int slotNo);
void PlItemInit(PlayerItemSlot *slot, PlayerData *player, int slotNo);
void PlItemAnimate(PlayerItemSlot *slot, PlayerData *player);
void PlItemSetMotion(PlayerItemSlot *slot, PlayerData *player, int motion);
int PlIsKeyHeld(int keys);
int PlIsItemButtonHeld(PlayerItemSlot *slot);
int PlIsItemButtonPressed(PlayerItemSlot *slot);
BOOL PlCheckChargeTap(PlayerItemSlot *slot, PlayerData *player);
// gba_actor_reach.cpp
BOOL PlCheckFacingWall(PlayerData *player);
int PlIsPushingWall(Entity *e, PlayerData *player);
BOOL PlIsObjectInReach(Entity *e, Entity *object);
Entity *PlTakeCarryEntity(Entity *e);
Entity *PlFindObjectToLift(PlayerData *player);
Entity *PlFindPlayerToLift(Entity *e);
Entity *PlFindPlayerToPush(Entity *e);
int PlFindNextPlayerInFront(Entity *e, int reachX, int reachY, int playerNo);
int PlFindPlayerInFront(Entity *e, int reachX, int reachY);
int PlIsLiftBlocked(PlayerData *player);
}

#endif
