#include "engine/functions.h"
#include "knife/message/tilebuf.h"
#include "ui/widget/tile_record.h"
#include "knife/message/tcl_text.h"

// Icon table of the text context (TclTagCtx): records of the icons that tag 1 draws
typedef struct TclTagIcons {
    u8 unk_00[0x18];
    TileRecord **table; // 0x18
} TclTagIcons;

typedef struct TclTagCtx {
    u8 unk_00[0x1c];
    TclTagIcons *icons; // 0x1c
} TclTagCtx;

static inline int TclTagIcon_getHeight(TileRecord **icon) { return (s16)(*icon)->height; }

// TclText_DispatchTag (0x020b69f4): handles one control code of a text run. Each tag carries its size in the first
// u16 of the payload at the cursor. Code 1 draws an icon (index in the payload) at the pen position and advances, code 2
// sets the text colour, code 3 moves the pen by the payload value.
#pragma opt_propagation off
void TclText_DispatchTag(void *ctx, s32 code, TclText *self) {
    TclTagCtx *tagCtx = (TclTagCtx *)ctx;
    const u16 *payload;
    u8 baseline;
    TileRecord **icon;
    Point pos;

    switch (code) {
    case 1: {
        TclTagIcons *icons = tagCtx->icons;
        baseline = ((const NNSG2dFontResource *)self->source->data)->bitmap->cellHeight;
        payload = self->cursor;
        self->cursor = (const u16 *)((u8 *)payload + payload[0]);
        if (payload[0] != 4) {
            return;
        }
        u32 index = payload[1] - 1;
        icon = NULL;
        icon = icons->table + index;
        if (self->pendingAdvance) {
            self->pendingAdvance = 0;
            self->penX = self->penX + self->advance;
        }
        s32 y = self->penY + baseline - TclTagIcon_getHeight(icon);
        s32 x = self->penX;
        pos.x = x;
        pos.y = y;
        TileBuffer_blitMap(ctx, &pos.x, (void **)&icon);
        self->penX = self->penX + (s16)(*icon)->width;
        self->pendingAdvance = 1;
        break;
    }
    case 2:
        payload = self->cursor;
        self->cursor = (const u16 *)((u8 *)payload + payload[0]);
        if (payload[0] == 4) {
            self->color = payload[1];
        }
        break;
    case 3:
        payload = self->cursor;
        self->cursor = (const u16 *)((u8 *)payload + payload[0]);
        self->penX = self->penX + payload[1];
        self->pendingAdvance = 0;
        break;
    }
}
#pragma opt_propagation reset

// TclText_RunLine (0x020b6b3c): reads code units until the end pointer or a 0 / newline unit.
// Control codes (< 0x20) go to TclText_DispatchTag; other units are drawn by TclText_DrawChar.
void TclText_RunLine(TclText *self, const u16 *end, void *ctx) {
    u16 (*readChar)(const u16 **cursor) = self->source->readChar;
    u16 c;
    while (self->cursor < end) {
        c = readChar(&self->cursor);
        if (c == 0 || c == 0x0a) {
            return;
        }
        if (static_cast<s32>(c) < 0x20) {
            TclText_DispatchTag(ctx, c, self);
        } else {
            if (self->pendingAdvance) {
                self->penX += self->advance;
                self->pendingAdvance = 0;
            }
            s8 width = TclText_DrawChar(self->renderer, self->source, self->penX, self->penY, self->color, c);
            self->penX += width;
            self->pendingAdvance = 1;
        }
    }
}
