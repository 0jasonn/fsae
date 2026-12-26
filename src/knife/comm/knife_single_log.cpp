#include "engine/functions.h"
#include "global.h"
#include "knife/comm/knife_single_log.h"

// Knife::Single::SinglePlay::SinglePlayLog, 0x0209fa4 to 0x0209a02c. The constructor stays a plain extern "C" function.

namespace Knife {
namespace Single {
namespace SinglePlay {

// SinglePlayLog::SinglePlayLog() (0x0209fa4)
extern "C" SinglePlayLog *Knife_Single_SinglePlay_SinglePlayLog_SinglePlayLog(SinglePlayLog *self);
SinglePlayLog *Knife_Single_SinglePlay_SinglePlayLog_SinglePlayLog(SinglePlayLog *self) {
    self->Initialize();
    return self;
}

// SinglePlayLog::Initialize() (0x0209fb8)
void SinglePlayLog::Initialize(void) {
    heldKeys = 0;
    *(u32 *)&pos2 = 0;
    *(u32 *)&pos1 = 0;
    speed = 0;
    moveY = 0;
    moveX = 0;
}

// SinglePlayLog::SetPos(POS const&, POS const&, unsigned short, long, long, long) (0x0209fd8)
void SinglePlayLog::SetPos(const POS &a, const POS &b, u16 kind_, s32 c_, s32 d_, s32 e_) {
    *(u32 *)&pos1 = *(const u32 *)&a;
    *(u32 *)&pos2 = *(const u32 *)&b;
    heldKeys = kind_;
    speed = c_;
    moveX = d_;
    moveY = e_;
}

// SinglePlayLog::CheckEqualPos(POS const&, POS const&) const (0x0a008): nonzero unless both positions match
int SinglePlayLog::CheckEqualPos(const POS &a, const POS &b) const {
    return !(*(const u32 *)&pos1 == *(const u32 *)&a && *(const u32 *)&pos2 == *(const u32 *)&b);
}

// SinglePlayLogList::SinglePlayLogList() (0x0a02c): constructs the entries, then Initialize.
extern "C" SinglePlayLogList *Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(SinglePlayLogList *self);
SinglePlayLogList *Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(SinglePlayLogList *self) {
    SinglePlayLog *end = self->log + 128;
    SinglePlayLog *entry = self->log;

    do {
        Knife_Single_SinglePlay_SinglePlayLog_SinglePlayLog(entry);
        entry++;
    } while (entry < end);
    self->Initialize();
    return self;
}

// SinglePlayLogList::Initialize() (0x0a060)
void SinglePlayLogList::Initialize(void) {
    newest = 0;
    current = 0;
    unk_02[1] = 0;
    unk_02[0] = 0;
    distance = 0;
    sumY = 0;
    sumX = 0;
}

}
}
}

// Knife::Single::SinglePlay::SinglePlayLogList::SetLog, 0x0209a084 and 0x0209a2e0 (both overloads are plain extern "C"
// functions named by their symbols.txt names, object pointer first). The POS arguments are 16.16 values stored as
// one 32 bit word each (the entity x and y at +0x30 and +0x34). Header names: current (+0) is the cursor, oldest (+1)
// is the newest index written by SetLog, unk_02[1] (+3) the previous cursor, unk_02[0] (+2) the entry count.

