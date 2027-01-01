#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/cockpit.h"
#include "engine/irq.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"
#include "engine/telop_request.h"
#include "engine/misc.h"
#include "actor/object/setdisp.h"
#include "game/cockpitdata.h"
#include "game/cockpit_move.h"
#include "game/mathutil.h"
#include "game/cockpit_bg_trans.h"
#include "engine/hud_tile_obj.h"
#include "game/cockpit_9.h"
#include "knife/message/selectiondialog.h"

// The cockpit (HUD), debug build modules cockpit, heart_disp, kakera, kinomi and make_item: per-frame logic (alarm,
// pinch music, katti, rupees, items), drawing of the rupee count, hearts, kakera and kinomi meters and item icons into
// the HUD, and their tables.

// Offset of the graphic of each item inside the item cell block, by item number. Items 0 and 1 have no graphic of
// their own; their entries point at the start of cockpitObj.
static u32 itemGfxOffset9 = 0x180;
static u32 itemGfxOffset10 = 0x380; // also item 17
static u32 itemGfxOffset4 = 0x300;
static u32 itemGfxOffset6 = 0x400;
static u32 itemGfxOffset7 = 0x100;
static u32 itemGfxOffset8 = 0x480;
static u32 itemGfxOffset3 = 0x200;
static u32 itemGfxOffset2 = 0x80;
// Offset and resource id of the katti graphic of each defense level
static u32 kattiGfxOffsets[] = {0x200, 0, 0};
static u32 kattiGfxResIds[] = {0x9c, 0x9f, 0xa0};
static u32 itemGfxOffset11 = 0x780;
static u32 itemGfxOffset12 = 0x680;
static u32 itemGfxOffset13 = 0x500;
static u32 itemGfxOffset15 = 0x600;
static u32 itemGfxOffset16 = 0x280;
static u32 itemGfxOffset14 = 0x580;
// Tile attributes of the blinking rupee icon while a rupee bonus runs, by cockpitObj.frame / 8
static const u16 rupeeBonusBlinkAttrs[] = {0x53, 0x3053, 0x1053, 0x3053, 0x2053, 0x3053};
static u32 itemGfxOffset5 = 0x780;
u32 *itemGfxOffsets[] = {
    (u32 *)&cockpitObj, (u32 *)&cockpitObj, &itemGfxOffset2, &itemGfxOffset3, &itemGfxOffset4, &itemGfxOffset5,
    &itemGfxOffset6, &itemGfxOffset7, &itemGfxOffset8, &itemGfxOffset9, &itemGfxOffset10, &itemGfxOffset11,
    &itemGfxOffset12, &itemGfxOffset13, &itemGfxOffset14, &itemGfxOffset15, &itemGfxOffset16, &itemGfxOffset10,
};
extern const u8 itemPaletteNos[] = {15, 3, 0, 0, 1, 15, 1, 0, 2, 1, 0, 15, 3, 0, 1, 3, 1}; // by item number

// Plays the heart alarm (sound 0x25) when the alarm timer is clear and the heart block is at most 0x10.
void heartAlart(void) {
    if ((frameState.frameCount & 0x3f) != 0 || frameCounter.pauseRequest != 0) {
        return;
    }
    if (cockpitState.hearts > 0x10) {
        return;
    }
    SoundReq(0x25);
}

// Returns 1 when a player with a low health (1..16) has a value above the counter at state+8.
s32 PinchCheck(void) {
    u8 i;
    s32 result;

    result = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        if (playerWork[i].entity->health != 0 && playerWork[i].entity->health <= 0x10) {
            if (PlGetReviveCost() > gameState.score) {
                result = 1;
            }
        }
    }
    return result;
}

// Starts or stops the pinch music and the pinch telop, then updates the background music.
void pinch_bgm_check(void) {
    if (PinchCheck() != 0) {
        if (gameState.isPinch == 0) {
            gameState.isPinch = 1;
            TelopRequest(0x4b4);
            telopRequest.params[2] = (u16)PlGetReviveCost();
        }
    } else {
        gameState.isPinch = 0;
    }
    BgmSet();
}

