#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/objcolor.h"
#include "engine/player.h"

// Object palette (colour) slots: InitObjColor, GetResTranslateID2, registOC, GetObjColor, PutObjColor.

// Translation of a resource id by the game state (one entry of objColorThemeIdTable per id; value[] for states 1..5)
typedef struct ResIDTranslate2 {
    s16 id;
    u16 value[5];
} ResIDTranslate2;

extern u8 set58_bodyState[];
extern u8 randomSetWorks[];
extern u8 data_02134ad4[];
extern u8 data_02134ae4[];

// Resource ids that the theme (gameState.themeNo 1 to 5) replaces, for the palettes GetObjColor loads
static const ResIDTranslate2 objColorThemeIdTable[] = {
    {0x8, {0x50, 0x5b, 0x8, 0x50, 0x8}},
    {0x9, {0x51, 0x5c, 0x9, 0x51, 0x9}},
    {0xa, {0x52, 0x5d, 0xa, 0x52, 0xa}},
    {0x61, {0x74, 0x75, 0x73, 0x74, 0x73}},
    {0xd, {0x49, 0x54, 0xd, 0x49, 0x54}},
    {0xb, {0x4a, 0x55, 0xb, 0x4a, 0x55}},
};

// InitObjColor (0x02027dc4): empties the records (refCount 0xff, id 0xff, count 0), then clears refCount and id of the
// records from data_02134ad4 to data_02134ae4.
void InitObjColor(void) {
    OC_CTRL_ *rec;

    rec = (OC_CTRL_ *)set58_bodyState;
    do {
        rec->refCount = 0xff;
        rec->id = 0xff;
        rec->count = 0;
        rec++;
    } while ((u8 *)rec < randomSetWorks);

    rec = (OC_CTRL_ *)data_02134ad4;
    do {
        rec->id = 0;
        rec->refCount = 0;
        rec++;
    } while ((u8 *)rec < data_02134ae4);
}

// GetResTranslateID2 (0x02027e1c): finds id in the table and returns its value for the current game state (byte 0x8e
// of gameState). Returns id itself when it is not in the table or the state is not 1..5.
u16 GetResTranslateID2(u16 id, const ResIDTranslate2 *table, s32 count) {
    const ResIDTranslate2 *entry;
    s32 i;
    u8 state;

    for (i = 0; i < count; i++) {
        entry = &table[i];
        if (id == entry->id) {
            state = gameState.themeNo;
            if (state == 1) {
                return entry->value[0];
            }
            if (state == 2) {
                return entry->value[1];
            }
            if (state == 3) {
                return entry->value[2];
            }
            if (state == 4) {
                return entry->value[3];
            }
            if (state == 5) {
                return entry->value[4];
            }
            return id;
        }
    }
    return id;
}

// registOC (0x02027e9c): takes count consecutive records starting at ctrl for the colour id. Each record gets refCount + 1,
// the id and the count it has left (count down to 1).
void registOC(OC_CTRL_ *ctrl, u8 id, u8 count) {
    u8 remaining;

    remaining = count;
    do {
        ctrl->refCount += 1;
        ctrl->id = id;
        ctrl->count = remaining;
        ctrl++;
        remaining -= 1;
    } while (remaining != 0);
}

// GetObjColor (0x02027ec4): returns the first palette slot for colour index. A slot that already holds the colour is
// reused (reference count up); otherwise the first run of free records long enough for the colour (count from the
// table entry) is taken, and the colour's palette rows are loaded into the slot (the resource id is translated by game
// state; id 0x74 always goes to slot 0xc). Returns 0 when there is no room.
u32 GetObjColor(u8 index) {
    u8 count;
    u8 length;
    OC_CTRL_ *rec;
    u16 resId;
    u16 *palette;
    u32 row;
    u32 info;
    u8 slot = 0;
    rec = (OC_CTRL_ *)set58_bodyState;
    do {
        if (rec->id == index) {
            registOC(rec, index, rec->count);
            return slot;
        }
        slot++;
        rec++;
    } while ((u8 *)rec < randomSetWorks);
    info = objColorInfoTable[index];
    count = (info >> 24) & 0xf;
    row = ((info >> 28) & 0xf);
    slot = 0;
    rec = (OC_CTRL_ *)set58_bodyState;
    do {
        if (rec->refCount == 0) {
            for (length = 0; length < count; length++) {
                if (rec[length].refCount != 0) {
                    break;
                }
            }
            if (length == count) {
                registOC(rec, index, count);
                resId = GetResTranslateID2(info & 0xffffff, objColorThemeIdTable, 6);
                palette = (u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), resId);
                if (resId == 0x74) {
                    slot = 0xc;
                }
                CgPalletSet(palette + row * 16, slot + 0x10, count);
                return slot;
            }
        }
        slot++;
        rec++;
    } while ((u8 *)rec < randomSetWorks);
    return 0;
}

// PutObjColor (0x02027fe8): releases one reference to each record holding the colour id a.
void PutObjColor(u8 a) {
    OC_CTRL_ *rec;

    rec = (OC_CTRL_ *)set58_bodyState;
    do {
        if (rec->id == a) {
            if (rec->refCount != 0) {
                rec->refCount -= 1;
            }
        }
        rec++;
    } while ((u8 *)rec < randomSetWorks);
}
