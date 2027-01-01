#include "engine/functions.h"
#include "knife/message/setuprt.h"
#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
#include "global.h"
#include "knife/message/initrt.h"
#include "knife/message/pictogram.h"
#include "knife/placement_new.h"

using namespace Knife::Message;

// Text rendering of a scene: sets up and cleans up the message text renderer and its render targets from a
// TextRenderSceneInfo, redraws a target and tells the extended text ids apart.

// The scene set up by SetupTextRenderer, read by RedrawText, and the renderers
static const TextRenderSceneInfo *textRenderSceneInfo = NULL;
static s32 sceneTargetCount;
TextRenderer messageTextRenderer;
static PictogramRenderer pictogramRenderers[2]; // main and sub screen
static Language sceneLanguage;
static IExTextGetter *sceneExTextGetter;
static RenderTarget *sceneRenderTargets;

inline RenderTarget::~RenderTarget() {
    finalize();
}

// Resets the text renderer, sets up the pictogram renderers, screen buffers and text arguments from the scene info and
// creates one render target per entry, rendering its text. Returns 0 on failure.
s32 Knife::Message::SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter) {
    GXOamAttr *oam[2] = {(GXOamAttr *)0x07000000, (GXOamAttr *)0x07000400}; // main and sub screen
    s32 targetIndex;
    s32 bufferIndex;
    s32 argIndex;

    Knife_Message_CleanupTextRenderer();
    if (!messageTextRenderer.initialize(info->poolSize)) {
        return 0;
    }
    sceneExTextGetter = getter;
    pictogramRenderers[0].assignOam(oam[0] + info->pictMainFirst, info->pictMainCount);
    pictogramRenderers[0].setCharInfo(&info->pictMain);
    pictogramRenderers[0].clearAllPictogram();
    pictogramRenderers[1].assignOam(oam[1] + info->pictSubFirst, info->pictSubCount);
    pictogramRenderers[1].setCharInfo(&info->pictSub);
    pictogramRenderers[1].clearAllPictogram();
    messageTextRenderer.setMainPictogramRenderer(&pictogramRenderers[0]);
    messageTextRenderer.setSubPictogramRenderer(&pictogramRenderers[1]);
    for (bufferIndex = 0; bufferIndex < 4; bufferIndex++) {
        messageTextRenderer.setScreenBuffer(info->bgBuffers[bufferIndex], true, bufferIndex);
        messageTextRenderer.setScreenBuffer(info->objBuffers[bufferIndex], false, bufferIndex);
    }
    for (argIndex = 0; argIndex < 4; argIndex++) {
        messageTextRenderer.sceneArgs[argIndex] = info->rendererArgs[argIndex];
    }
    messageTextRenderer.charSpacing = info->charSpacing;
    messageTextRenderer.lineSpacing = info->lineSpacing;
    sceneTargetCount = info->targetCount;
    sceneRenderTargets = (RenderTarget *)GlobalAlloc(info->targetCount * sizeof(RenderTarget));
    if (sceneRenderTargets == NULL) {
        OS_Terminate();
        Knife_Message_CleanupTextRenderer();
        return 0;
    }
    for (targetIndex = 0; targetIndex < sceneTargetCount; targetIndex++) {
        RenderTarget *target = &sceneRenderTargets[targetIndex];
        if (target != NULL) {
            ::new (target) RenderTarget;
        }
        if (!i_InitRenderTarget(targetIndex, &sceneRenderTargets[targetIndex], info, language)) {
            Knife_Message_CleanupTextRenderer();
            return 0;
        }
    }
    textRenderSceneInfo = info;
    sceneLanguage = language;
    return 1;
}

// Finalizes and destroys every render target, frees the array, finalizes the message text renderer and clears the scene
// state.
void Knife_Message_CleanupTextRenderer(void) {
    if (sceneRenderTargets) {
        for (s32 i = 0; i < sceneTargetCount; i++) {
            sceneRenderTargets[i].finalize();
            sceneRenderTargets[i].~RenderTarget();
        }
        GlobalFree(sceneRenderTargets);
        sceneRenderTargets = 0;
    }
    sceneTargetCount = 0;
    messageTextRenderer.finalize();
    textRenderSceneInfo = 0;
    sceneLanguage = (Language)-1;
    sceneExTextGetter = 0;
}