// Loads the katti graphic of the current player's defense power-up level when the level has changed.
void kattiUpdate(void) {
    u8 kind;

    kind = localPlayerWork->nutBits.defense;
    if (cockpitState.kattiKind == kind) {
        return;
    }
    cockpitState.kattiKind = kind;
    QueueDma(0x6014200, KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), kattiGfxResIds[cockpitState.kattiKind]) + kattiGfxOffsets[cockpitState.kattiKind], 0x180);
}

// cockpit_move() (0x02026e4c): per-frame HUD logic. Counts down the rupee gain and loss display timers, updates the
// katti, rupee and heart displays, refreshes the item graphics when the held item (or its flag) of a player changes,
// and counts down the per-player kakera timers that follow a heart pinch.
void cockpit_move(void) {
    s8 i;
    u8 zero;
    PlayerData *second;

    zero = 0;
    cockpitState.redraw = 1;
    if (cockpitState.rupeeLossTimer != 0) {
        if (cockpitState.rupeeLossTimer == 1) {
            cockpitState.rupeeLossTimer = 0;
            cockpitState.rupeeShown = 0;
            cockpitState.rupeeLoss = 0;
            if (cockpitState.rupeeGainTimer != 0) {
                cockpitState.rupeeShown = cockpitState.rupeeGain;
            }
            cockpitState.redraw = 1;
        } else if (frameCounter.pauseRequest == 0) {
            cockpitState.rupeeLossTimer = cockpitState.rupeeLossTimer - 1;
        }
    } else if (cockpitState.rupeeGainTimer != 0) {
        if (cockpitState.rupeeGainTimer == 1) {
            cockpitState.rupeeGainTimer = 0;
            cockpitState.rupeeShown = 0;
            cockpitState.rupeeGain = 0;
            cockpitState.redraw = 1;
        } else if (frameCounter.pauseRequest == 0) {
            cockpitState.rupeeGainTimer = cockpitState.rupeeGainTimer - 1;
        }
    }
    kattiUpdate();
    rupeeUpdate();
    heartUpdate(gameState.maxHearts[localPlayerIndex]);
    if (cockpitState.item != localPlayerWork->heldItem) {
        cockpitState.item = localPlayerWork->heldItem;
        cockpitState.itemState = localPlayerWork->magnetFlags & 2;
        make_item_color();
        make_item_char();
        cockpitState.redraw = 1;
    }
    if ((localPlayerWork->magnetFlags & 2) != cockpitState.itemState) {
        cockpitState.itemState = localPlayerWork->magnetFlags & 2;
        make_item_color();
    }
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        second = &playerWork[1];
        if (cockpitState.item2p != second->heldItem) {
            cockpitState.item2p = second->heldItem;
            cockpitState.itemState2p = second->magnetFlags & 2;
            make_item_color_2p();
            make_item_char_2p();
            cockpitState.redraw = 1;
        }
        if ((second->magnetFlags & 2) != cockpitState.itemState2p) {
            cockpitState.itemState2p = second->magnetFlags & 2;
            make_item_color_2p();
        }
    }
    heartAlart();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        for (i = 0; i < gameState.playerCount; i++) {
            if (cockpitState.kakeraTimer[i] == 0 && gameState.kakeraCount[i] >= 4) {
                Entity *player = playerWork[i].entity;
                EffectSet(player, 0x15, zero);
                TelopRequest(0x517);
                telopRequest.params[0] = (u16)(player->type + 1);
                telopRequest.params[2] = 500;
            }
            cockpitState.kakeraTimer[i] = cockpitState.kakeraTimer[i] - 1;
        }
    } else {
        if (cockpitState.kakeraTimer[0] == 0 && gameState.kakeraCount[0] >= 4) {
            Entity *player = playerWork[0].entity;
            Entity *player2 = playerWork[1].entity;
            EffectSet(player, 0x15, zero);
            EffectSet(player2, 0x15, zero);
            TelopRequest(0x517);
            telopRequest.params[0] = (u16)(player->type + 1);
            telopRequest.params[2] = 500;
        }
        cockpitState.kakeraTimer[0] = cockpitState.kakeraTimer[0] - 1;
    }
}

