#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/interact_list.h"
#include "engine/misc.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"
#include "game/before_player.h"
#include "game/afterplayer.h"
#include "game/player.h"
#include "engine/irq.h"
#include "engine/frame_counter.h"
#include "ui/message.h"
#include "game/pl_start_pos.h"
#include "ui/opdemo.h"
#include "game/plcheck_api.h"
#include "engine/task_state.h"
#include "engine/com_work.h"

// Player bookkeeping (module player): binding, per-frame updates, work resets, carrying and weapon placement.

// BindPlayer(playerNo) (0x02054788): puts one player into the bound state: sets the flag byte (bit 7), the three
// bind-state bytes and byte 0x27, and gives the player entity the maximum invincibility (iframes 0xfe).
void BindPlayer(u8 index) {
    playerWork[index].bindFlags = 0x80;
    playerWork[index].interactBlocked = playerWork[index].moveLock = playerWork[index].facingLock = playerWork[index].itemsBlocked = 1;
    playerWork[index].entity->iframes = 0xfe;
}

extern u16 data_0212c520;
extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u32 plReviveCostTable[]; // rupees for a revive; non-const on purpose: the ROM keeps each table load right before its store
// (x, height) offsets of the carried player by frame of the lift
static const s8 liftOffsets[] = {
    0, -6,  0, -12, 0, -17, 12, 0,   10, -6,   0, 10, 0, -18, 0, -19, 0, -6,  0, -10,
    0, -12, 12, 0,  10, -6, 0,  10,  -10, -14, 0, -8, -2, -12, 0, -14, 0, -10,
};
// The offsets of each pose of the carried player (carryFlags >> 4)
static const s8 *liftOffsetTables[] = {liftOffsets, liftOffsets, liftOffsets};

// Binds every player and sets playersBound.
void BindPlayers(void) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        BindPlayer(i);
    }
    frameCounter.playersBound = 1;
}

// Puts every player into action 0x14 for the warp out.
void WarpPlayer(void) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].entity->action = 0x14;
        playerWork[i].entity->subAction = 0;
    }
}

// Before a player moves: takes the drawing offset yOffset (added by PlayerTrans) off y again and clears it and status
// bit 0x200.
void BeforePlayer(Entity *e) {
    playerWork[e->type].statusFlags &= ~0x200;
    e->y.HALF.HI -= playerWork[e->type].yOffset;
    playerWork[e->type].yOffset = 0;
    if (playerWork[e->type].statusFlags & 0x400) {
        PlCancelItems(e);
    }
}

// Player entity fields past the common Entity block that AfterPlayer counts down.
typedef struct PlayerEntityVars {
    u8 unk_00[0x70];
    u8 stunCounter;  // 0x70
    u8 unk_71;
    u16 cooldown;    // 0x72
} PlayerEntityVars;

// AfterPlayer (0x020548f4): end-of-frame bookkeeping of every player: counts the timers down, clears the per-frame flags and
// runs the player entity's post-update, then rotates the entity list.
void AfterPlayer(void) {
    u8 i;
    PlayerData *player;

    data_0212c4e8 = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        player = &playerWork[i];
        if (player->entity != NULL) {
            if (player->floorIgnoreTimer != 0) {
                player->floorIgnoreTimer--;
            }
            if (player->itemsBlocked != 0) {
                if (player->paletteBits.bind == 0 || !(player->hitFlags & 0x20)) {
                    PlCancelItems(player->entity);
                }
            }
            if (VARS(PlayerEntityVars, player->entity)->cooldown != 0) {
                VARS(PlayerEntityVars, player->entity)->cooldown--;
            }
            if (player->unk_8a != 0) {
                player->unk_8a--;
            }
            player->bindFlags &= 0x7f;
            player->entity->contactFlags &= 0x7f;
            player->interactBlocked = player->itemsBlocked = player->speedFlags = 0;
            player->moveLock &= 0xf;
            player->statusFlags &= 0xfffd;
            player->magnetFlags &= 0xef;
            UpdateIframes(player->entity);
            if (VARS(PlayerEntityVars, player->entity)->stunCounter != 0) {
                VARS(PlayerEntityVars, player->entity)->stunCounter++;
            }
            if (player->interactDelay != 0) {
                player->interactDelay--;
            }
        }
    }
    RotateObjWork(1);
}

