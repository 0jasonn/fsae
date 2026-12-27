#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/getarea_api.h"

// plmove (0x0206cc9c): the actor moves with the player-hit test against each of the four players. Vars hold the
// base point (0x78, 0x7a) and the half-range (0x7c, 0x7e) of the actor.
typedef struct Vars_PlMove {
    u8 unk_00[0x78];
    s16 baseX;
    s16 baseY;
    u16 rangeX;
    u16 rangeY;
} Vars_PlMove;

// Pushes each player on e's layer and inside its rectangle (rangeX by rangeY; it extends left for type 1 and up for
// type 2) with e->speed in e->direction.
void plmove(Entity *e) {
    Vars_PlMove *vars;
    s32 x;
    s32 y;

    getarea(e);
    vars = VARS(Vars_PlMove, e);
    switch (e->type) {
    case 0:
    case 3:
        x = vars->baseX;
        y = vars->baseY;
        break;
    case 1:
        x = (s16)((u16)vars->baseX - vars->rangeX);
        y = vars->baseY;
        break;
    case 2:
        x = vars->baseX;
        y = (s16)((u16)vars->baseY - vars->rangeY);
        break;
    }
    if (PlCanRidePlatform(playerWork[0].entity) != 0) {
        if ((playerWork[0].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[0].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[0].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[0].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[1].entity) != 0) {
        if ((playerWork[1].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[1].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[1].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[1].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[2].entity) != 0) {
        if ((playerWork[2].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[2].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[2].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[2].entity, e->speed, e->direction);
                }
            }
        }
    }
    if (PlCanRidePlatform(playerWork[3].entity) != 0) {
        if ((playerWork[3].entity->layer & e->layer) >> 14 != 0) {
            if (vars->rangeX >= (u16)(playerWork[3].entity->x.HALF.HI - x)) {
                if (vars->rangeY >= (u16)(playerWork[3].entity->y.HALF.HI - y)) {
                    LinearMoveDirection(playerWork[3].entity, e->speed, e->direction);
                }
            }
        }
    }
}
