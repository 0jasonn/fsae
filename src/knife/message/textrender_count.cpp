#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"

// Functions in this file (original names from the debug build):
//   TextRenderer::countTotalLines (0x020a5384)
//   TextRenderer::calcCurrentLineWidth (0x020a5410)

namespace Knife {
namespace Message {

// TextRenderer::countTotalLines() (0x020a5384): measures every token with the analyzer (measuring mode), counting the
// line breaks into lineCount
s32 TextRenderer::countTotalLines(void) {
    s32 tokenCount = getNumberOfTokens();
    s32 i;

    resetContext();
    lineCount = 0;
    lineWidth = 0;
    maxLineWidth = 0;
    countingLines = 1;
    measuringWidth = 0;
    for (i = 0; i < tokenCount; i++) {
        Token *token = getToken(i);
        token->analyze(this, 0);
    }
    lineCount = lineCount + 1;
    countingLines = 0;
    return 0;
}

// TextRenderer::calcCurrentLineWidth(int) (0x020a5410): measures the tokens from lineStart until a line break and keeps
// the widest line width in maxLineWidth
s32 TextRenderer::calcCurrentLineWidth(s32 lineStart) {
    s32 tokenCount = getNumberOfTokens();
    s32 i;

    lineWidth = posX;
    countingLines = 0;
    measuringWidth = 1;
    for (i = lineStart; i < tokenCount; i++) {
        Token *token = getToken(i);
        token->analyze(this, 0);
        if (measuringWidth == 0) {
            break;
        }
    }
    lineWidth = lineWidth - charSpacing;
    if (lineWidth < 0) {
        lineWidth = 0;
    }
    if (maxLineWidth < lineWidth) {
        maxLineWidth = lineWidth;
    }
    measuringWidth = 0;
    return 0;
}

}
}
