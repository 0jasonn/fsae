#include "knife/comm/interrupt_section.h"

namespace Knife {
namespace Comm {

s32 WirelessManager::getState() const {
    InterruptDisabledSection section;
    return state;
}

}
}
