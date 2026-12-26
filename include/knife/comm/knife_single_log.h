#ifndef KNIFE_COMM_KNIFE_SINGLE_LOG_H
#define KNIFE_COMM_KNIFE_SINGLE_LOG_H

#include "engine/functions.h"
#include "sdk/fx/fx.h"
#include "engine/entity.h"

// Position pair entry used by the single player log (4 bytes, passed and returned by value).
typedef struct POS {
    s16 x;
    s16 y;
} POS;

namespace Knife {
namespace Single {
namespace SinglePlay {

// One log entry, 0x18 bytes. Field names are provisional.
class SinglePlayLog {
public:
    void Initialize(void);
    void SetPos(const POS &a, const POS &b, u16 kind, s32 c, s32 d, s32 e);
    int CheckEqualPos(const POS &a, const POS &b) const;

    u16 heldKeys;   // 0x00
    u8 unk_02[2];
    FixedPoint pos1; // 0x04: x of the entity (16.16)
    FixedPoint pos2; // 0x08: y of the entity (16.16)
    s32 speed;      // 0x0c
    s32 moveX;      // 0x10
    s32 moveY;      // 0x14
};

// Log list of the single player (0xc10 bytes). Entries start at +4 and are indexed with a 0x18 stride;
// the byte at +0 is the index the partner has reached and +1 the last written one. Field names are provisional.
class SinglePlayLogList {
public:
    void Initialize(void);
    const SinglePlayLog *GetCurrentLog(void) const;
    POS GetCurrentLogPos(void) const;
    POS GetNextLogPos(void) const;
    POS GetPrevLogPos(void) const;
    POS GetPosToInsert(u8 index) const;
    void ResetDistance(void);
    void UpdateCurrentLogDistance(s16 distance);

    u8 current;  // 0x00
    u8 newest;   // 0x01
    u8 count;    // 0x02: number of entries, at most 0x80
    u8 previous; // 0x03: index before the last change of current
    SinglePlayLog log[128]; // 0x04
    s32 distance; // 0xc04
    s32 sumX;     // 0xc08
    s32 sumY;     // 0xc0c
};

}
}
}

#endif
