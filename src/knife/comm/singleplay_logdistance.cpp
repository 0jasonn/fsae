#include "engine/functions.h"
#include "global.h"
#include "knife/comm/knife_single_log.h"

namespace Knife {
namespace Single {
namespace SinglePlay {

// SinglePlayLogList::UpdateCurrentLogDistance(short) (0x0209a480): walks back from the newest entry, adding up the
// distances between neighbouring entries, until target (in pixels) or the current entry is reached. The entry reached
// becomes the current one.
void SinglePlayLogList::UpdateCurrentLogDistance(s16 target) {
    unk_02[1] = current;
    u16 index = newest;
    if (index == current) {
        ResetDistance();
        return;
    }
    distance = 0;
    do {
        int prev = index;
        index = (u8)((index + 127) % 128);
        s32 offsetX = log[prev].moveX * 16;
        s32 offsetY = log[prev].moveY * 16;
        VecFx32 from = {0, 0, 0};
        from.x = log[prev].pos1.WORD / 16 - offsetX;
        from.y = log[prev].pos2.WORD / 16 - offsetY;
        VecFx32 to = {0, 0, 0};
        to.x = log[index].pos1.WORD / 16;
        to.y = log[index].pos2.WORD / 16;
        distance += VEC_Distance(&from, &to);
    } while (distance < (target << 12) && index != current);
    current = index;
}

// SinglePlayLogList::ResetDistance() (0x0209a598): the distance between the positions of the current and the oldest log
// entry (16.16 values divided by 16)
void SinglePlayLogList::ResetDistance(void) {
    VecFx32 currentPos = {0, 0, 0};
    currentPos.x = log[current].pos1.WORD / 16;
    currentPos.y = log[current].pos2.WORD / 16;
    VecFx32 oldestPos = {0, 0, 0};
    oldestPos.x = log[newest].pos1.WORD / 16;
    oldestPos.y = log[newest].pos2.WORD / 16;
    distance = VEC_Distance(&currentPos, &oldestPos);
}

}
}
}
