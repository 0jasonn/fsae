#ifndef KNIFE_MESSAGE_KNIFEINFO_API_H
#define KNIFE_MESSAGE_KNIFEINFO_API_H

// Functions defined in src/game/knifeinfo*.cpp.

#include "engine/entity.h"

namespace Knife { namespace Message { struct KNIFE_MSGSYS; } }

// Source of the variables a message can show (Knife::Message::KnifeInfoGetter)
typedef struct KnifeInfoGetter {
    void *vtbl;         // 0x00
    Knife::Message::KNIFE_MSGSYS *msg; // 0x04: the message box with the variables, NULL when there is none
    s32 fallback;       // 0x08: value used while msg is NULL
} KnifeInfoGetter;

extern "C" {
s32 Knife_Message_KnifeInfoGetter_getVariable(const void *a, s32 index);
}

#endif
