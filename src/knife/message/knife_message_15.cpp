#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"

// Functions in this file (onReadNop is an invented name, the debug build has none):
//   MessageTextRender::onReadSyncTag (0x020a0844)
//   MessageTextRender::onReadNop (0x020a0898): an empty tag handler

// MessageTextRender::onReadSyncTag() (0x020a0844): flags the wait and, unless the scene is in mode 2, turns a waiting
// sync into wait mode 6
void Knife_Message_MessageTextRender_onReadSyncTag(Knife::Message::MessageTextRender *self) {
    self->sceneInfo->waitFlag = 1;
    if (self->sceneInfo->mode25 != 2 && data_0217d350[0] == 1) {
        self->sceneInfo->waitMode = 6;
        data_0217d350[8] = data_0217d350[0] = 2;
    } else {
        self->sceneInfo->waitMode = 2;
    }
}

// MessageTextRender::onReadNop() (0x020a0898): an empty tag handler
void Knife_Message_MessageTextRender_onReadNop(void *a) {
}
