#include "engine/functions.h"
#include "knife/subtask/subtask_push_oam.h"
#include "knife/message/addoam.h"
#include "knife/app/knife_app.h"
#include "engine/screen_globals.h"
#include "engine/res_player_api.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "game/setbg.h"
#include "engine/subtask_status.h"

// Subtask draw helpers: item icons and values written into BG cells, and the OAM helpers.

// subtask_draw_total_ruppy (0x0209ca38): number of ruppies, then the rupee icon to its right.
void subtask_draw_total_ruppy(s32 x, s32 y, u32 mode, u8 *buf) {
    s32 width = set_bg_num_8_16(buf, x, y, 4, mode, 8, 1);

    set_bg_NULL_16_16(buf, x - 2, y);
    set_bg_char_16_16(buf, x + 6 - width, y, 5, 0x7e);
}

// Writes the medal count as 3 cells of 8x8 digits at (x, y).
void subtask_draw_medal(s32 x, s32 y, u32 mode, u8 *buf) {
    set_bg_num_8_8(buf, x, y, 1, mode, 3, 0);
}

// Draws the 16x16 great spin attack (daikaitengiri) icon at (x, y), or a blank when mode is 0.
void subtask_draw_daikaitengiri(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 1, 0x6e);
    }
}

// Draws the 16x16 Master Sword icon at (x, y), or a blank when mode is 0.
void subtask_draw_mastersword(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 1, 0x70);
    }
}

// Draws the 16x16 wind temple (kazenosinden) icon at (x, y), or a blank when mode is 0.
void subtask_draw_kazenosinden(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 3, 0x72);
    }
}

// Draws the 16x16 temple of time (tokinoshinden) icon at (x, y), or a blank when mode is 0.
void subtask_draw_tokinoshinden(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 3, 0x74);
    }
}

// Draws the 16x16 training ground (shuurenjo) icon at (x, y), or a blank when mode is 0.
void subtask_draw_shuurenjo(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 4, 0x76);
    }
}

// subtask_draw_mori_key (0x0209cc80): the key icon, palette depends on the mode (1 to 3).
void subtask_draw_mori_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7b);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7b);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 5, 0x7b);
        break;
    }
}

// Subtask draw helpers, 0x0209cd18 to 0x0209cdb0: queue a BG character write for mode 1 to 3.

// Draws the 8x16 ice key icon at (x, y) in the palette of mode 1 to 3; nothing for 0.
void subtask_draw_ice_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7c);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7c);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 7, 0x7c);
        break;
    }
}

// Draws the 8x16 fire key icon at (x, y) in the palette of mode 1 to 3; nothing for 0.
void subtask_draw_fire_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7d);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7d);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 6, 0x7d);
        break;
    }
}

extern u8 subtaskPlayerColors[];

// Write attr0 and attr1 together, followed by the tile, priority and palette in attr2.
BOOL subtask_draw_oam(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr) {
    attr->attr01 = (u32)shape | ((u32)y & 0xff) | (((u32)x << 23) >> 7);
    attr->attr2 = (u16)(charNo | 0x400 | ((u32)palette << 12));
    return TRUE;
}

// Like subtask_draw_oam, with an OAM effect added to the first two attributes; returns TRUE.
BOOL subtask_draw_oam_eff(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr, GXOamEffect effect) {
    attr->attr01 = (u32)shape | ((u32)y & 0xff) | (((u32)x << 23) >> 7) | (u32)effect;
    attr->attr2 = (u16)(charNo | 0x400 | ((u32)palette << 12));
    return TRUE;
}

// Adds the OBJ of the "you" marker at (x, y) with the palette.
BOOL subtask_draw_oam_you(s32 x, s32 y, s32 palette, GXOamAttr *attr) {
    return subtask_draw_oam(x, y, 0x140, palette, (GXOamShape)0x80004000, attr);
}

