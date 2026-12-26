#include "engine/functions.h"
#include "actor/object/plate.h"
#include "global.h"

// Plate actor (module plate). Address -> name:
//   0x02058684 plate_move (original name)

void plate_move(Entity *e) {
    plate_posY_set(e);
    if (taskSubStep == 1) {
        if (VPLATE(e)->count < VPLATE(e)->limit) {
            VPLATE(e)->count++;
        }
    } else if (taskSubStep >= 2) {
        VPLATE(e)->count = VPLATE(e)->limit;
    }
    if (effectState.removeFlag != 0) {
        PutObjWork(e);
    }
}