// Knife_Message_RedrawText (0x020a2df4): stores up to four arguments in the renderer, then renders the message of
// target index, through the text object of the getter when the text is an extended one, otherwise by its text id
s32 Knife_Message_RedrawText(s32 index, const s32 *args) {
    Text text;
    u32 textId;
    s32 i;

    if (sceneRenderTargets == 0) {
        return 0;
    }
    if (args != 0) {
        for (i = 0; i < 4; i++) {
            messageTextRenderer.sceneArgs[i] = args[i];
        }
    }
    textId = textRenderSceneInfo->targets[index].textId;
    if (Knife_Message_i_IsExText(textId) && sceneExTextGetter != 0) {
        text.clear();
        if (!sceneExTextGetter->getText(&text, textId, sceneLanguage)) {
            return 0;
        }
        return messageTextRenderer.renderText(&sceneRenderTargets[index], &text);
    }
    return messageTextRenderer.renderText(&sceneRenderTargets[index], textId,
                                    sceneLanguage);
}

// RenderTarget::GetRenderTarget(int) (0x020a2efc): the entry of the pool, or NULL while the pool is empty
extern "C" void *Knife_Message_GetRenderTarget(s32 index);
void *Knife_Message_GetRenderTarget(s32 index) {
    RenderTarget *base = sceneRenderTargets;

    if (base == NULL) {
        return NULL;
    }
    return base + index;
}

// i_InitRenderTarget(int, RenderTarget*, TextRenderSceneInfo const*, Language) (0x020a2f1c): sets up render target
// number index of the scene (BG or OBJ variant by its kind, main or sub screen by kind < 10), then renders its text, a
// text from the extended text getter when the id is an extended one, otherwise by id. Returns 0 on failure.
s32 Knife::Message::i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language) {
    const RenderTargetDesc *desc = &info->targets[index];
    bool isMain = desc->kind < 10;
    const PaletteSetting *palette;
    Text text;

    if (desc->kind == 4 || desc->kind == 0xe) {
        GXOamAttr *oam = info->oamMain;
        palette = (const PaletteSetting *)info->objPaletteMain;
        if (!isMain) {
            oam = info->oamSub;
            palette = (const PaletteSetting *)info->objPaletteSub;
        }
        if (!target->initialize_forOBJ(desc->area, oam, isMain, desc->charOffset, desc->cellX, desc->cellY, desc->widthCells, desc->heightCells, desc->v28, desc->v2c, desc->v30 != 0, desc->paletteNo, palette)) {
            return 0;
        }
        s16 posY = desc->posY;
        s16 posX = desc->posX;
        target->textStartX = posX;
        target->textStartY = posY;
    } else {
        palette = (const PaletteSetting *)info->bgPaletteMain;
        if (!isMain) {
            palette = (const PaletteSetting *)info->bgPaletteSub;
        }
        if (!target->initialize_forBG(desc->area, isMain, desc->kind % 10, desc->charOffset, desc->cellX, desc->cellY, desc->widthCells, desc->heightCells, desc->paletteNo, palette)) {
            return 0;
        }
        s16 posY = desc->posY;
        s16 posX = desc->posX;
        target->textStartX = posX;
        target->textStartY = posY;
        target->setPictogramOffset(desc->v28, desc->v2c);
        target->setPictogramPriority(desc->v30);
    }
    if (Knife_Message_i_IsExText(desc->textId) && sceneExTextGetter != NULL) {
        text.clear();
        if (!sceneExTextGetter->getText(&text, desc->textId, language)) {
            return 0;
        }
        return messageTextRenderer.renderText(target, &text);
    }
    return messageTextRenderer.renderText(target, desc->textId, language);
}

// i_IsExText(unsigned long) (0x020a3134): true for the character codes 0x2328 to 0x270f
s32 Knife_Message_i_IsExText(u32 code) {
    if (code >= 0x2328 && code <= 0x270f) {
        return 1;
    }
    return 0;
}