// Moves the displayed rupee count towards the counter at state+8 in steps of 1000, 100 or 10.
void rupeeUpdate(void) {
    s32 target;
    s32 diff;
    s32 current;
    u8 value;

    value = gameState.rupeeBonusFlags & 0x7f;
    if (cockpitState.rupeeBonus != value) {
        cockpitState.rupeeBonus = value;
        cockpitState.redraw = 1;
    }
    target = (s32)gameState.score;
    diff = abs_s32(target - cockpitState.rupees);
    if (diff == 0) {
        return;
    }
    if (diff > 1000) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 1000;
        } else {
            cockpitState.rupees = current - 1000;
        }
    } else if (diff > 100) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 100;
        } else {
            cockpitState.rupees = current - 100;
        }
    } else if (diff > 10) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 10;
        } else {
            cockpitState.rupees = current - 10;
        }
    } else {
        cockpitState.rupees = target;
    }
    cockpitState.redraw = 1;
}

// Moves the heart display counter (byte 8) one step towards the health of the current player.
void heartUpdate(u16 kind) {
    s32 health;

    if ((frameCounter.frame & 3) != 0) {
        return;
    }
    cockpitState.heartKind = (u8)kind;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 || (playerWork[0].callState == 0 && playerWork[1].callState == 0)) {
        health = localPlayerWork->entity->health;
    } else {
        health = 0;
    }
    if (cockpitState.hearts == health) {
        return;
    }
    cockpitState.redraw = 1;
    if (cockpitState.hearts < health) {
        cockpitState.hearts += 1;
        if ((cockpitState.hearts & 7) == 0) {
            SoundReq(7);
        }
    } else {
        cockpitState.hearts -= 1;
    }
}

// Background of the cockpit: the rupee, heart and kakera parts are drawn again.
void bg_trans_body(void) {
    rupee_disp();
    addrupee_disp();
    heart_disp();
    if (cockpitState.mapStep != 0) {
        kakera_disp();
        kinomi_write();
    }
}

// Transfers the background page when it is requested, otherwise adds the current page to the pending pages.
void cockpit_bg_trans(void) {
    if (cockpitState.redraw != 0) {
        bg_trans_body();
        cockpitState.transMask = 1 << cockpitState.bufferIndex;
        return;
    }
    switch (cockpitState.transMask & 3) {
    case 0:
    case 3:
    default:
        return;
    case 1:
    case 2:
        if ((cockpitState.transMask & (1 << cockpitState.bufferIndex)) != 0) {
            return;
        }
        bg_trans_body();
        cockpitState.transMask |= (u8)(1 << cockpitState.bufferIndex);
    }
}

// Writes the decimal digits of value, count of them from the right, to the tile map: two rows of tiles (the second 0x40
// bytes below the first), each digit gets its own tile (0x20 + digit and 0x40 + digit, OR-ed with the flags).
void cockpit_write_rupee(u16 *dst, u32 value, u8 count, u16 flags) {
    u32 digit;

    if (count == 0) {
        return;
    }
    do {
        digit = value % 10;
        dst[0] = (digit + 0x20) | flags;
        dst[0x20] = (digit + 0x40) | flags;
        value = value / 10;
        count -= 1;
        dst -= 1;
    } while (count != 0);
}

