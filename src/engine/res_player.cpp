#include "engine/functions.h"
#include "global.h"
#include "engine/obj_entry_api.h"
#include "engine/res_chunk_c_api.h"
#include "engine/res_cursor_api.h"
#include "engine/res_player_api.h"

// ResDraw_SetTranslation (provisional name): stores the translation and its flag when the transformation is valid.
void ResDraw_SetTranslation(ResDraw *draw, s32 x, s32 y) {
    if (draw->type == 1) {
        u16 flags = draw->flags;

        draw->transX = x;
        draw->transY = y;
        draw->flags = flags | 8;
    }
}

// ResDraw_SetRotation (provisional name): stores the rotation and its flag when the transformation is valid.
void ResDraw_SetRotation(ResDraw *draw, u32 rotZ) {
    if (draw->type == 1) {
        u16 flags = draw->flags;

        draw->rotZ = rotZ;
        draw->flags = flags | 4;
    }
}

// ResDraw_SetScale (provisional name): stores the scale and its flag when the transformation is valid.
void ResDraw_SetScale(ResDraw *draw, u32 scaleX, u32 scaleY) {
    if (draw->type == 1) {
        u16 flags = draw->flags;

        draw->scaleX = scaleX;
        draw->scaleY = scaleY;
        draw->flags = flags | 2;
    }
}

// ResDraw_SetModeAndReset (provisional name): stores the type and resets the transformation.
void ResDraw_SetModeAndReset(ResDraw *draw, u32 type) {
    draw->type = type;
    ResDraw_Reset(draw);
}

// ResDraw_Reset (provisional name): clears the 0x18 bytes from the scale on and sets the scale to 1.0.
void ResDraw_Reset(ResDraw *draw) {
    MIi_CpuClear16(0, &draw->scaleX, 0x18);
    draw->scaleX = 0x1000;
    draw->scaleY = 0x1000;
}

// CellAnimation_Update (provisional name): takes the cell and the transformation of the current frame, and hands the character
// data of the cell to the transfer entry when the bank has such data.
void CellAnimation_Update(NNSG2dCellAnimation *player) {
    ResAnimContentSRT *content;
    NNSG2dCellDataBank *bank;
    u8 type;
    ResDraw *draw;
    NNSG2dCellVramTransferData *transfer;
    NNSG2dVramTransferData *transferData;
    u32 hasTransfer;
    u32 hasState;

    if (player->cursor.active->duration == 0) {
        return;
    }
    content = (ResAnimContentSRT *)ResCursor_GetContent(&player->cursor);
    bank = player->cellBank;
    player->cell = NNS_G2dGetCellDataByIdx(bank, content->cellIndex);
    type = (u8)player->cursor.sequence->animType;
    draw = &player->draw;
    ResDraw_SetModeAndReset(draw, 1);
    if (type != 0) {
        if (type == 2) {
            ResDraw_SetTranslation(draw, ((ResAnimContentT *)content)->transX, ((ResAnimContentT *)content)->transY);
        } else {
            ResDraw_SetScale(draw, content->scaleX, content->scaleY);
            ResDraw_SetRotation(draw, content->rotZ);
            ResDraw_SetTranslation(draw, content->transX, content->transY);
        }
    }
    transferData = bank->vramTransfer;
    hasTransfer = (transferData != NULL);
    if (hasTransfer == 0) {
        return;
    }
    hasState = (player->transferState != -1);
    if (hasState == 0) {
        return;
    }
    transfer = &transferData->cellTransferData[content->cellIndex];
    ObjEntry_Setup(*(u32 *)&player->transferState, transfer->srcDataOffset, transfer->szByte);
}

// NNS_G2dInitCellAnimation (provisional name): starts the sequence with the cells of cellBank, without a transfer entry.
void NNS_G2dInitCellAnimation(NNSG2dCellAnimation *player, ResAnimSequence *sequence, NNSG2dCellDataBank *cellBank) {
    player->cellBank = cellBank;
    player->transferState = -1;
    ResDraw_SetModeAndReset(&player->draw, 1);
    ResCursor_Init(&player->cursor);
    NNS_G2dSetCellAnimationSequence(player, sequence);
}

// NNS_G2dSetCellAnimationSequence (provisional name): ResCursor_SetTableAndInit on the cursor, then CellAnimation_Update.
void NNS_G2dSetCellAnimationSequence(NNSG2dCellAnimation *player, ResAnimSequence *sequence) {
    ResCursor_SetTableAndInit(&player->cursor, sequence);
    CellAnimation_Update(player);
}

// NNS_G2dTickCellAnimation (provisional name): when ResCursor_Tick changes the frame, CellAnimation_Update.
void NNS_G2dTickCellAnimation(NNSG2dCellAnimation *player, s32 frames) {
    if (ResCursor_Tick(&player->cursor, frames) != 0) {
        CellAnimation_Update(player);
    }
}

// NNS_G2dSetCellAnimationCurrentFrame (provisional name): when ResCursor_SeekAndReset to index succeeds, CellAnimation_Update.
void NNS_G2dSetCellAnimationCurrentFrame(NNSG2dCellAnimation *player, s32 index) {
    if (ResCursor_SeekAndReset(&player->cursor, index) != 0) {
        CellAnimation_Update(player);
    }
}
