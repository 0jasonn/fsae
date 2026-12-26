#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// magneInit (0x02049cdc): attaches a magnet shadow to the player's weapon slot and copies the owner's sprite flags.
void magneInit(Entity *e) {
    Entity *player = playerWork[e->type].entity;
    playerWork[e->type].weapon = e;
    e->spriteSettings.draw = 1;
    e->action++;
    e->spriteSettings.palette = 4;
    e->spriteIndex = 0x14;
    e->timer = 8;
    e->animationState = player->animationState & 0xe;
    e->spriteSettings.drawList = player->spriteSettings.drawList;
    e->spriteSettings.oamPriority = player->spriteSettings.oamPriority;
    e->tileLo = player->tileLo;
    e->spriteSettings.tileHi = player->spriteSettings.tileHi;
    CopyPosition(e, player);
    magneMove(e);
}
