#ifndef KNIFE_MESSAGE_KNIFEINFO_API_H
#define KNIFE_MESSAGE_KNIFEINFO_API_H

#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

struct KNIFE_MSGSYS;

// Source of the variables that the message tags ask the application for (Knife::Message::KnifeInfoGetter)
class KnifeInfoGetter : public IAppInfoGetter {
public:
    KnifeInfoGetter() : msg(NULL), fallback(0) {
    }
    virtual s32 getVariable(int index) const;
    virtual void getPlayerName(int index, Text *text) const;

    KNIFE_MSGSYS *msg; // 0x04: the message box with the variables, NULL when there is none
    s32 fallback;      // 0x08: value used while msg is NULL
};

}
}

#endif