// Draws the rupee count (up to 99999, at least three digits) and its icon, which blinks during a rupee bonus.
void rupee_disp(void) {
    u32 rupees;
    u8 digits;
    u16 *page;
    u16 base;
    u16 base1;
    u16 base2;
    u16 *q;

    rupees = cockpitState.rupees;
    if (rupees >= 99999) {
        rupees = 99999;
    }
    if (rupees < 1000) {
        digits = 3;
    } else {
        digits = 4;
        if (rupees >= 10000) {
            digits = 5;
        }
    }
    page = (u16 *)hudTileMap[cockpitState.bufferIndex];
    q = page + 0x2d8;
    q[0] = 0;
    q[0x20] = 0;
    q[1] = 0;
    q[0x21] = 0;
    page = (u16 *)hudTileMap[cockpitState.bufferIndex] + (0x1d - digits) + 0x2c0;
    base = cockpitState.rupeeBonus == 0 ? 0x201c : rupeeBonusBlinkAttrs[cockpitObj.frame / 8];
    base1 = base + 1;
    base2 = base1 + 1;
    page[0] = base;
    page[1] = base1;
    page[0x20] = base2;
    page[0x21] = base2 + 1;
    cockpit_write_rupee((u16 *)hudTileMap[cockpitState.bufferIndex] + 0x2de, rupees, digits, 0x3000);
}

// Draws the signed amount of the latest rupee gain or loss above the count, unless a modal pause dialog covers it.
void addrupee_disp(void) {
    s32 frame[4];
    s32 value;
    u16 flags;
    u32 digits;
    u16 *page;
    u16 *p;
    u16 i;

    if (frameCounter.pauseRequest != 0 && (frameCounter.pauseRequest & 3) == localPlayerIndex &&
        Knife_Message_selectionDialog_isModal(&pauseDialogWindow) != 0) {
        Knife_Message_selectionDialog_getFrameSize(&pauseDialogWindow, &frame[3], &frame[2], &frame[1], &frame[0]);
        if (frame[2] + frame[0] >= 0x14) {
            return;
        }
    }
    p = (u16 *)hudTileMap[cockpitState.bufferIndex] + 0x29a;
    for (i = 0; i < 6; i++, p++) {
        p[0] = 0;
        p[0x20] = 0;
    }
    value = cockpitState.rupeeShown;
    if (value == 0) {
        return;
    }
    flags = value >= 0 ? 0x1000 : 0;
    if (value < 0) {
        value = -value;
    }
    if (value > 9999) {
        value = 9999;
    }
    if (value < 10) {
        digits = 1;
    } else if (value < 100) {
        digits = 2;
    } else {
        digits = 3;
        if (value >= 1000) {
            digits = 4;
        }
    }
    cockpit_write_rupee((u16 *)hudTileMap[cockpitState.bufferIndex] + 0x29e, value, digits, flags);
    page = (u16 *)hudTileMap[cockpitState.bufferIndex] + (0x1e - digits) + 0x280;
    if (cockpitState.rupeeShown > 0) {
        page[0] = 0x1030;
        page[0x20] = 0x1050;
    } else {
        page[0] = 0x31;
        page[0x20] = 0x51;
    }
}

// heart_disp() (0x0202765c): draws the heart meter into the HUD tile map. cockpitState.heartKind is the number of
// heart containers and cockpitState.hearts the displayed health in eighths of a heart. Every container is one tile
// on the upper row and one on the lower row, ten per line; the first line is at map + 0x21 tiles and the second
// one starts after container 9.
#pragma opt_strength_reduction off
#pragma opt_lifetimes off
void heart_disp(void) {
    u16 i;
    u16 *row;
    s16 health;
    u16 *map;

    map = (u16 *)hudTileMap[cockpitState.bufferIndex];
    health = cockpitState.hearts;
    row = map + 0x21;
    for (i = 0; i < cockpitState.heartKind; i++) {
        u16 col = i % 10;
        if (health > 8) {
            row[col] = 0x10;
            row[col + 0x20] = 0x16;
        } else if (health > 0) {
            row[col] = (health == 1) ? 0x13 : 0x14 - health / 2;
            row[col + 0x20] = 0x16;
        } else {
            row[col] = 0x14;
            row[col + 0x20] = 0x16;
        }
        health -= 8;
        if (health < 0) {
            health = 0;
        }
        if (i == 9) {
            row = map + 0x41;
        }
    }
    row = (u16 *)hudTileMap[cockpitState.bufferIndex];
    row[0x20] = 0x15;
    if (cockpitState.heartKind > 10) {
        row[0x40] = 0x15;
    }
}
#pragma opt_strength_reduction reset
#pragma opt_lifetimes reset