// Writes the OBJ of the Link cell animation at (x, y) with priority 1, ticks it by c and returns the number of OBJ.
s32 subtask_draw_oam_link(s32 x, s32 y, NNSG2dCellAnimation *anim, GXOamAttr *attr, s32 c) {
    s32 i;
    s32 pos[2];
    s32 count;

    pos[0] = x;
    pos[1] = y;
    count = NNS_G2dMakeCellToOams(attr, 4, anim->cell, NULL, (const NNSG2dFVec2 *)pos, 0, 0);
    NNS_G2dTickCellAnimation(anim, c);
    for (i = 0; i < count; i++) {
        attr[i].attr2 = (attr[i].attr2 & ~0xc00) | 0x400;
    }
    return count;
}

// subtask_redraw_text (0x0209cf68): Knife_Message_RedrawText with no argument list.
void subtask_redraw_text(s32 index) {
    Knife_Message_RedrawText(index, 0);
}

// subtask_setFlag (0x0209cf78): stores a byte in the subtask flag table.
void subtask_setFlag(u32 index, s8 value) {
    subtaskPlayerColors[index] = value;
}

// subtask_getFlag (0x0209cf88): reads a signed byte from the subtask flag table.
s8 subtask_getFlag(u32 index) {
    return (s8)subtaskPlayerColors[index];
}

// subtask_draw_player_status (0x0209cf98): draws the player's counters and item icons. buf1 is the BG character
// buffer, buf2 the palette buffer; index is the base row.
void subtask_draw_player_status(u8 *buf1, u8 *buf2, SUBTASK_PLAYER_WORK *pw, s32 index, u16 palette) {
    s32 keyRow;

    subtask_draw_total_ruppy(0x15, index + 6, pw->ruppyValue, buf1);
    set_bg_char_16_16(buf1, 0x13, index + 4, 3, 0x78);
    set_bg_char_8_8(buf1, 0x15, index + 5, 1, 0x55);
    subtask_draw_medal(0x16, index + 5, pw->medalValue, buf1);
    subtask_draw_daikaitengiri(8, index + 6, pw->daikaitengiri, buf1);
    subtask_draw_mastersword(0xa, index + 6, pw->mastersword, buf1);
    subtask_draw_kazenosinden(2, index + 5, pw->kazenosinden, buf1);
    subtask_draw_tokinoshinden(0xd, index + 6, pw->tokinoshinden, buf1);
    subtask_draw_shuurenjo(0xf, index + 6, pw->shuurenjo, buf1);
    keyRow = index + 4;
    subtask_draw_mori_key(0x1a, keyRow, pw->moriKey, buf1);
    subtask_draw_ice_key(0x1b, keyRow, pw->iceKey, buf1);
    subtask_draw_fire_key(0x1c, keyRow, pw->fireKey, buf1);
    set_bg_pal_xywh(buf2, 2, index + 4, 0x1c, 4, palette);
}

