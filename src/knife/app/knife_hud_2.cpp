#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_hud.h"

// Functions in this file (name guessed, the debug build has none):
//   HudManager::setEquipItem (0x0209e788)

namespace Knife {
namespace Hud {

// HudManager::setEquipItem (0x0209e788): the equipment item shown for a player, 0xff for none
void HudManager::setEquipItem(int player, int item) {
    equipItems[player] = item;
}

}
}
