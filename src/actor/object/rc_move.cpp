#include "engine/functions.h"
#include "global.h"
#include "actor/object/rc_yuka.h"
#include "engine/map_state.h"

// Radar mark of one player (rc_move, module rader). The table must be const and read as [i] and [i + 1] with an int
// index to match.

extern const s16 rc_targetPositions[]; // child target positions, pairs of (x, y)

// Places the mark at the screen edge or corner on the side where its player (child) is, hidden while the player is on
// screen or is the one being played.
void rc_move(Entity *e) {
    Entity *child;
    u8 *parentState;
    s32 value;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (e->type2 == *Knife_Single_SinglePlay_GetInstance()) {
            e->spriteSettings.draw = 0;
            return;
        }
    }
    child = e->child;
    parentState = (u8 *)&e->parent->linkedEntity;
    value = parentState[e->type2 + 8];
    if (value != 0xff) {
        if (value & 1) {
            int i = value & 0xe;
            e->x.HALF.HI = rc_targetPositions[i];
            e->y.HALF.HI = rc_targetPositions[i + 1];
        } else {
            switch (value) {
            case 0:
                e->x.HALF.HI = child->x.HALF.HI - mapState.scrollX;
                e->y.HALF.HI = 6;
                break;
            case 2:
                e->x.HALF.HI = 0xfa;
                e->y.HALF.HI = child->y.HALF.HI - mapState.scrollY;
                break;
            case 4:
                e->x.HALF.HI = child->x.HALF.HI - mapState.scrollX;
                e->y.HALF.HI = 0xba;
                break;
            case 6:
                e->x.HALF.HI = 6;
                e->y.HALF.HI = child->y.HALF.HI - mapState.scrollY;
                break;
            }
        }
        if (e->y.HALF.HI < 6) {
            e->y.HALF.HI = 6;
        }
        if (e->y.HALF.HI > 0xba) {
            e->y.HALF.HI = 0xba;
        }
        if (e->x.HALF.HI < 6) {
            e->x.HALF.HI = 6;
        }
        if (e->x.HALF.HI > 0xfa) {
            e->x.HALF.HI = 0xfa;
        }
        e->spriteSettings.draw = 2;
    } else {
        e->spriteSettings.draw = 0;
    }
    UpdateAnimationSingleFrame(e);
}