// subtask_draw_status_wallpaper (0x0209d128): draws the panels of the connected players over the wall paper and returns
// how many there are. A new panel slides in from the right. drawMode 2 also draws the link markers.
s32 subtask_draw_status_wallpaper(s32 layoutMode, s32 drawMode) {
    SubtaskStatusSlot *slot;
    BOOL solo;
    s32 y;
    u8 *paletteBuffer;
    s32 offset;
    s32 j;
    s32 charNo;
    s32 i;
    s32 row;
    s32 count;
    s32 x;
    s32 linkedCount;
    SubtaskStatusSprite *sprite;

    linkedCount = 0;
    screenResources.work->bgBuffer = (u8 *)screenResources.bg[1].info.scrChunk->rawData;
    paletteBuffer = (u8 *)screenResources.bg[2].info.scrChunk;
    solo = FALSE;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        solo = TRUE;
    }
    for (i = 0; i < 4; i++) {
        slot = &screenResources.slots[i];
        SUBTASK_PLAYER_WORK &status = screenResources.work->status[i];
        sprite = &screenResources.sprites[slot->spriteIndex];
        GetSubtaskPlayerStatus(i, &status);
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (i > 0) {
                status.linkOk = 0;
            }
        }
        if (status.linkOk == 0) {
            if (screenResources.linkShown[i + 1] == 0) {
                screenResources.slideX[i] = 0xf0;
            }
            row = i * 4;
            screenResources.linkShown[i] = status.linkOk;
            set_bg_NULL_xywh(screenResources.work->bgBuffer, 2, row + 4, 0x1c, 4);
            set_bg_NULL_xywh(paletteBuffer + 0xc, 2, row + 4, 0x1c, 4);
            continue;
        }
        slot->spriteIndex = status.playerColor;
        linkedCount++;
        offset = i * 4;
        if (screenResources.linkShown[i] == 0) {
            subtask_redraw_text(i);
        }
        screenResources.linkShown[i] = status.linkOk;
        {
            s32 countdown = screenResources.slideX[i];
            if (countdown > 0) {
                if (countdown > 0x40) {
                    screenResources.slideX[i] = countdown - 8;
                } else if (countdown > 0x20) {
                    screenResources.slideX[i] = countdown - 4;
                } else if (countdown > 0x10) {
                    screenResources.slideX[i] = countdown - 2;
                } else if (countdown > 0) {
                    screenResources.slideX[i] = countdown - 1;
                }
            }
        }
        if (layoutMode == 0 && status.linkOk != 0) {
            if (solo) {
                subtask_draw_player_status(screenResources.work->bgBuffer,
                                           (u8 *)screenResources.bg[2].info.scrChunk->rawData, &status, offset, 3);
            } else {
                subtask_draw_player_status(screenResources.work->bgBuffer,
                                           (u8 *)screenResources.bg[2].info.scrChunk->rawData, &status, offset,
                                           (u16)(status.playerColor + 5));
            }
        }
        if (status.isLocal != 0) {
            slot->frameCount++;
            if (slot->frameCount % 30 == 0) {
                slot->blinkStep++;
            }
            if ((slot->blinkStep & 1) == 0) {
                x = screenResources.slideX[i] + (slot->x >> 12) - 12;
                y = slot->y >> 12;
                charNo = sprite->baseChar + 7;
                if (layoutMode != 0 && i != 0) {
                    x += 0x20;
                } else if (drawMode != 2) {
                    x -= 2;
                    y -= 6;
                    if (i > 0) {
                        charNo = 0xb;
                    }
                }
                count = subtask_draw_oam_you(x, y, charNo, screenResources.work->oam);
                PushOam(screenResources.work, count);
            }
        }
        if (!solo) {
            s32 y = i * 0x20 + 0x21;
            s32 x = screenResources.slideX[i];
            s32 tile = i * 2 + 0x104;
            charNo = sprite->baseChar + 7;
            if (drawMode != 2 && i > 0) {
                charNo = 0xb;
            }
            s32 count = subtask_draw_oam(x + 0x11, y, tile, charNo, (GXOamShape)0x4000, screenResources.work->oam);
            PushOam(screenResources.work, count);
        }
        if (drawMode == 2) {
            s32 slide = screenResources.slideX[i];
            s32 linkX = slot->x;
            s32 linkY = slot->y;
            if (solo) {
                slide -= 6;
            }
            s32 count = subtask_draw_oam_link(linkX + (slide << 12), linkY, sprite->anim, screenResources.work->oam, 0);
            PushOam(screenResources.work, count);
            if (solo) {
                SubtaskStatusSlot *other = &screenResources.slots[1];

                GetSubtaskPlayerStatus(1, &status);
                other->spriteIndex = status.playerColor;
                count = subtask_draw_oam_link(slot->x + 0xa000, 0x30000,
                                              screenResources.sprites[other->spriteIndex].anim,
                                              screenResources.work->oam, 0);
                PushOam(screenResources.work, count);
            }
        }
    }
    if (drawMode == 2) {
        for (j = 0; j < 4; j++) {
            sprite = &screenResources.sprites[j];
            NNS_G2dTickCellAnimation(sprite->anim, sprite->animStep);
        }
    }
    DC_FlushRange(screenResources.work->bgBuffer, 0x600);
    subTaskSendScr(1, screenResources.work->bgBuffer, 0, 0x600);
    DC_FlushRange(paletteBuffer + 0xc, 0x600);
    subTaskSendScr(2, paletteBuffer + 0xc, 0, 0x600);
    return linkedCount;
}
