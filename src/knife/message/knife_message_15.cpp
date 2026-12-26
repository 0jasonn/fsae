#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "ui/message.h"

// Functions in this file:
//   MessageTextRender::onReadSyncTag (0x020a0844)
//   MessageTextRender::onReadNextTag (0x020a0898): an empty tag handler (named after its vtable slot, the debug build has no name)

// MessageTextRender::onReadSyncTag() (0x020a0844): flags the wait and, unless the scene is in mode 2, turns a waiting
// sync into wait mode 6
void Knife_Message_MessageTextRender_onReadSyncTag(Knife::Message::MessageTextRender *self) {
    self->sceneInfo->waitFlag = 1;
    if (self->sceneInfo->openMode != 2 && msgSelectState[0] == 1) {
        self->sceneInfo->subState = 6;
        msgSelectState[8] = msgSelectState[0] = 2;
    } else {
        self->sceneInfo->subState = 2;
    }
}

// MessageTextRender::onReadNextTag() (0x020a0898): an empty tag handler
void Knife_Message_MessageTextRender_onReadNextTag(void *a) {
}
