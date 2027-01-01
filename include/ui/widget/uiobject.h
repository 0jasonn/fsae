#ifndef UI_WIDGET_UIOBJECT_H
#define UI_WIDGET_UIOBJECT_H

// UIObject: one animated value (a position that moves from one point to another over a duration).
// Original class UIObject (0x58 bytes). Fields not yet used by the functions in ui/fileselui.cpp are left as unk_.

#include "types.h"
#include "engine/res_anim.h"

// Animation curves of UIObject::movePos (the case numbers of its switch)
typedef enum AnimationCurve {
    ANIMATION_CURVE_LINER = 0,
    ANIMATION_CURVE_EASE_IN = 1,
    ANIMATION_CURVE_EASE_OUT = 2,
    ANIMATION_CURVE_NONE = 3
} AnimationCurve;

// Position pair used when the move result is copied
typedef struct UIPos2 {
    s32 x;
    s32 y;
} UIPos2;

// Interpolates from[0..1] to to[0..1] at ratio (0x1000 = the end).
typedef UIPos2 (*UIObjectCalcFunc)(const s32 *from, const s32 *to, s32 ratio);

struct UIObject {
    void setVisible(u8 on) {
        visible = on;
    }

    /* 00 */ u8 kind; // set from the argument of UIObject_init
    /* 01 */ u8 priority; // priority against the BG layers (OAM attribute 2), 1 from UIObject_init
    /* 02 */ u8 unk_02; // 1-based id of an object without a cell animation, written only
    /* 03 */ u8 visible; // 0: addOamUiObj draws nothing
    /* 04 */ u8 blinking; // hidden while frameCounter is below 0x3c
    /* 05 */ u8 frameCounter; // counts 0..0x77 and wraps, in UIObject_update
    /* 06 */ u8 unk_06[0x0a];
    /* 10 */ UIObjectCalcFunc calcFunc; // interpolation used by UIObject_updateMovePos
    /* 14 */ s32 fromX;
    /* 18 */ s32 fromY;
    /* 1c */ s32 toX;
    /* 20 */ s32 toY;
    /* 24 */ u8 unk_24[4];
    /* 28 */ s32 durationFP; // duration in frames << 12, 0 when no move is running
    /* 2c */ s32 elapsed; // time since the move started, same unit as durationFP >> 12
    /* 30 */ UIPos2 pos; // current position
    /* 38 */ u8 unk_38[0x48 - 0x38];
    /* 48 */ u16 cellResourceId; // id of the cell animation resource (set by fileSelUIViewCtrl::vfunc0)
    /* 4a */ u8 unk_4a[2];
    /* 4c */ s32 cellIndex; // slot index returned through subTask_GetNewCellAnimation
    /* 50 */ s32 scale; // 0x1000 = 1.0
    /* 54 */ NNSG2dCellAnimation *cellPlayer; // cell animation player
};

extern "C" {
void UIObject_movePos(UIObject *self, s32 x, s32 y, s32 duration, AnimationCurve curve);
BOOL UIObject_updateMovePos(UIObject *self, s32 step);
s32 UIObject_getDurationRatio(const UIObject *self);
BOOL UIObject_updateTime(UIObject *self, s32 step);
void UIObject_init(UIObject *self, u8 kind);
UIPos2 calc_liner(const s32 *from, const s32 *to, s32 ratio);
UIPos2 calc_easeIn(const s32 *from, const s32 *to, s32 ratio);
UIPos2 calc_easeOut(const s32 *from, const s32 *to, s32 ratio);
}

#endif
