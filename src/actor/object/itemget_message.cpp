#include "engine/functions.h"
#include "actor/object/itemget_message.h"
#include "engine/local_player_index.h"
#include "engine/player.h"

extern const u16 itemget_messageIds[];
// itemget_message, 0x02065e14. Requests the item message of the player's current item once per item: in a wireless game
// only on the machine of the player in question, and only when the item's bit is not yet set in the shown flags.
void itemget_message(Entity *e) {
    PlayerData *player = &playerWork[e->type];
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        if (localPlayerIndex != e->type) {
            return;
        }
    }
    if (itemget_shownMessageBits & (1 << player->heldItem)) {
        return;
    }
    itemget_shownMessageBits |= 1 << player->heldItem;
    MessageRequest(itemget_messageIds[player->heldItem]);
}
