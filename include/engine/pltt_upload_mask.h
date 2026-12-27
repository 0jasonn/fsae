#ifndef ENGINE_PLTT_UPLOAD_MASK_H
#define ENGINE_PLTT_UPLOAD_MASK_H

#include "types.h"

// Rows of the plain palette that wait for their upload: one bit per 16 colours. Change_Buffer hands the mask on as
// plttUploadMainMask. SetCgColor/CgPalletSet set the row's bit, MultiRoomSet sets bit 21, FadeClear sets all bits (0xffffffff), FadeSet
// and the scene setups clear it.
extern u32 plttUploadMainPendingMask; // 0x02134914

#endif
