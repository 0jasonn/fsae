#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/texttoken.h"

// The tag tokens of the message text: what each passes to the analyzer, the text, length and end-of-line queries, and
// the destructors.

extern "C" void *Knife_Message_ColorTagToken_dtor_ColorTagToken(void *self);
// Deleting destructor of the colour tag token: frees it.
void *Knife_Message_ColorTagToken_dtor_ColorTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// ColorTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f448)
s32 ColorTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadColorTag(color);
    return 1;
}

// ColorTagToken::getText(Text*) const (0x0208f46c)
BOOL ColorTagToken::getText(Text *out) const {
    return 0;
}

// ColorTagToken::isEOL() const (0x0208f474)
BOOL ColorTagToken::isEOL(void) const {
    return 0;
}

// ColorTagToken::getLength() const (0x0208f47c)
s32 ColorTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_ColorTagToken_dtorSlot(void *self);
// Destructor of the colour tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_ColorTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_SizeTagToken_dtor_SizeTagToken(void *self);
// Deleting destructor of the size tag token: frees it.
void *Knife_Message_SizeTagToken_dtor_SizeTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// SizeTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f49c)
s32 SizeTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSizeTag(size);
    return 1;
}

// SizeTagToken::getText(Text*) const (0x0208f4c0)
BOOL SizeTagToken::getText(Text *out) const {
    return 0;
}

// SizeTagToken::isEOL() const (0x0208f4c8)
BOOL SizeTagToken::isEOL(void) const {
    return 0;
}

// SizeTagToken::getLength() const (0x0208f4d0)
s32 SizeTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_SizeTagToken_dtorSlot(void *self);
// Destructor of the size tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_SizeTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_RightTagToken_dtor_RightTagToken(void *self);
// Deleting destructor of the right alignment tag token: frees it.
void *Knife_Message_RightTagToken_dtor_RightTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// RightTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f4f0)
s32 RightTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadRightTag();
    return 1;
}

// RightTagToken::getText(Text*) const (0x0208f50c)
BOOL RightTagToken::getText(Text *out) const {
    return 0;
}

// RightTagToken::isEOL() const (0x0208f514)
BOOL RightTagToken::isEOL(void) const {
    return 0;
}

// RightTagToken::getLength() const (0x0208f51c)
s32 RightTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_RightTagToken_dtorSlot(void *self);
// Destructor of the right alignment tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_RightTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_CenterTagToken_dtor_CenterTagToken(void *self);
// Deleting destructor of the centring tag token: frees it.
void *Knife_Message_CenterTagToken_dtor_CenterTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// CenterTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f53c)
s32 CenterTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadCenterTag();
    return 1;
}

// CenterTagToken::getText(Text*) const (0x0208f558)
BOOL CenterTagToken::getText(Text *out) const {
    return 0;
}

// CenterTagToken::isEOL() const (0x0208f560)
BOOL CenterTagToken::isEOL(void) const {
    return 0;
}

// CenterTagToken::getLength() const (0x0208f568)
s32 CenterTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_CenterTagToken_dtorSlot(void *self);
// Destructor of the centring tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_CenterTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_BlankTagToken_dtor_BlankTagToken(void *self);
// Deleting destructor of the blank tag token: frees it.
void *Knife_Message_BlankTagToken_dtor_BlankTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// BlankTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f588)
s32 BlankTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadBlankTag(value);
    return 1;
}

// BlankTagToken::getText(Text*) const (0x0208f5ac)
BOOL BlankTagToken::getText(Text *out) const {
    return 0;
}

// BlankTagToken::isEOL() const (0x0208f5b4)
BOOL BlankTagToken::isEOL(void) const {
    return 0;
}

// BlankTagToken::getLength() const (0x0208f5bc)
s32 BlankTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_BlankTagToken_dtorSlot(void *self);
// Destructor of the blank tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_BlankTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_ButtonTagToken_dtor_ButtonTagToken(void *self);
// Deleting destructor of the button tag token: frees it.
void *Knife_Message_ButtonTagToken_dtor_ButtonTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// ButtonTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f5dc)
s32 ButtonTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadButtonTag(button);
    return 1;
}

// ButtonTagToken::getText(Text*) const (0x0208f600)
BOOL ButtonTagToken::getText(Text *out) const {
    return 0;
}

// ButtonTagToken::isEOL() const (0x0208f608)
BOOL ButtonTagToken::isEOL(void) const {
    return 0;
}

