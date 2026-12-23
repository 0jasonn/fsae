#include "global.h"
#include "types.h"
#include "sdk/rtc/rtc.h"

// TwlSDK RTCResult codes.
#define RTC_RESULT_SUCCESS 0
#define RTC_RESULT_BUSY 1
#define RTC_RESULT_SEND_ERROR 3
#define RTC_RESULT_INVALID_COMMAND 4
#define RTC_RESULT_ILLEGAL_STATUS 5
#define RTC_RESULT_FATAL_ERROR 6

#define RTC_RAW_STATUS_P ((RtcRawStatus *)0x02fffdea)

// RtcCommonCallback() (0x0201a474): PXI receive callback of the RTC library. Unpacks the reply of the ARM7 into the
// caller's buffers, sends the second half of an alarm status write, and reports the result to the request's callback.
void RtcCommonCallback(u32 tag, u32 data, s32 err) {
    s32 result;
    u32 newStatus;
    u32 command;
    u32 reply;
    s32 *out;
    s32 *timeOut;
    RtcCallback callback;

    if (err != 0) {
        if (data_02129d50.stage != 0) {
            data_02129d50.stage = 0;
        }
        if (data_02129d50.busy != 0) {
            data_02129d50.busy = 0;
        }
        callback = data_02129d50.callback;
        if (callback != NULL) {
            data_02129d50.callback = NULL;
            callback(RTC_RESULT_FATAL_ERROR, data_02129d50.callbackArg);
        }
        return;
    }
    command = (u8)((data & 0x7f00) >> 8);
    reply = data & 0xff;
    if (command == 0x30) {
        if (data_02129d50.unk_20 != 0) {
            ((void (*)(void))data_02129d50.unk_20)();
        }
        return;
    }
    if (reply == 0) {
        result = RTC_RESULT_SUCCESS;
        switch (data_02129d50.command) {
        case 0:
            out = (s32 *)data_02129d50.timeBuffer;
            out[0] = RtcBCD2HEX(RTC_RAW_DATE.year);
            out[1] = RtcBCD2HEX(RTC_RAW_DATE.month);
            out[2] = RtcBCD2HEX(RTC_RAW_DATE.day);
            out[3] = RTC_GetDayOfWeek((RtcDate *)out);
            break;
        case 1:
            out = (s32 *)data_02129d50.timeBuffer;
            out[0] = RtcBCD2HEX(RTC_RAW_TIME.time.hour);
            out[1] = RtcBCD2HEX(RTC_RAW_TIME.time.minute);
            out[2] = RtcBCD2HEX(RTC_RAW_TIME.time.second);
            break;
        case 2:
            out = (s32 *)data_02129d50.timeBuffer;
            out[0] = RtcBCD2HEX((u8)*(u32 *)&RTC_RAW_DATE);
            out[1] = RtcBCD2HEX(RTC_RAW_DATE.month);
            out[2] = RtcBCD2HEX(RTC_RAW_DATE.day);
            out[3] = RTC_GetDayOfWeek((RtcDate *)out);
            timeOut = (s32 *)data_02129d50.unk_10;
            timeOut[0] = RtcBCD2HEX(RTC_RAW_TIME.time.hour);
            timeOut[1] = RtcBCD2HEX(RTC_RAW_TIME.time.minute);
            timeOut[2] = RtcBCD2HEX(RTC_RAW_TIME.time.second);
            break;
        case 6:
            out = (s32 *)data_02129d50.timeBuffer;
            if (RTC_RAW_STATUS_P->intrMode == 4) {
                out[0] = 1;
            } else {
                out[0] = result;
            }
            break;
        case 7:
            out = (s32 *)data_02129d50.timeBuffer;
            if (RTC_RAW_STATUS_P->flag6) {
                out[0] = 1;
            } else {
                out[0] = result;
            }
            break;
        case 8:
            out = (s32 *)data_02129d50.timeBuffer;
            out[0] = RTC_RAW_TIME.alarm.week;
            out[1] = RtcBCD2HEX(RTC_RAW_TIME.alarm.hour);
            out[2] = RtcBCD2HEX(RTC_RAW_TIME.alarm.minute);
            out[3] = result;
            if (RTC_RAW_TIME.alarm.weekEnable) {
                out[3] += 1;
            }
            if (RTC_RAW_TIME.alarm.hourEnable) {
                out[3] += 2;
            }
            if (RTC_RAW_TIME.alarm.minuteEnable) {
                out[3] += 4;
            }
            break;
        case 9:
            if (data_02129d50.stage == 0) {
                if (*(s32 *)data_02129d50.timeBuffer == 1) {
                    if (RTC_RAW_STATUS_P->intrMode == 4) {
                        break;
                    }
                    data_02129d50.stage++;
                    newStatus = *(u16 *)RTC_RAW_STATUS_P;
                    newStatus = (newStatus & ~0xf) | 4;
                    *(u16 *)RTC_RAW_STATUS_P = newStatus;
                    if (RTCi_WriteRawStatus2Async() == 0) {
                        data_02129d50.stage = 0;
                        result = RTC_RESULT_SEND_ERROR;
                    }
                } else {
                    if (RTC_RAW_STATUS_P->intrMode == 0) {
                        break;
                    }
                    data_02129d50.stage++;
                    newStatus = *(u16 *)RTC_RAW_STATUS_P;
                    newStatus = newStatus & ~0xf;
                    *(u16 *)RTC_RAW_STATUS_P = newStatus;
                    if (RTCi_WriteRawStatus2Async() == 0) {
                        data_02129d50.stage = 0;
                        result = RTC_RESULT_SEND_ERROR;
                    }
                }
            } else {
                data_02129d50.stage = 0;
            }
            break;
        case 10:
            if (data_02129d50.stage == 0) {
                if (*(s32 *)data_02129d50.timeBuffer == 1) {
                    if (RTC_RAW_STATUS_P->flag6) {
                        break;
                    }
                    data_02129d50.stage++;
                    newStatus = *(u16 *)RTC_RAW_STATUS_P;
                    newStatus = newStatus | 0x40;
                    *(u16 *)RTC_RAW_STATUS_P = newStatus;
                    if (RTCi_WriteRawStatus2Async() == 0) {
                        data_02129d50.stage = 0;
                        result = RTC_RESULT_SEND_ERROR;
                    }
                } else {
                    if (!RTC_RAW_STATUS_P->flag6) {
                        break;
                    }
                    data_02129d50.stage++;
                    newStatus = *(u16 *)RTC_RAW_STATUS_P;
                    newStatus = newStatus & ~0x40;
                    *(u16 *)RTC_RAW_STATUS_P = newStatus;
                    if (RTCi_WriteRawStatus2Async() == 0) {
                        data_02129d50.stage = 0;
                        result = RTC_RESULT_SEND_ERROR;
                    }
                }
            } else {
                data_02129d50.stage = 0;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            break;
        default:
            result = RTCEXi_CommonCallback();
            break;
        }
    } else {
        data_02129d50.stage = 0;
        switch (reply) {
        case 1:
            result = RTC_RESULT_INVALID_COMMAND;
            break;
        case 2:
            result = RTC_RESULT_ILLEGAL_STATUS;
            break;
        case 3:
            result = RTC_RESULT_BUSY;
            break;
        case 0:
        case 4:
        default:
            result = RTC_RESULT_FATAL_ERROR;
            break;
        }
    }
    if (data_02129d50.stage != 0) {
        return;
    }
    if (data_02129d50.busy != 0) {
        data_02129d50.busy = 0;
    }
    callback = data_02129d50.callback;
    if (callback != NULL) {
        data_02129d50.callback = NULL;
        callback(result, data_02129d50.callbackArg);
    }
}
