#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/knife_message.h"

// The empty handlers that follow selectionDialog (0x020a237c to 0x020a23bc): TextRender::onTerminate and the tag
// handlers of TextLengthAnalyzer that do nothing. The debug build has no names for them.

void Knife_Message_TextRender_onTerminate(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadRubyEndTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadRubyBeginTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadColorTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadSizeTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadRightTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadCenterTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadBlankTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadButtonTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadPictTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadTextSETag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadSelectTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadNextTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadSyncTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadAutoTag(void) {
}

void Knife_Message_TextLengthAnalyzer_onReadWaitTag(void) {
}