namespace Knife {
namespace Single {
namespace SinglePlay {

// SetLog(POS const&, POS const&, unsigned short, long, short, short, short) (0x0209a084): appends an entry at the newest
// index, or writes the first one. A position equal to the newest entry's, directly or after the sums are subtracted,
// is not added.
extern "C" int Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a084(SinglePlayLogList *self, const POS &a, const POS &b, u16 kind, s32 c, s16 threshold, s16 sumAddA, s16 sumAddB);
int Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a084(SinglePlayLogList *self, const POS &a, const POS &b, u16 kind, s32 c, s16 threshold, s16 sumAddA, s16 sumAddB) {
    if (self->unk_02[0] != 0) {
        s32 adjA;
        s32 adjB;
        u8 prevIndex;

        if (self->log[self->newest].CheckEqualPos(a, b) != 0) {
            adjA = *(const s32 *)&a;
            adjB = *(const s32 *)&b;
            self->sumX += sumAddA;
            self->sumY += sumAddB;
            adjA -= self->sumX << 8;
            adjB -= self->sumY << 8;
            if (self->log[self->newest].CheckEqualPos(*(POS *)&adjA, *(POS *)&adjB) != 0) {
                prevIndex = self->newest;
                self->newest = (u8)(self->newest + 1) % 128;
                self->log[self->newest].SetPos(a, b, kind, c, self->sumX, self->sumY);
                if (self->distance < (threshold << 12)) {
                    VecFx32 posA = {0, 0, 0};
                    posA.x = *(const s32 *)&a / 16 - (self->sumX << 4);
                    posA.y = *(const s32 *)&b / 16 - (self->sumY << 4);
                    VecFx32 posB = {0, 0, 0};
                    posB.x = *(s32 *)&self->log[prevIndex].pos1 / 16;
                    posB.y = *(s32 *)&self->log[prevIndex].pos2 / 16;
                    self->distance += VEC_Distance(&posA, &posB);
                }
                self->unk_02[0]++;
                if (self->unk_02[0] >= 0x80) {
                    if (self->newest == self->current) {
                        ++self->current;
                        self->current %= 128;
                        self->unk_02[1] = self->current;
                    }
                    self->unk_02[0] = 0x80;
                }
                self->sumY = 0;
                self->sumX = 0;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    } else {
        self->log[self->newest].SetPos(a, b, kind, c, sumAddA, sumAddB);
        self->unk_02[0]++;
    }
    return 1;
}

// SetLog(OBJ_WORK_ const*, unsigned short, long, short, short, short) (0x0209a2e0): takes the position from the object
extern "C" int Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a2e0(SinglePlayLogList *self, const Entity *obj, u16 kind, s32 c, s16 threshold, s16 sumAddA, s16 sumAddB);
int Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a2e0(SinglePlayLogList *self, const Entity *obj, u16 kind, s32 c, s16 threshold, s16 sumAddA, s16 sumAddB) {
    return Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a084(self, *(const POS *)&obj->x, *(const POS *)&obj->y, kind, c, threshold, sumAddA, sumAddB);
}

}
}
}

// Knife::Single::SinglePlay::SinglePlayLogList getters, 0x0209a31c to 0x0209a3c4 (SetLog ends at 0x0209a31c).

namespace Knife {
namespace Single {
namespace SinglePlay {

// SinglePlayLogList::GetCurrentLog() const (0x0a31c)
const SinglePlayLog *SinglePlayLogList::GetCurrentLog(void) const {
    return &log[current];
}

// SinglePlayLogList::GetCurrentLogPos() const (0x0a330)
POS SinglePlayLogList::GetCurrentLogPos(void) const {
    return GetPosToInsert(current);
}

// SinglePlayLogList::GetNextLogPos() const (0x0a358): the position after the current entry, or the current one
// when the list holds a single entry.
POS SinglePlayLogList::GetNextLogPos(void) const {
    u8 index = current;

    if (newest != current) {
        index = (current + 1) % 128;
    }
    return GetPosToInsert(index);
}

// SinglePlayLogList::GetPrevLogPos() const (0x0a39c)
POS SinglePlayLogList::GetPrevLogPos(void) const {
    return GetPosToInsert(unk_02[1]);
}

// SinglePlayLogList::GetPosToInsert(unsigned char) const (0x0a3c4): the position at index, moved by the average
// of the distance sums of the entries after it.
POS SinglePlayLogList::GetPosToInsert(u8 index) const {
    POS pos;
    u8 i;
    s32 sumA = this->sumX;
    s32 sumB = this->sumY;

    pos.x = *(s16 *)((u8 *)this + index * 0x18 + 0xa);
    pos.y = *(s16 *)((u8 *)this + index * 0x18 + 0xe);
    if (newest != index) {
        i = (index + 1) % 128;
        for (;;) {
            sumA += *(s32 *)((u8 *)this + i * 0x18 + 0x14);
            sumB += *(s32 *)((u8 *)this + i * 0x18 + 0x18);
            if (i == newest) {
                break;
            }
            i = (i + 1) % 128;
        }
    }
    pos.x += sumA / 256;
    pos.y += sumB / 256;
    return pos;
}

}
}
}
