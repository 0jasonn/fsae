#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "types.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"
#include "game/player.h"
#include "actor/object/beam.h"

// Beam (module beam). Original names from the debug build: beam_move.

// Beam move: counts the lifetime down, moves, and removes the beam when it hits a wall, a target or the time runs out.
void beam_move(Entity *e) {
    s32 lifetimeBefore;
    BG_BUFF_ *bg;
    s32 cell;
    u16 flags;
    u16 index;
    u16 value;

    lifetimeBefore = VARS(BeamVars, e)->lifetime;
    VARS(BeamVars, e)->lifetime = lifetimeBefore - 1;
    if (lifetimeBefore != 0) {
        UpdateAnimationSingleFrame(e);
        MoveDir(e);
        e->timer++;
        if (e->type2 == 0) {
            func_02086168(e);
        }
        PlWeaponFireCheck(e);

        bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
        cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
        flags = bg->screen[cell];
        index = (u16)(flags & 0x7ff);
        value = bg->cellMap[index];
        if (func_020899bc(value, data_021180a8) == 0) {
            if (GetActTileAtEntity(e) != 0x47) {
                if (func_02085890(e, data_0211857c, e->x.HALF.HI, e->y.HALF.HI) != 0) {
                    RemoveCheckSlot(e);
                    EffectSet(e, 0x19, 0);
                    PutObjWork(e);
                }
            }
        }
        if (e->contactFlags != 0) {
            RemoveCheckSlot(e);
            EffectSet(e, 0x19, 0);
            PutObjWork(e);
        }
        if (func_02089e28(e, 0xc) != 0) {
            RemoveCheckSlot(e);
            PutObjWork(e);
        }
    } else {
        RemoveCheckSlot(e);
        PutObjWork(e);
    }
}