// ButtonTagToken::getLength() const (0x0208f610)
s32 ButtonTagToken::getLength(void) const {
    return 1;
}

}
}

extern "C" void Knife_Message_ButtonTagToken_dtorSlot(void *self);
// Destructor of the button tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_ButtonTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_PictTagToken_dtor_PictTagToken(void *self);
// Deleting destructor of the picture tag token: frees it.
void *Knife_Message_PictTagToken_dtor_PictTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// PictTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f630)
s32 PictTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadPictTag(pictogram);
    return 1;
}

// PictTagToken::getText(Text*) const (0x0208f654)
BOOL PictTagToken::getText(Text *out) const {
    return 0;
}

// PictTagToken::isEOL() const (0x0208f65c)
BOOL PictTagToken::isEOL(void) const {
    return 0;
}

// PictTagToken::getLength() const (0x0208f664)
s32 PictTagToken::getLength(void) const {
    return 1;
}

}
}

extern "C" void Knife_Message_PictTagToken_dtorSlot(void *self);
// Destructor of the picture tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_PictTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_TextSETagToken_dtor_TextSETagToken(void *self);
// Deleting destructor of the sound tag token: frees it.
void *Knife_Message_TextSETagToken_dtor_TextSETagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// TextSETagToken::analyze(ITokenAnalyzer*, int) const (0x0208f684)
s32 TextSETagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadTextSETag(voice);
    return 1;
}

// TextSETagToken::getText(Text*) const (0x0208f6a8)
BOOL TextSETagToken::getText(Text *out) const {
    return 0;
}

// TextSETagToken::isEOL() const (0x0208f6b0)
BOOL TextSETagToken::isEOL(void) const {
    return 0;
}

// TextSETagToken::getLength() const (0x0208f6b8)
s32 TextSETagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_TextSETagToken_dtorSlot(void *self);
// Destructor of the sound tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_TextSETagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_SelectTagToken_dtor_SelectTagToken(void *self);
// Deleting destructor of the select tag token: frees it.
void *Knife_Message_SelectTagToken_dtor_SelectTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// SelectTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f6d8)
s32 SelectTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSelectTag();
    return 1;
}

// SelectTagToken::getText(Text*) const (0x0208f6f4)
BOOL SelectTagToken::getText(Text *out) const {
    return 0;
}

// SelectTagToken::isEOL() const (0x0208f6fc)
BOOL SelectTagToken::isEOL(void) const {
    return 0;
}

// SelectTagToken::getLength() const (0x0208f704)
s32 SelectTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_SelectTagToken_dtorSlot(void *self);
// Destructor of the select tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_SelectTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_NextTagToken_dtor_NextTagToken(void *self);
// Deleting destructor of the next page tag token: frees it.
void *Knife_Message_NextTagToken_dtor_NextTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// NextTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f724)
s32 NextTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadNextTag(value);
    return 1;
}

// NextTagToken::getText(Text*) const (0x0208f748)
BOOL NextTagToken::getText(Text *out) const {
    return 0;
}

// NextTagToken::isEOL() const (0x0208f750)
BOOL NextTagToken::isEOL(void) const {
    return 0;
}

// NextTagToken::getLength() const (0x0208f758)
s32 NextTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_NextTagToken_dtorSlot(void *self);
// Destructor of the next page tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_NextTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_SyncTagToken_dtor_SyncTagToken(void *self);
// Deleting destructor of the sync tag token: frees it.
void *Knife_Message_SyncTagToken_dtor_SyncTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// SyncTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f778)
s32 SyncTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSyncTag();
    return 1;
}

// SyncTagToken::getText(Text*) const (0x0208f794)
BOOL SyncTagToken::getText(Text *out) const {
    return 0;
}

// SyncTagToken::isEOL() const (0x0208f79c)
BOOL SyncTagToken::isEOL(void) const {
    return 0;
}

// SyncTagToken::getLength() const (0x0208f7a4)
s32 SyncTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_SyncTagToken_dtorSlot(void *self);
// Destructor of the sync tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_SyncTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_AutoTagToken_dtor_AutoTagToken(void *self);
// Deleting destructor of the auto advance tag token: frees it.
void *Knife_Message_AutoTagToken_dtor_AutoTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// AutoTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f7c4)
s32 AutoTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadAutoTag(value);
    return 1;
}

// AutoTagToken::getText(Text*) const (0x0208f7e8)
BOOL AutoTagToken::getText(Text *out) const {
    return 0;
}

