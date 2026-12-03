#include "knife/message/msgtextrender.h"

extern "C" void Knife_Message_MessageTextRender_onReadNewLine(Knife::Message::MessageTextRender *self) {
    if (((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->openMode != 2) {
        ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->waitTimer = 2;
    } else {
        ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->unk_df = 3;
    }
    switch (((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->unk_df) {
    case 0: ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->lineChangeReq = 1; break;
    case 2: ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->subState = 5; break;
    default: ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->subState = 4; break;
    }
    ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->unk_df = (((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->unk_df ^ 1) | 2;
    ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->unk_d9 = 0;
    if (((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->noTelopWait != 0) {
        ((Knife::Message::KNIFE_MSGSYS *)self->sceneInfo)->waitTimer = 1;
    }
}
