#include "engine/functions.h"
#include "engine/objwork.h"
#include "engine/player.h"
#include "engine/player_item.h"
#include "game/keyread.h"

// C++ version of the first part of src/gba/gba_actor.s for the portable build: item slots of the players, the objects that items
// create and the motions they select. Same behaviour as the assembly, not the same bytes. Mostly used by the item code of gba_core.s.

#define ITEM_SLOT_COUNT 4
#define ITEM_LIST 2  // object list of the item objects
#define ITEM_KIND 8  // their objKind
#define ITEM_SWORD 1 // itemId

#define KEY_Y 0x800
#define BUTTON_IS_Y 1 // PlayerItemSlot.button

#define FACING_MOTIONS 0xa8 // motions below have four animations, one for each facing

#define MAGNET_IN_USE 1
#define MAGNET_POLARITY 2
#define MAGNET_PULLED 0x80

#define ACTION_TAP_WALL 8 // actionFlags: pushing against a wall with the charged sword

// Motion and settings by item id (PlItemInit)
PlayerItemMotion plItemMotionTable[] = {
    {0x000, 0x00}, // 0x0
    {0x008, 0x86}, // 0x1
    {0x018, 0x83}, // 0x2
    {0x11c, 0x83}, // 0x3
    {0x000, 0x03}, // 0x4
    {0x234, 0x04}, // 0x5
    {0x00c, 0x00}, // 0x6
    {0x248, 0x82}, // 0x7
    {0x004, 0x06}, // 0x8
    {0x054, 0x02}, // 0x9
    {0x1aa, 0x06}, // 0xa
    {0x000, 0x00}, // 0xb
    {0x000, 0x00}, // 0xc
    {0x000, 0x00}, // 0xd
    {0x000, 0x00}, // 0xe
    {0x000, 0x00}, // 0xf
    {0x000, 0x00}, // 0x10
};

// Bit of an item slot in attackStatus, moveLock and facingLock, by slot number
u8 plSlotBits[] = {1, 2, 4, 8};

static inline int attackBits(int slotNo) {
    return plSlotBits[slotNo] | plSlotBits[slotNo] << 4;
}

// The item attacks: sets its bit and the one that marks the first frame.
void PlSetSlotAttackBits(PlayerData *player, int slotNo) {
    player->attackStatus |= attackBits(slotNo);
}

// The player does not walk while the item is used.
void PlSetSlotMoveLock(PlayerData *player, int slotNo) {
    player->moveLock |= plSlotBits[slotNo];
}

void PlClearSlotMoveLock(PlayerData *player, int slotNo) {
    player->moveLock = player->moveLock & ~plSlotBits[slotNo];
}

// The player does not turn while the item is used.
void PlSetSlotFacingLock(PlayerData *player, int slotNo) {
    player->facingLock |= plSlotBits[slotNo];
}

void PlClearSlotFacingLock(PlayerData *player, int slotNo) {
    player->facingLock = player->facingLock & ~plSlotBits[slotNo];
}

// Ends the use of an item: takes its bits away and frees the slot.
void PlEndItem(PlayerItemSlot *slot, PlayerData *player, int slotNo) {
    u8 *bytes = (u8 *)slot;
    int i;

    player->attackStatus = player->attackStatus & ~attackBits(slotNo);
    PlClearSlotMoveLock(player, slotNo);
    PlClearSlotFacingLock(player, slotNo);
    for (i = 0; i < (int)sizeof(PlayerItemSlot); i++) {
        bytes[i] = 0;
    }
}

