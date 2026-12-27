#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttoken.h"

// Knife::Message::RubyEndTagToken and RubyBeginTagToken, 0x0208f394 to 0x0208f434. Each has the deleting dtor (slot 1,
// frees the block), dtorSlot (slot 0, empty), getLength, isEOL and getText (constants), and analyze (slot 5), which calls the
// analyzer's slot 16 (end) or slot 15 with the ruby text (begin).

// RubyEndTagToken::~RubyEndTagToken, deleting dtor (0x0208f394): frees the token
extern "C" void *Knife_Message_RubyEndTagToken_dtor_RubyEndTagToken(void *self);
void *Knife_Message_RubyEndTagToken_dtor_RubyEndTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// RubyEndTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f3a8): calls analyzer slot 16, returns TRUE
s32 RubyEndTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    analyzer->slot16();
    return 1;
}

// RubyEndTagToken::getText(Text*) const (0x0208f3c4)
BOOL RubyEndTagToken::getText(Text *out) const {
    return 0;
}

// RubyEndTagToken::isEOL() const (0x0208f3cc)
BOOL RubyEndTagToken::isEOL(void) const {
    return 0;
}

// RubyEndTagToken::getLength() const (0x0208f3d4)
s32 RubyEndTagToken::getLength(void) const {
    return 0;
}

// RubyEndTagToken::dtorSlot (0x0208f3dc): nothing to release
void RubyEndTagToken::dtorSlot(void) {
}

}
}

// RubyBeginTagToken::~RubyBeginTagToken, deleting dtor (0x0208f3e0): frees the token
extern "C" void *Knife_Message_RubyBeginTagToken_dtor_RubyBeginTagToken(void *self);
void *Knife_Message_RubyBeginTagToken_dtor_RubyBeginTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// RubyBeginTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f3f4): passes the ruby text to analyzer slot 15
s32 RubyBeginTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    analyzer->slot15(&text);
    return 1;
}

// RubyBeginTagToken::getText(Text*) const (0x0208f418)
BOOL RubyBeginTagToken::getText(Text *out) const {
    return 0;
}

// RubyBeginTagToken::isEOL() const (0x0208f420)
BOOL RubyBeginTagToken::isEOL(void) const {
    return 0;
}

// RubyBeginTagToken::getLength() const (0x0208f428)
s32 RubyBeginTagToken::getLength(void) const {
    return 0;
}

// RubyBeginTagToken::dtorSlot (0x0208f430)
void RubyBeginTagToken::dtorSlot(void) {
}

}
}
