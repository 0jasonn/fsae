#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "knife/message/knife_message_term.h"

// MessageTextRender::onTerminate() (0x020a0edc): ends the message, a waiting message is closed in two steps
void Knife_Message_MessageTextRender_onTerminate(void *a) {
    Knife::Message::MessageTextRender *self = (Knife::Message::MessageTextRender *)a;
    Knife::Message::MessageSceneInfo *scene = self->sceneInfo;

    if (scene->openMode != 2 && msgSelectState[0] == 1) { scene->waitMode = 6; msgSelectState[8] = msgSelectState[0] = 2; } else scene->waitMode = 2;
}