// Ends everything the player is doing with items, and the states that go with them. Used when a new action starts (falling, drowning,
// being hit, warping, ...) and by many objects.
void PlCancelItems(Entity *e) {
    PlayerData *player = playerOf(e);
    PlayerItemSlot *slot = playerItemSlots[e->type];
    int slotNo, magnetFlags, floor;

    for (slotNo = ITEM_SLOT_COUNT - 1; slotNo >= 0; slotNo--) {
        PlEndItem(slot, player, slotNo);
        slot++;
    }
    magnetFlags = player->magnetFlags & MAGNET_POLARITY;
    if (player->paletteBits.bind & 1) {
        magnetFlags |= player->magnetFlags & MAGNET_PULLED;
    }
    player->magnetFlags = magnetFlags;
    player->shieldStatus = 0;
    player->actionFlags = 0;
    player->hitFlags = 0;
    player->animPriority = 0;
    player->unk_01 = 0;
    if (!(player->jumpStatus & 0xc0)) { // not while falling or jumping off a ledge
        player->jumpStatus = 0;
    }
    player->unk_3d = 0;
    player->tameState = 0;
    player->heldObject = 0;
    player->attackStatus = 0;
    player->moveLock = 0;
    player->facingLock = 0;
    player->weapon = NULL;

    // A small player grows again, but not inside of a passage, and not while bound (any bind state) unless in action 0x11.
    if (player->statusFlags & 0x40) {
        return;
    }
    if (player->paletteBits.bind != 0 && player->entity->action != 0x11) {
        return;
    }
    floor = player->floorType;
    if (floor == FLOOR_END_SWIM_3 || floor == FLOOR_END_SWIM_2 || floor == FLOOR_DROP_HELD ||
        (floor >= FLOOR_PASSAGE_FIRST && floor <= FLOOR_PASSAGE_LAST)) {
        return;
    }
    player->statusFlags &= ~PL_STATUS_SMALL;
}

// Item object with this objId that belongs to the player with this type, or NULL.
static Entity *findObjOfPlayer(int objId, int type) {
    Entity *obj = SearchWork(objId, ITEM_LIST);

    while (obj != NULL && obj->type != type) {
        obj = SearchWorkNext(obj, ITEM_LIST);
    }
    return obj;
}

// The object that this item has already created for the player, which stops it from making another one. Slot 3 is not limited.
Entity *PlFindItemObj(PlayerItemSlot *slot, PlayerData *player, int slotNo) {
    return slotNo == ITEM_SLOT_COUNT - 1 ? NULL : findObjOfPlayer(slot->itemId, player->entity->type);
}

static void setupItemObj(Entity *obj, int objId, Entity *parent, int type) {
    obj->objId = objId;
    obj->objKind = ITEM_KIND;
    obj->flags = 0x80;
    obj->parent = parent;
    obj->type = type;
    RemoveCheckSlot(obj);
}

// The parent of an item object is the item slot, not an entity.
static void setupSlotObj(Entity *obj, PlayerItemSlot *slot, PlayerData *player) {
    setupItemObj(obj, slot->itemId, (Entity *)slot, player->entity->type);
}

// Creates an object of the player, unless it exists already; then, or when there is no free object, returns NULL. The sword uses it
// for its beam (objId 0x11).
Entity *PlCreateItemObjOnce(Entity *owner, int objId) {
    Entity *obj;

    if (findObjOfPlayer(objId, owner->type) != NULL) {
        return NULL;
    }
    obj = GetObjWork();
    if (obj == NULL) {
        return NULL;
    }
    RegistObjWork(ITEM_LIST, obj);
    setupItemObj(obj, objId, owner, owner->type);
    return obj;
}

// Creates the object of an item; NULL when there is no free one.
Entity *PlCreateItemObj(PlayerItemSlot *slot, PlayerData *player) {
    Entity *obj = GetObjWork();

    if (obj != NULL) {
        RegistObjWork(ITEM_LIST, obj);
        setupSlotObj(obj, slot, player);
    }
    return obj;
}

// The same, but only one at a time: existing gets the one that is in the way, or NULL.
Entity *PlTryCreateItemObj(PlayerItemSlot *slot, PlayerData *player, int slotNo, Entity **existing) {
    *existing = PlFindItemObj(slot, player, slotNo);
    return *existing != NULL ? NULL : PlCreateItemObj(slot, player);
}

