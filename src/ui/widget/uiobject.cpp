#include "engine/functions.h"
#include "global.h"
#include "knife/message/addoam.h"
#include "ui/oam_entry.h"
#include "engine/cell_to_oams.h"
#include "engine/oam_ring.h"
#include "engine/res_player_api.h"
#include "ui/widget/uiobject.h"

// UIObject, the sprite object of the menus (names from the debug build): its setup, per-frame update, moves with the
// liner, ease-in and ease-out curves, and drawing of its cell animation into the OAM buffer.

// addOamUiObj (0x020ac8b4): renders the cell animation of a UIObject into the OAM buffer (oam entries, size = buffer
// size), applies the object priority, works out the bounding box of the entries and pushes them to the OAM ring unless
// the box is off screen. Returns the number of entries.
u32 addOamUiObj(GXOamAttr *oam, u32 size, UIObject *obj) {
    u32 count;

    if (obj->visible == 0) {
        return 0;
    }
    if (obj->blinking != 0 && obj->frameCounter < 0x3c) {
        return 0;
    }
    count = NNS_G2dMakeCellToOams(oam, (u16)size, obj->cellPlayer->cell, NULL,
                            (const NNSG2dFVec2 *)&obj->pos.x, 0, 0);
    for (s32 i = 0; i < (s32)count; i++) {
        GXOamAttr *entry = &oam[i];
        entry->attr2 = (entry->attr2 & ~0xc00) | (obj->priority << 10);
    }
    UiOamSizeTable table = uiObject_oamSizeTable;
    const UiOamWord *first = (const UiOamWord *)oam;
    u32 index = first->shape * 4 + first->size;
    const UiOamSize *sizes = table.entry;
    s32 left = first->x;
    s32 top = first->y;
    s32 right = table.entry[index].w + left;
    s32 bottom = sizes[index].h + top;

    for (s32 i = 1; i < (s32)count; i++) {
        if (left > ((const UiOamWord *)&oam[i])->x) {
            left = ((const UiOamWord *)&oam[i])->x;
        }
        if (right > ((const UiOamWord *)&oam[i])->x + table.entry[index].w) {
            right = ((const UiOamWord *)&oam[i])->x + table.entry[index].w;
        }
        if (top > ((const UiOamWord *)&oam[i])->y) {
            top = ((const UiOamWord *)&oam[i])->y;
        }
        if (bottom < ((const UiOamWord *)&oam[i])->y + table.entry[index].h) {
            bottom = ((const UiOamWord *)&oam[i])->y + table.entry[index].h;
        }
    }
    if (right < 0 || left >= 0x100) {
        return 0;
    }
    top = top % 256;
    bottom = bottom % 256;
    if (top >= 0xc0 && top <= 0xff && right >= 0xc0 && bottom <= 0xff) {
        return 0;
    }
    if (obj->pos.y >> 12 > 0xc0) {
        if (bottom < 0xc0) {
            return 0;
        }
    }
    if (count != 0) {
        OamRing_Push((OamRing *)&screenResources, (const OamRecord *)oam, (s32)count);
    }
    return count;
}

// calc_liner, calc_easeIn and calc_easeOut (names from the debug build) return the interpolated pair by value (ABI: the hidden result pointer is the first argument, the same as
// UIObjectCalcFunc in ui/widget/uiobject.h).

extern const s16 sinCosTable[][2]; // easing table: the first value of each row is used by the ease curves

// Linear interpolation of from and to by ratio (0x1000 is the end)
UIPos2 calc_liner(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight = ratio >> 3;
    s32 toX = to[0];
    s32 toY = to[1];

    result.x = (from[0] * (0x200 - weight) + toX * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + toY * weight) >> 9;
    return result;
}

// Ease-in curve: the ratio is pulled back by the table value, then interpolated as in calc_liner
UIPos2 calc_easeIn(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight;

    weight = ratio + (((s16)sinCosTable[(ratio << 3) >> 4][0] * (s16)-0x517) >> 12);
    weight >>= 3;
    result.x = (from[0] * (0x200 - weight) + to[0] * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + to[1] * weight) >> 9;
    return result;
}

// Ease-out curve: the same as calc_easeIn with the table value added
UIPos2 calc_easeOut(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight;

    weight = ratio + (((s16)sinCosTable[(ratio << 3) >> 4][0] * (s16)0x517) >> 12);
    weight >>= 3;
    result.x = (from[0] * (0x200 - weight) + to[0] * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + to[1] * weight) >> 9;
    return result;
}

// UIObject::init(unsigned char) (0x020acbf4): clears the object, stores the kind, sets the active flags, liner curve
void UIObject_init(UIObject *self, u8 kind) {
    MI_CpuFill8(self, 0, sizeof(UIObject));
    self->kind = kind;
    self->visible = 1;
    self->calcFunc = calc_liner;
    self->priority = 1;
}

// UIObject::update() (0x020acc2c): advances the move, the frame counter (wraps after 0x77) and the attached animation
extern "C" void UIObject_update(UIObject *self);
void UIObject_update(UIObject *self) {
    if (self->durationFP != 0) {
        UIObject_updateMovePos(self, 0x1000);
    }
    ++self->frameCounter;
    if (self->frameCounter > 0x77) {
        self->frameCounter = 0;
    }
    if (self->cellPlayer == NULL) {
        return;
    }
    NNS_G2dTickCellAnimation(self->cellPlayer, self->scale);
}

// UIObject::updateTime(long) (0x020acc7c): adds step to the elapsed time, returns TRUE once the duration is reached
BOOL UIObject_updateTime(UIObject *self, s32 step) {
    self->elapsed += step;
    if (self->elapsed >= self->durationFP) {
        self->elapsed = self->durationFP;
        return TRUE;
    }
    return FALSE;
}

// UIObject::movePos (0x020acca0): starts a move from the current position to (x, y) over duration frames
void UIObject_movePos(UIObject *self, s32 x, s32 y, s32 duration, AnimationCurve curve) {
    self->fromX = self->pos.x;
    self->fromY = self->pos.y;
    self->toX = x;
    self->toY = y;
    self->durationFP = duration << 12;
    self->elapsed = 0;
    switch (curve) {
    case ANIMATION_CURVE_LINER:
        self->calcFunc = calc_liner;
        break;
    case ANIMATION_CURVE_EASE_IN:
        self->calcFunc = calc_easeIn;
        break;
    case ANIMATION_CURVE_EASE_OUT:
        self->calcFunc = calc_easeOut;
        break;
    case ANIMATION_CURVE_NONE:
        break;
    }
}

// The interpolation functions return the two coordinates by value (see calc_liner above).
BOOL UIObject_updateMovePos(UIObject *self, s32 step) {
    BOOL finished;
    s32 ratio;

    finished = UIObject_updateTime(self, step);
    ratio = UIObject_getDurationRatio(self);
    UIPos2 result = self->calcFunc(&self->fromX, &self->toX, ratio);
    self->pos = result;
    return finished;
}

// UIObject::getDurationRatio (0x020acd74): progress of the move as 0..0x1000, or 0x1000 when no move is running
s32 UIObject_getDurationRatio(const UIObject *self) {
    if (self->durationFP == 0) {
        return 0x1000;
    }
    return _s32_div_f(self->elapsed, self->durationFP >> 12);
}