// AutoTagToken::isEOL() const (0x0208f7f0)
BOOL AutoTagToken::isEOL(void) const {
    return 0;
}

// AutoTagToken::getLength() const (0x0208f7f8)
s32 AutoTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_AutoTagToken_dtorSlot(void *self);
// Destructor of the auto advance tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_AutoTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_WaitTagToken_dtor_WaitTagToken(void *self);
// Deleting destructor of the wait tag token: frees it.
void *Knife_Message_WaitTagToken_dtor_WaitTagToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// WaitTagToken::analyze(ITokenAnalyzer*, int) const (0x0208f818)
s32 WaitTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadWaitTag(value);
    return 1;
}

// WaitTagToken::getText(Text*) const (0x0208f83c)
BOOL WaitTagToken::getText(Text *out) const {
    return 0;
}

// WaitTagToken::isEOL() const (0x0208f844)
BOOL WaitTagToken::isEOL(void) const {
    return 0;
}

// WaitTagToken::getLength() const (0x0208f84c)
s32 WaitTagToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_WaitTagToken_dtorSlot(void *self);
// Destructor of the wait tag token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_WaitTagToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_NewLineToken_dtor_NewLineToken(void *self);
// Deleting destructor of the new line token: frees it.
void *Knife_Message_NewLineToken_dtor_NewLineToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// NewLineToken::analyze(ITokenAnalyzer*, int) const (0x0208f86c)
s32 NewLineToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadNewLine();
    return 1;
}

// NewLineToken::getText(Text*) const (0x0208f888)
BOOL NewLineToken::getText(Text *out) const {
    return 0;
}

// NewLineToken::isEOL() const (0x0208f890)
BOOL NewLineToken::isEOL(void) const {
    return 1;
}

// NewLineToken::getLength() const (0x0208f898)
s32 NewLineToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_NewLineToken_dtorSlot(void *self);
// Destructor of the new line token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_NewLineToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_PlainTextToken_dtor_PlainTextToken(void *self);
// Deleting destructor of the plain text token: frees it.
void *Knife_Message_PlainTextToken_dtor_PlainTextToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// PlainTextToken::analyze(ITokenAnalyzer*, int) const (0x0208f8b8): steps the run past the characters before
// the index, then passes the rest of the run to the analyzer. An index outside the run gives FALSE.
s32 Knife::Message::PlainTextToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    Text run;
    s32 i;

    run.ces = text.ces;
    run.data = text.data;
    run.size = text.size;
    if (index < 0 || index >= count) {
        return 0;
    }
    for (i = 0; i < index; i++) {
        run.readFirstCharacterAndStep(NULL);
    }
    ((TokenAnalyzerSlots *)analyzer)->onReadPlainText(&run);
    return 1;
}

// PlainTextToken::getText(Text*) const (0x0208f948): copies the run out, always TRUE
BOOL Knife::Message::PlainTextToken::getText(Text *out) const {
    out->ces = text.ces;
    out->data = text.data;
    out->size = text.size;
    return 1;
}

// PlainTextToken::getLength() const (0x0208f968): the character count
s32 PlainTextToken::getLength(void) const {
    return count;
}

// PlainTextToken::isEOL() const (0x0208f970)
BOOL PlainTextToken::isEOL(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_PlainTextToken_dtorSlot(void *self);
// Destructor of the plain text token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_PlainTextToken_dtorSlot(void *self) {
}

extern "C" void *Knife_Message_TerminateToken_dtor_TerminateToken(void *self);
// Deleting destructor of the terminating token: frees it.
void *Knife_Message_TerminateToken_dtor_TerminateToken(void *self) {
    operator delete(self);
    return self;
}

namespace Knife {
namespace Message {

// TerminateToken::analyze(ITokenAnalyzer*, int) const (0x0208f990)
s32 TerminateToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadTerminate();
    return 1;
}

// TerminateToken::getText(Text*) const (0x0208f9ac)
BOOL TerminateToken::getText(Text *out) const {
    return 0;
}

// TerminateToken::isEOL() const (0x0208f9b4)
BOOL TerminateToken::isEOL(void) const {
    return 1;
}

// TerminateToken::getLength() const (0x0208f9bc)
s32 TerminateToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_TerminateToken_dtorSlot(void *self);
// Destructor of the terminating token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_TerminateToken_dtorSlot(void *self) {
}