// Gives the player's weapon object to this item, or creates one. Used by the magnetic glove and by the shield.
void PlSetWeaponObj(PlayerItemSlot *slot, PlayerData *player, int slotNo) {
    Entity *existing;

    if (player->weapon != NULL) {
        setupSlotObj(player->weapon, slot, player);
    } else {
        PlTryCreateItemObj(slot, player, slotNo, &existing);
    }
}

// The same for the sword. The object comes from GetObjWorkSp, which finds one even when all are in use.
void PlEnsureSwordObj(PlayerItemSlot *slot, PlayerData *player) {
    Entity *obj = player->weapon;

    if (obj == NULL) {
        obj = GetObjWorkSp();
        if (obj == NULL) {
            return;
        }
        RegistObjWork(ITEM_LIST, obj);
    } else if (obj->objId == ITEM_SWORD) {
        return;
    }
    setupSlotObj(obj, slot, player);
}

static void copyFrame(PlayerItemSlot *slot, const Entity *e) {
    slot->frameIndex = e->frameIndex;
    slot->frameDuration = e->frameDuration;
    slot->frame = e->frame;
}

// Next step of the player's animation; the item reads the events in slot->frame.
void PlItemAnimate(PlayerItemSlot *slot, PlayerData *player) {
    Entity *e = player->entity;

    UpdateAnimationLoadGfx(e, e->spriteIndex);
    copyFrame(slot, e);
}

// Starts a motion of the player for the item.
void PlItemSetMotion(PlayerItemSlot *slot, PlayerData *player, int motion) {
    Entity *e = player->entity;
    u8 sprite = motion >> 8;

    slot->motionId = motion;
    if (motion < FACING_MOTIONS) {
        motion += slot->animationState >> 1;
    }
    slot->animIndex = motion;
    e->spriteIndex = sprite;
    InitAnimationLoadGfx(e, slot->animIndex, sprite);
    copyFrame(slot, e);
}

// First step of most items: the player stands still, faces the same way and shows the motion of the item.
void PlItemInit(PlayerItemSlot *slot, PlayerData *player, int slotNo) {
    const PlayerItemMotion *motion = &plItemMotionTable[slot->itemId];
    const Entity *e = player->entity;

    PlSetSlotMoveLock(player, slotNo);
    PlSetSlotFacingLock(player, slotNo);
    slot->animationState = e->animationState;
    slot->direction = e->direction;
    slot->step = 1;
    PlItemSetMotion(slot, player, motion->motionId);
    slot->animPriority = motion->flags & 0xf;
    if (motion->flags & 0x80) {
        PlSetSlotAttackBits(player, slotNo);
    }
}

static inline int buttonKeys(const PlayerItemSlot *slot) {
    return slot->button & BUTTON_IS_Y ? KEY_Y : slot->button;
}

// Not 0 when one of the keys is held.
int PlIsKeyHeld(int keys) {
    return keysHeld & keys;
}

// Not 0 when the button that started the item is still held.
int PlIsItemButtonHeld(PlayerItemSlot *slot) {
    return PlIsKeyHeld(buttonKeys(slot));
}

// Not 0 when it was pressed again in this frame.
int PlIsItemButtonPressed(PlayerItemSlot *slot) {
    return keysPressed & buttonKeys(slot);
}

// Charged sword against a wall: starts the motion that taps the wall. Used by the charging steps of the sword.
BOOL PlCheckChargeTap(PlayerItemSlot *slot, PlayerData *player) {
    if (!(player->actionFlags & ACTION_TAP_WALL)) {
        return FALSE;
    }
    PlItemSetMotion(slot, player, 0x70);
    slot->timer = 0x28;
    slot->step = 7;
    slot->animPriority = 6;
    return TRUE;
}