// Empty: cockpit_load and CockpitOn call it where the cockpit graphics are set up.
void func_02027778(void) {
}

// Tile patterns of the kakera meter, 3 by 2 each: an empty piece, a filled piece and the top and bottom of the frame
static const u16 kakeraPieceTiles[] = {
    0x33,  0x32,  0x34,  0x33,  0x52,  0x34,  // empty piece
    0x2b,  0x2f,  0x34,  0x4b,  0x4f,  0x34,  // filled piece
    0x35,  0x36,  0x37,  0x835, 0x836, 0x837, // top and bottom of the frame
};
// Sources of kakera_write for the fill levels 0 to 4, four pieces each
static const u8 kakeraFillPieces[] = {0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1};

// Original name from the debug build: kakera_write(unsigned char const*).
// Writes four kakera tiles: each source byte selects a 6-halfword tile pattern, written as a 3 by 2 block into the
// screen block of the current cockpit page (block at 0x1a8, rows 0x40 halfwords apart).
void kakera_write(const u8 *kakera) {
    u16 *dst;
    u8 count;
    u8 index;
    const u16 *pattern;

    dst = (u16 *)(hudTileMap[cockpitState.bufferIndex] + 0x1a8);
    count = 4;
    do {
        index = *kakera++;
        pattern = kakeraPieceTiles + index * 6;
        dst[0] = pattern[0];
        dst[1] = pattern[1];
        dst[2] = pattern[2];
        dst[0x20] = pattern[3];
        dst[0x21] = pattern[4];
        dst[0x22] = pattern[5];
        dst += 0x40;
        count--;
    } while (count != 0);
}

// Draws the kakera frame (two rows of three tiles) and then the filled pieces for the current fill level.
#pragma opt_propagation off
void kakera_disp(void) {
    u16 *block = (u16 *)(hudTileMap[cockpitState.bufferIndex]);
    const u16 *src = kakeraPieceTiles + 12;
    u16 *row = block + 0xb4;
    u32 level;

    row[0] = src[0];
    row[1] = src[1];
    row[2] = src[2];
    row = block + 0x1d4;
    row[0] = src[3];
    row[1] = src[4];
    row[2] = src[5];
    level = cockpitState.kakeraCount;
    if (level <= 4) {
        level = level << 2;
    } else {
        level = 0x10;
    }
    kakera_write(kakeraFillPieces + level);
    cockpitState.redraw = 1;
}
#pragma opt_propagation reset

// Original name from the debug build: kinomi_disp().
// The nine rows of the kinomi frame, six tile words each
static const u16 kinomiFrameTiles[][6] = {
    {0x35, 0x36, 0x36, 0x36, 0x36, 0x37}, {0x33, 0x38, 0x4a, 0xc, 0xc, 0x34},
    {0x835, 0x836, 0x836, 0x836, 0x836, 0x837}, {0x35, 0x36, 0x36, 0x36, 0x36, 0x37},
    {0x33, 0x39, 0x4a, 0xc, 0xc, 0x34}, {0x835, 0x836, 0x836, 0x836, 0x836, 0x837},
    {0x35, 0x36, 0x36, 0x36, 0x36, 0x37}, {0x33, 0x3a, 0x4a, 0xc, 0xc, 0x34},
    {0x835, 0x836, 0x836, 0x836, 0x836, 0x837},
};

// Writes nine six-halfword rows (rows 5 to 13 of the screen block, 0x40 bytes apart, starting at block + 8) from the
// table kinomiFrameTiles, then sets cockpitState.redraw.
void kinomi_disp(void) {
    u8 *block;
    u16 *row;
    const u16 *table;
    s32 index;
    u8 i;

    block = hudTileMap[cockpitState.bufferIndex];
    table = kinomiFrameTiles[0];
    i = 0;
    do {
        index = ((i + 5) << 8) / 8;
        row = (u16 *)(block + 8) + index;
        row[0] = table[0];
        row[1] = table[1];
        row[2] = table[2];
        row[3] = table[3];
        row[4] = table[4];
        row[5] = table[5];
        table += 6;
        i++;
    } while (i < 9);
    cockpitState.redraw = 1;
}

