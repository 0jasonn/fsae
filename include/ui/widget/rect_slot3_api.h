#ifndef UI_WIDGET_RECT_SLOT3_API_H
#define UI_WIDGET_RECT_SLOT3_API_H

#include "engine/entity.h"

// TODO(headers): this declaration of RectObjLink_init differs from the shared one; see the header restructure report.
extern "C" void RectObjLink_init(void *self);
// TODO(headers): this declaration of RectObjLink_setGeometry differs from the shared one;
// see the header restructure report.
extern "C" void RectObjLink_setGeometry(void *self, s16 *pos, s16 *size, s32 value);

// rect_slot3: functions RectSlot2_setFlag (0x020bbb70), RectSlot3_init (0x020bbb78) and RectSlot3_setGeometry
// (0x020bbba0), provisional names.

extern u8 rectSlot3Vtable[];

// Record of the list family with the vtable rectSlot3Vtable: the word at +0x20 and the flag byte at +0x28
typedef struct RectSlot3 {
    void *vtable;      // 0x00
    u8 unk_04[0x1c];
    s32 text;        // 0x20
    u8 unk_24[4];
    s32 unk_28;        // 0x28 (byte access in RectSlot2_setFlag)
    s32 unk_2c;
    s32 unk_30;
    s32 unk_34;
} RectSlot3;

extern "C" {
void RectSlot2_setFlag(void *self, s32 flag);
void RectSlot3_setGeometry(RectSlot3 *self, void *owner, s32 value);
}

#endif
