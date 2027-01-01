#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x0d (stageNo 2, room 0): its random events.

// Sets up the events of one list of each of four pairs, picked at random (MultiEventSet).
void frame0d_native_init(u8 param) {
    if (Random() & 1) {
        MultiEventSet(eventList_e32a, 0, 0, param);
    } else {
        MultiEventSet(eventList_e334, 0, 0, param);
    }
    if (Random() & 1) {
        MultiEventSet(eventList_e2f8, 0, 0, param);
    } else {
        MultiEventSet(eventList_e302, 0, 0, param);
    }
    if (Random() & 1) {
        MultiEventSet(eventList_e320, 0, 0, param);
    } else {
        MultiEventSet(eventList_e33e, 0, 0, param);
    }
    if (Random() & 1) {
        MultiEventSet(eventList_e316, 0, 0, param);
    } else {
        MultiEventSet(eventList_e30c, 0, 0, param);
    }
}
