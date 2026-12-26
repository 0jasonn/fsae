#include "engine/functions.h"
#include "engine/irq.h"
#include "engine/player.h"
#include "actor/object/coin.h"
#include "global.h"

// Coin actor (module coin). Address -> name:
//   0x02058890 coin (original name)
//   0x020588ac coin_init (original name)
//   0x02058948 kirakira_set (original name)
//   0x020589b0 coin_move (original name)
//   0x02058a64 coin_wait (original name)

void coin(Entity *e) {
    coin_actions[e->action](e);
}

// coin_init (0x020588ac): sets up the coin's sprite, speed and position (above the screen over its player).
extern "C" void coin_init(Entity *e) {
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->action++;
    e->spriteSettings.drawList = 0;
    e->spriteIndex = 0x93;
    e->drawFlags.sortPriority = 2;
    e->direction = 0x10;
    e->speed = 0x40;
    e->tileLo = 0x80;
    e->spriteSettings.tileHi = 1;
    e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
    e->y.HALF.HI = -0x10;
    InitAnimationForceUpdate(e, 0);
    SoundReq(0x215);
}

void kirakira_set(Entity *e) {
    Entity *child;
    if ((frameState.frameCount & 7) != 0) {
        return;
    }
    child = GetSetWork(0xd, 0xa, 0);
    if (child == NULL) {
        return;
    }
    child->x.HALF.HI = e->x.HALF.HI + (Random() & 7) - 3;
    child->y.HALF.HI = e->y.HALF.HI + (Random() & 7) - 3;
}

void coin_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->y.HALF.HI > 0x34) {
        e->action++;
        InitAnimationForceUpdate(e, 1);
        playerWork[e->type2].state = 4;
        playerWork[e->type2].stateTimer = 0xff;
        SoundReq(0x216);
        SoundReq(0x216 - 0x73);
    }
    kirakira_set(e);
    e->spriteSettings.palette = ((frameState.frameCount & 2) == 0) ? 0 : 3;
}

void coin_wait(Entity *e) {
    kirakira_set(e);
    e->spriteSettings.palette = ((frameState.frameCount & 2) == 0) ? 0 : 3;
}
