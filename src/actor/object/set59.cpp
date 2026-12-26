#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set58.h"
#include "engine/entity.h"
#include "game/rank_api.h"

// Set59 actor (module set59). Address -> name:
//   0x0207432c Set59 (original name; dispatches on e->action)
//   0x02074348 set59_init (original name)
//   0x020743f0 set59_move (original name)

extern const EntityFunc set59_actions[]; // set59_actions, indexed by e->action
extern const u16 set59_colorTable[];     // set59_colorTable, indexed by rank

void Set59(Entity *e) {
    set59_actions[e->action](e);
}

void set59_init(Entity *e) {
    s32 rank;

    e->spriteSettings.draw = 1;
    e->action = 1;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    rank = RankCheck();
    if (rank == 3) {
        rank = (u8)(rank + gameState.stageNo);
    }
    e->spriteSettings.basePalette = GetObjColor((u8)set59_colorTable[rank]);
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    InitAnimationForceUpdate(e, gameState.stageNo);
}

void set59_move(Entity *e) {
    em12_typeMasks[0] |= 0x80;
    if (em12_typeMasks[0] & 0x100) {
        PutObjWork(e);
    }
}
