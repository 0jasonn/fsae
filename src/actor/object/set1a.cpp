#include "engine/functions.h"
#include "actor/object/set1a.h"
#include "global.h"

// Set object 0x1a (empty states), the dispatcher of the switch sequences (set object 0x1b) and their flag tests (module
// set1a).

// Runs the handler of the current action.
void Set1a(Entity *e) {
    set1a_actions[e->action](e);
}

// Empty state 0. (Provisional name.)
void set1a_noop0(Entity *e) {
}

// Empty state 1. (Provisional name.)
void set1a_noop1(Entity *e) {
}

// Empty state 2. (Provisional name.)
void set1a_noop2(Entity *e) {
}

// Set object 0x1b: runs the switch sequence of e->type (parasw_00 to parasw_02). (Provisional name.)
void set1a_typeDispatch(Entity *e) {
    set1a_typeActions[e->type](e);
}

// Returns 1 when all count bits of mask from bit start are set, else 0.
int check_flag(unsigned long mask, unsigned char start, unsigned char count) {
    int result = 1;
    int end = start + count;
    unsigned char i = start;
    if (i < end) {
        do {
            if ((mask & (1 << i)) == 0) {
                result = 0;
            }
            i++;
        } while (i < end);
    }
    return result;
}

// Returns 1 when any of the count bits of mask from bit start is set, else 0.
int check_next(unsigned long mask, unsigned char start, unsigned char count) {
    int end = start + count;
    unsigned char i;
    for (i = start; i < end; i++) {
        if (mask & (1 << i)) {
            return 1;
        }
    }
    return 0;
}