void kinomi_write_sub(u16 *dst, u8 mode, u16 value);

// kinomi_write (0x02027930): three kinomi tile pairs in the block selected by cockpitState.bufferIndex (0x800 bytes each). Each
// pair takes its mode from one of the 2-bit nutBits fields of the current player (localPlayerWork).
void kinomi_write(void) {
    kinomi_write_sub((u16 *)(hudTileMap[cockpitState.bufferIndex] + 0x8e + 0x100), localPlayerWork->nutBits.power, 0x2e);
    kinomi_write_sub((u16 *)(hudTileMap[cockpitState.bufferIndex] + 0x4e + 0x200), localPlayerWork->nutBits.defense, 0x102d);
    kinomi_write_sub((u16 *)(hudTileMap[cockpitState.bufferIndex] + 0xe + 0x300), localPlayerWork->nutBits.speed, 0x202c);
}

// Writes two tile words at dst: mode 0 blanks both with tile 0xc, mode 1 writes value then 0xc, any other mode writes
// value twice.
void kinomi_write_sub(u16 *dst, u8 mode, u16 value) {
    switch (mode) {
    case 0:
        dst[0] = 0xc;
        dst[1] = 0xc;
        return;
    case 1:
        dst[0] = value;
        dst[1] = 0xc;
        return;
    default:
        dst[0] = value;
        dst[1] = value;
        return;
    }
}

// make_item_color (0x02027a10): sets the palette bank (bits 12..15) of the first HUD tile word from the
// item's colour table entry. Item 7 becomes 4 when the byte at +0xe is 2, otherwise it stays 7.
void make_item_color(void) {
    u8 colorIndex;

    colorIndex = cockpitState.item;
    if (colorIndex == 7) {
        colorIndex = (cockpitState.itemState == 2) ? 4 : 7;
    }
    cockpitObj.entries[0].tileWord = (cockpitObj.entries[0].tileWord & ~0xf000) | (((u32)itemPaletteNos[colorIndex] << 28) >> 16);
}

// make_item_color_2p (0x02027a64): the same for the second player's item, bytes +0x2c and +0x2d, word at +0x14.
void make_item_color_2p(void) {
    u8 colorIndex;

    colorIndex = cockpitState.item2p;
    if (colorIndex == 7) {
        colorIndex = (cockpitState.itemState2p == 2) ? 4 : 7;
    }
    cockpitObj.entries[1].tileWord = (cockpitObj.entries[1].tileWord & ~0xf000) | (((u32)itemPaletteNos[colorIndex] << 28) >> 16);
}

// make_item_char (0x02027ab8): when the item index at +0xc is not 0, copies 0x80 bytes of item graphics to 0x06405d00.
// The graphics come from Zelda resource 0x287 when the state byte at 0x8e is 1 or 4, otherwise from 0xa1, offset by the
// table entry of the item index.
void make_item_char(void) {
    u8 *graphics;
    s32 useAltResource;

    if (cockpitState.item == 0) {
        return;
    }
    useAltResource = gameState.themeNo == 1 || gameState.themeNo == 4;
    if (useAltResource) {
        graphics = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x287);
    } else {
        graphics = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa1);
    }
    QueueDma(0x6405d00, graphics + *itemGfxOffsets[cockpitState.item], 0x80);
}

// make_item_char_2p (0x02027b44): the same for the second player, index at +0x2c, destination 0x06405d80.
void make_item_char_2p(void) {
    u8 *graphics;
    s32 useAltResource;

    if (cockpitState.item2p == 0) {
        return;
    }
    useAltResource = gameState.themeNo == 1 || gameState.themeNo == 4;
    if (useAltResource) {
        graphics = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x287);
    } else {
        graphics = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa1);
    }
    QueueDma(0x6405d80, graphics + *itemGfxOffsets[cockpitState.item2p], 0x80);
}
