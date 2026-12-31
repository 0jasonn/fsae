#include "sdk/wm/wm_datasharing.h"
#include "sdk/wm/wm_system.h"
#include "sdk/mi/mi_memory.h"

// WM_StepDataSharing (0x02020564): one step of the data sharing. Copies the next complete data set to recvBuf and
// queues the station's own data from sendBuf. Returns 0 when a data set was received, 5 when none was ready, 1 after a
// send error, 3 for a wrong state or 6 for a bad argument.
s32 WM_StepDataSharing(void *sharingBlock, void *sendBuf, void *recvBuf) {
    WmDataSharing *sharing = (WmDataSharing *)sharingBlock;
    u16 connected;
    BOOL received;
    BOOL sendNext;
    u16 aid;
    s32 status;
    s32 index;
    s32 ret;
    u32 state;
    s32 result;

    status = WMi_CheckStateEx(2, 9, 10);
    if (status != 0) {
        return status;
    }
    if (sharing == NULL) {
        return 6;
    }
    if (sendBuf == NULL) {
        return 6;
    }
    if (recvBuf == NULL) {
        return 6;
    }
    aid = WM_GetAID();
    if (aid == 0) {
        connected = WM_GetConnectedAIDs();
    }
    state = sharing->state;
    if (state == 5) {
        return 1;
    }
    if (state != 1 && state != 4) {
        return 3;
    }
    result = 5;
    if (aid == 0) {
        // Parent: sends the previous data set again after a dropped send, then hands out the next complete one.
        received = FALSE;
        sendNext = FALSE;
        if (state == 4) {
            sharing->state = 1;
            index = (sharing->writeIndex + 3) & 3;
            ret = WM_SetMPDataToPortEx((void *)WmDataSharingSetDataCallback, sharing, &sharing->dataSets[index],
                                       sharing->dataSetLength, sharing->aidBitmap & connected, sharing->port, 1);
            if (ret == 7) {
                sharing->sequence[index] = 0xffff;
                sharing->sendIndex = (sharing->sendIndex + 1) & 3;
            } else if (ret != 0 && ret != 2) {
                sharing->state = 5;
                return 1;
            }
        }
        if (sharing->readIndex != sharing->sendIndex) {
            sharing->dataSets[sharing->readIndex].receivedBitmap |= 1;
            MIi_CpuCopy16(&sharing->dataSets[sharing->readIndex], recvBuf, 0x200);
            index = sharing->readIndex;
            received = TRUE;
            sharing->unk_81a = sharing->sequence[index];
            sharing->readIndex = (index + 1) & 3;
            result = 0;
            if (sharing->doubleMode == 0 && connected != 0 &&
                sharing->dataSets[sharing->writeIndex].receivedBitmap == 1) {
                sendNext = TRUE;
            } else {
                sendNext = FALSE;
            }
        }
        WmDataSharingSendDataSet(sharing, 0);
        if (received) {
            WmDataSharingStoreData(sharing, 0, (u16 *)sendBuf);
            if (sharing->doubleMode == 0) {
                WmDataSharingSendDataSet(sharing, sendNext);
            }
        }
    } else {
        // Child: every data set received from the parent is answered with the station's own data.
        received = FALSE;
        if (state == 4) {
            received = TRUE;
            sharing->state = 1;
        } else if (sharing->readIndex != sharing->writeIndex) {
            index = sharing->readIndex;
            if ((sharing->dataSets[index].receivedBitmap & 1) == 0) {
                sharing->dataSets[index].receivedBitmap |= 1;
            } else {
                MIi_CpuCopy16(&sharing->dataSets[index], recvBuf, 0x200);
                received = TRUE;
                sharing->unk_81a = sharing->sequence[sharing->readIndex];
                sharing->readIndex = (sharing->readIndex + 1) & 3;
                result = 0;
            }
        }
        if (received) {
            index = sharing->sendIndex;
            MIi_CpuCopy16(sendBuf, &sharing->dataSets[index].data[14], sharing->dataLength);
            ret = WM_SetMPDataToPortEx((void *)WmDataSharingSetDataCallback, sharing,
                                       &sharing->dataSets[index].data[14], sharing->dataLength,
                                       sharing->aidBitmap, sharing->port, 1);
            sharing->sendIndex = (sharing->sendIndex + 1) & 3;
            if (ret != 2 && ret != 0) {
                sharing->state = 5;
                result = 1;
            }
        }
    }
    return result;
}
