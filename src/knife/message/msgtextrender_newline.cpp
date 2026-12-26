#include "knife/message/msgtextrender.h"

extern "C" void Knife_Message_MessageTextRender_onReadNewLine(Knife::Message::MessageTextRender *self) {
    if (self->sceneInfo->openMode != 2) {
        self->sceneInfo->waitTimer = 2;
    } else {
        self->sceneInfo->lineState = 3;
    }
    switch (self->sceneInfo->lineState) {
    case 0: self->sceneInfo->lineChangeReq = 1; break;
    case 2: self->sceneInfo->subState = 5; break;
    default: self->sceneInfo->subState = 4; break;
    }
    self->sceneInfo->lineState = (self->sceneInfo->lineState ^ 1) | 2;
    self->sceneInfo->isCharDrawn = 0;
    if (self->sceneInfo->noTelopWait != 0) {
        self->sceneInfo->waitTimer = 1;
    }
}
