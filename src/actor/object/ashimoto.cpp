#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "game/pl_start_pos.h"

// Ashimoto check (ashimoto = footing): moves a player off the cell an object takes up, back to a cell walked on before.

// Cell codes of a player: u16 entries at 0x40, 0x44, ... 0x80 (every other halfword of the player record).
#define CELL_AT(player, k) (*(u16 *)((u8 *)(player) + (k) * 2 + 0x40))

// Moves every player standing on the cell of e (same layer) to the first cell of their cellHistory whose attribute is
// not 0xf; if the 16th is still 0xf, to the start position.
void AshimotoCheck(Entity *e) {
    u16 cell;
    PlayerData *player;
    BG_BUFF_ *bg;
    int i;
    int k;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    for (i = 0; i < gameState.playerCount; i++) {
        player = &playerWork[i];
        if (player->entity == NULL) {
            continue;
        }
        if ((player->entity->x.HALF.HI >> 4) != (e->x.HALF.HI >> 4)) {
            continue;
        }
        if ((player->entity->y.HALF.HI >> 4) != (e->y.HALF.HI >> 4)) {
            continue;
        }
        if ((player->entity->layer >> 14) != (e->layer >> 14)) {
            continue;
        }
        for (k = 0; k <= 0x20; k += 2) {
            cell = CELL_AT(player, k);
            if (cell == 0xffff) {
                continue;
            }
            if (bg->attr[cell] != 0xf) {
                player->entity->x.HALF.HI = (((u32)cell << 26) >> 22) + 8;
                player->entity->y.HALF.HI = ((CELL_AT(player, k) & 0xfc0) >> 2) + 6;
                break;
            }
            if (k == 0x1e) {
                PlStartPosSet(player->entity);
            }
        }
    }
}