// Resets the stage state of all four players (cell history to -1) and clears plScratchBuffer.
void PlWorkReset(void) {
    PlayerData *end;
    PlayerData *player;

    player = playerWork;
    end = &playerWork[4];
    if (player < end) {
        do {
            frameState.unk_04 = 0;
            player->prevMotion = 0;
            player->unk_01 = 0;
            player->jumpStatus = 0;
            player->shieldStatus = 0;
            player->attackStatus = 0;
            player->heldObject = 0;
            player->pushTimer = 0;
            player->bindFlags = 0;
            player->motionId = 0;
            player->moveLock = 0;
            player->facingLock = 0;
            player->state = 0;
            player->inputDirection = 0;
            player->animPriority = 0;
            player->magnetFlags = 0;
            player->unk_10 = 0;
            player->floorTimer = 0;
            player->floorType = 0;
            player->prevFloorType = 0;
            player->floorIgnoreTimer = 0;
            player->actionFlags = 0;
            player->hitFlags = 0;
            player->unk_1f = 0;
            player->unk_20 = 0;
            player->tameState = 0;
            player->floorCell = 0;
            player->floorCellKind = 0;
            player->speedFlags = 0;
            player->pushDirection = 0;
            player->statusFlags = 0;
            player->stateTimer = 0;
            player->stateParam = 0;
            player->stateDuration = 0;
            player->callState = 0;
            player->unk_3d = 0;
            player->swimState = 0;
            player->yOffset = 0;
            player->nutBits.speedShift = 0;
            player->weapon = 0;
            player->paletteBits.pairRole = 0;
            player->paletteBits.bind = 0;
            MIi_CpuClear32(0xffffffff, player->cellHistory, sizeof(player->cellHistory));
            player++;
        } while (player < end);
    }
    MIi_CpuClear32(0, plScratchBuffer, 0x140);
}

// PlWorkClear (0x02054b64): clears the whole player work array (4 * 0x94 bytes) but keeps each player's colour index
// (bits 2..3 of paletteBits).
void PlWorkClear(void) {
    u8 color0 = playerWork[0].paletteBits.color;
    u8 color1 = playerWork[1].paletteBits.color;
    u8 color2 = playerWork[2].paletteBits.color;
    u8 color3 = playerWork[3].paletteBits.color;
    MIi_CpuClear32(0, playerWork, 0x250);
    playerWork[0].paletteBits.color = color0;
    playerWork[1].paletteBits.color = color1;
    playerWork[2].paletteBits.color = color2;
    playerWork[3].paletteBits.color = color3;
}

// Gives player i colour i.
void PlWorkColorReset(void) {
    u8 i;
    PlayerData *end;
    PlayerData *player;

    player = playerWork;
    end = &playerWork[4];
    i = 0;
    if (player < end) {
        do {
            player->paletteBits.color = i;
            i++;
            player++;
        } while (player < end);
    }
}

// When e was hit by attack kind 4 to 0x15 (not 0xc): marks both sides of the hit and creates set object 0x17, a short
// flame, half way between them.
void PlWeaponFireCheck(Entity *e) {
    s32 contact;
    Entity *target;
    Entity *shot;
    s32 dy;
    s32 dx;

    contact = e->contactFlags;
    if (!(contact & 0x80)) {
        return;
    }
    contact &= 0x7f;
    if (contact == 0xc) {
        return;
    }
    if (contact < 4 || contact > 0x15) {
        return;
    }
    e->contactedEntity->contactFlags = (e->contactedEntity->contactFlags & 0x7f) | 0x40;
    e->hitType = 0xe;
    e->contactedEntity->hitType = 0xe;
    dx = e->x.WORD - e->contactedEntity->x.WORD;
    dy = e->y.WORD - e->contactedEntity->y.WORD;
    shot = GetObjWork();
    if (shot == 0) {
        return;
    }
    shot->objId = 0x17;
    shot->objKind = 6;
    shot->x.WORD = e->x.WORD - (dx >> 1);
    shot->y.WORD = e->y.WORD - (dy >> 1);
    shot->spriteSettings.drawList = e->spriteSettings.drawList;
    shot->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
    shot->layer = e->layer;
    RegistObjWork(6, shot);
}

// Adds each player's yOffset to y and places what goes with the player: a carried player (heldObject 3 or 4) and the
// weapon.
void PlayerTrans(void) {
    s32 i;

    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].entity->y.HALF.HI += playerWork[i].yOffset;
        if ((u8)(playerWork[i].heldObject + 0xfd) <= 1) {
            if (*(Entity **)&playerWork[i].entity->unk_6c[0] != 0 && (*(Entity **)&playerWork[i].entity->unk_6c[0])->child != 0) {
                PlLiftSync(playerWork[i].entity);
            }
        }
        if (playerWork[i].statusFlags & 4) {
            PlSyncChildPos(playerWork[i].entity);
        }
        if (playerWork[i].weapon != 0) {
            PlWeaponSync(playerWork[i].entity, playerWork[i].weapon);
        }
    }
}

// Fields of a lift entity past the common block.
typedef struct LiftVars {
    u8 unk_00[0x6c];
    Entity *anchor; // 0x6c: object whose child is the carried player entity
} LiftVars;

