#include "ui/groupcreateui.h"
#include "ui/session_flags.h"
#include "ui/fileselui.h"
#include "engine/functions.h"
#include "engine/screen_globals.h"

void groupCreateUIView_viewWillApper(GroupCreateUIView *self) {
    s32 entry = 0;
    u8 *pending = &data_0217d30c;
    if (*pending) {
        if ((s8)((u8 *)&data_0217d23c)[0xd1] == 4) {
            basedUIView_push_view((basedUIView *)data_0217e6f0, self->secondView);
            return;
        }
        s8 *state = &data_0217d30e;
        if (*state == -1) {
            self->unk_60 = 1;
            *state = 0;
        }
        *pending = 0;
        entry = 1;
    }
    s32 empty = self->entryCount == 0;
    if (!empty) {
        self->entryCount--;
        entry = self->entries[self->entryCount];
    }
    self->unk_5c = 0;
    if (self->unk_60) self->unk_5f = 7;
    else if (entry) self->unk_5f = 1;
    else self->unk_5f = 0;
    knife_title_dialogDisp(0x83c);
}
