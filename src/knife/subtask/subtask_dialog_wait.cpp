#include "engine/functions.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/subtask/subtask_dialog.h"

#include "engine/multisio_save.h"
#include "knife/comm/wireless_manager.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui.h"

// subtask_dialogWaitSend (0x020abf5c): status 0 starts the request and waits until the status reaches 2; status 2
// sends the entry (0x34 bytes at +8); anything else returns 0
BOOL subtask_dialogWaitSend(void *view) {
    void *obj;
    s32 status;
    u8 index;

    obj = Knife_Comm_WirelessManager_getInstance();
    KnifeApp_getInstance();
    status = ((Knife::Comm::WirelessManager *)(obj))->getState();
    if (status == 0) {
        Knife_Comm_WirelessManager_turnOn(obj, 0);
        while (status != 2) {
            OS_WaitVBlankIntr();
            Knife_Comm_WirelessManager_update(obj);
            status = ((Knife::Comm::WirelessManager *)(obj))->getState();
        }
    }
    if (status == 2) {
        index = fileSelCtrl.selectedSlot;
        if (((Knife::Comm::WirelessManager *)(obj))->startParent(4, 0x34, saveSlots[index].str08, 0xe) != 0) {
            return 1;
        }
        SoundReq(0x40);
        return 0;
    }
    return 0;
}