// PlLiftSync(OBJ_WORK_*) (0x02054ddc): while the player entity carried by a lift is in its action 2, copies the lift's
// height, priority and layer to it and offsets its position by the per-frame table of the lift.
void PlLiftSync(Entity *lift) {
    u8 frame = lift->frame & 0x7f;
    Entity *carried = VARS(LiftVars, lift)->anchor->child;
    u8 pose = carried->carryFlags >> 4;
    const s8 *offsets = liftOffsetTables[pose];

    if (carried->action != 2) {
        return;
    }
    carried->z.WORD = lift->z.WORD;
    carried->spriteSettings.oamPriority = lift->spriteSettings.oamPriority;
    carried->layer = lift->layer;
    if (lift->spriteSettings.flipX) {
        carried->x.HALF.HI = lift->x.HALF.HI - offsets[frame];
    } else {
        carried->x.HALF.HI = lift->x.HALF.HI + offsets[frame];
    }
    carried->z.HALF.HI += offsets[frame + 1];
    carried->y.WORD = lift->y.WORD + 1;
    if (playerWork[lift->type].heldObject == 4) {
        carried->spriteSettings.drawList = lift->spriteSettings.drawList;
        ObjLiftPrioCheck(carried);
        if ((carried->carryFlags & 0xf) != 2) {
            return;
        }
        switch (frameCounter.frame & 3) {
        case 1:
            carried->x.HALF.HI++;
            break;
        case 3:
            carried->x.HALF.HI--;
            break;
        }
    } else if (lift->animationState >> 1 != 0) {
        carried->y.WORD = lift->y.WORD + 1;
    } else {
        carried->y.WORD = lift->y.WORD - 1;
    }
}

// Puts weapon at the position of e, with y one unit less when animationState is 0 and one more otherwise (draw order).
void PlWeaponSync(Entity *e, Entity *weapon) {
    CopyPosition(weapon, e);
    if (e->animationState == 0) {
        weapon->y.WORD -= 1;
    } else {
        weapon->y.WORD += 1;
    }
}

// PlTelopRequest (0x02054f64): requests a telop message. target 0xff asks for message 0x4b3. Otherwise message 0x4b1
// is requested with the player number (index + 1) and the table entries before and at gameState.reviveCount as
// the range (params[1] and params[2]).
void PlTelopRequest(u16 target, u16 index) {
    u8 slot;
    if (target == 0xff) {
        TelopRequest(0x4b3);
        return;
    }
    TelopRequest(0x4b1);
    telopRequest.params[0] = (u16)(index + 1);
    slot = gameState.reviveCount;
    telopRequest.params[1] = (u16)plReviveCostTable[slot - 1];
    telopRequest.params[2] = (u16)plReviveCostTable[slot];
}

// Places the player at the start cell of its number (gameState.startCells).
void PlStartPosSet(Entity *e) {
    e->x.HALF.HI = (gameState.startCells[e->type * 2] << 4) | 8;
    e->y.HALF.HI = (gameState.startCells[e->type * 2 + 1] << 4) | 8;
}

// Returns 0 when the map is in the way of one player lifting the other (mochiage): tests the collision under a and b,
// widened toward the side a faces (for b the opposite one). Else 1.
int PlCheckMochiage(Entity *a, Entity *b) {
    // collision quadrants that block the lift, by direction
    u8 masks[] = {12, 5, 3, 10};
    Entity *pair[2];
    u8 index;
    s32 i;

    pair[0] = a;
    pair[1] = b;
    index = (u8)(a->animationState >> 1);
    i = 0;
    do {
        Entity *target = pair[i];
        u32 hit = (u32)GetCollisionDataRelativeToEntity(target, 0, 3);
        do {
            int value;
            u8 bits;
            s32 xBit;
            s32 yBit;
            if (hit == 0) {
                break;
            }
            value = hit;
            if (hit == 0x1e) {
                value = 10;
            } else if (hit == 0x1f) {
                value = 5;
            } else if (hit >= 0xf) {
                break;
            }
            xBit = (target->x.HALF.HI >> 3) & 1;
            yBit = ((target->y.HALF.HI + 3) >> 3) & 1;
            bits = (u8)((xBit ^ 1) + 1 << ((yBit ^ 1) << 1));
            switch (index) {
                    case 0:
                        bits |= (u8)((bits & 3) << 2);
                        break;
                    case 1:
                        bits |= (u8)((bits & 0xa) >> 1);
                        break;
                    case 2:
                        bits |= (u8)((bits & 0xc) >> 2);
                        break;
                    case 3:
                        bits |= (u8)((bits & 5) << 1);
                        break;
                    default:
                        break;
                }
                if ((masks[index] & (value & bits)) != 0) {
                return 0;
            }
        } while (0);
        i++;
        index = (u8)(index ^ 2);
    } while (i < 2);
    return 1;
}
