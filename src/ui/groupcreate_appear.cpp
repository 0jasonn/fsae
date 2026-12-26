#include "ui/groupcreateui.h"
#include "ui/session_flags.h"
#include "ui/fileselui.h"
#include "engine/functions.h"
#include "engine/screen_globals.h"

void groupCreateUIView_viewWillApper(GroupCreateUIView *self) {
    s32 entry = 0;
    u8 *pending = &menuReturnFlag;
    if (*pending) {
        if ((s8)screenFlags.lobbyNextScreen == 4) {
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
            return;
        }
        s8 *state = &menuReturnError;
        if (*state == -1) {
            self->hasConnectError = 1;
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
    self->timer = 0;
    if (self->hasConnectError) self->state = 7;
    else if (entry) self->state = 1;
    else self->state = 0;
    knife_title_dialogDisp(0x83c);
}
