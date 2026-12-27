#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/knife_message.h"

// Empty handlers of TextRender (end of the message) and of TextLengthAnalyzer (the tags that do not count for the line
// widths). Their names come from the vtable slots; the original names are unknown.

// Empty: TextRender has nothing to do at the end of a message.
void Knife_Message_TextRender_onTerminate(void) {
}

// Empty: the ruby end tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadRubyEndTag(void) {
}

// Empty: the ruby begin tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadRubyBeginTag(void) {
}

// Empty: the colour tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadColorTag(void) {
}

// Empty: the size tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadSizeTag(void) {
}

// Empty: the right alignment tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadRightTag(void) {
}

// Empty: the centring tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadCenterTag(void) {
}

// Empty: the blank tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadBlankTag(void) {
}

// Empty: the button tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadButtonTag(void) {
}

// Empty: the picture tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadPictTag(void) {
}

// Empty: the sound tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadTextSETag(void) {
}

// Empty: the select tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadSelectTag(void) {
}

// Empty: the next page tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadNextTag(void) {
}

// Empty: the sync tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadSyncTag(void) {
}

// Empty: the auto advance tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadAutoTag(void) {
}

// Empty: the wait tag is ignored when line lengths are measured.
void Knife_Message_TextLengthAnalyzer_onReadWaitTag(void) {
}
