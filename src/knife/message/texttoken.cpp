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

// Passes the colour to onReadColorTag of the analyzer. Returns 1.
s32 ColorTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadColorTag(color);
    return 1;
}

// Returns FALSE: a colour tag holds no text.
BOOL ColorTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a colour tag does not end a line.
BOOL ColorTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a colour tag has no characters.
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

// Passes the size to onReadSizeTag of the analyzer. Returns 1.
s32 SizeTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSizeTag(size);
    return 1;
}

// Returns FALSE: a size tag holds no text.
BOOL SizeTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a size tag does not end a line.
BOOL SizeTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a size tag has no characters.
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

// Calls onReadRightTag of the analyzer. Returns 1.
s32 RightTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadRightTag();
    return 1;
}

// Returns FALSE: a right alignment tag holds no text.
BOOL RightTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a right alignment tag does not end a line.
BOOL RightTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a right alignment tag has no characters.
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

// Calls onReadCenterTag of the analyzer. Returns 1.
s32 CenterTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadCenterTag();
    return 1;
}

// Returns FALSE: a centring tag holds no text.
BOOL CenterTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a centring tag does not end a line.
BOOL CenterTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a centring tag has no characters.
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

// Passes the width of the blank to onReadBlankTag of the analyzer. Returns 1.
s32 BlankTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadBlankTag(value);
    return 1;
}

// Returns FALSE: a blank tag holds no text.
BOOL BlankTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a blank tag does not end a line.
BOOL BlankTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a blank tag has no characters.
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

// Passes the button to onReadButtonTag of the analyzer. Returns 1.
s32 ButtonTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadButtonTag(button);
    return 1;
}

// Returns FALSE: a button tag holds no text.
BOOL ButtonTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a button tag does not end a line.
BOOL ButtonTagToken::isEOL(void) const {
    return 0;
}

// Returns 1: a button tag counts as one character.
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

// Passes the pictogram to onReadPictTag of the analyzer. Returns 1.
s32 PictTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadPictTag(pictogram);
    return 1;
}

// Returns FALSE: a picture tag holds no text.
BOOL PictTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a picture tag does not end a line.
BOOL PictTagToken::isEOL(void) const {
    return 0;
}

// Returns 1: a picture tag counts as one character.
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

// Passes the voice to onReadTextSETag of the analyzer. Returns 1.
s32 TextSETagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadTextSETag(voice);
    return 1;
}

// Returns FALSE: a sound tag holds no text.
BOOL TextSETagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a sound tag does not end a line.
BOOL TextSETagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a sound tag has no characters.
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

// Calls onReadSelectTag of the analyzer. Returns 1.
s32 SelectTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSelectTag();
    return 1;
}

// Returns FALSE: a select tag holds no text.
BOOL SelectTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a select tag does not end a line.
BOOL SelectTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a select tag has no characters.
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

// Passes the value of the tag to onReadNextTag of the analyzer. Returns 1.
s32 NextTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadNextTag(value);
    return 1;
}

// Returns FALSE: a next page tag holds no text.
BOOL NextTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a next page tag does not end a line.
BOOL NextTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a next page tag has no characters.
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

// Calls onReadSyncTag of the analyzer. Returns 1.
s32 SyncTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadSyncTag();
    return 1;
}

// Returns FALSE: a sync tag holds no text.
BOOL SyncTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a sync tag does not end a line.
BOOL SyncTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a sync tag has no characters.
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

// Passes the value of the tag to onReadAutoTag of the analyzer. Returns 1.
s32 AutoTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadAutoTag(value);
    return 1;
}

// Returns FALSE: an auto advance tag holds no text.
BOOL AutoTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: an auto advance tag does not end a line.
BOOL AutoTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: an auto advance tag has no characters.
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

// Passes the number of frames to onReadWaitTag of the analyzer. Returns 1.
s32 WaitTagToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadWaitTag(value);
    return 1;
}

// Returns FALSE: a wait tag holds no text.
BOOL WaitTagToken::getText(Text *out) const {
    return 0;
}

// Returns FALSE: a wait tag does not end a line.
BOOL WaitTagToken::isEOL(void) const {
    return 0;
}

// Returns 0: a wait tag has no characters.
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

// Calls onReadNewLine of the analyzer. Returns 1.
s32 NewLineToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadNewLine();
    return 1;
}

// Returns FALSE: a new line holds no text.
BOOL NewLineToken::getText(Text *out) const {
    return 0;
}

// Returns TRUE: a new line ends the line.
BOOL NewLineToken::isEOL(void) const {
    return 1;
}

// Returns 0: a new line has no characters.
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

// Returns FALSE: a run of characters does not end a line.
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

// Calls onReadTerminate of the analyzer. Returns 1.
s32 TerminateToken::analyze(ITokenAnalyzer *analyzer, int index) const {
    ((TokenAnalyzerSlots *)analyzer)->onReadTerminate();
    return 1;
}

// Returns FALSE: the end of the text holds no text.
BOOL TerminateToken::getText(Text *out) const {
    return 0;
}

// Returns TRUE: the end of the text ends the last line.
BOOL TerminateToken::isEOL(void) const {
    return 1;
}

// Returns 0: the end of the text has no characters.
s32 TerminateToken::getLength(void) const {
    return 0;
}

}
}

extern "C" void Knife_Message_TerminateToken_dtorSlot(void *self);
// Destructor of the terminating token, which cleanupTokens calls: empty, the token pool is cleared as a whole.
void Knife_Message_TerminateToken_dtorSlot(void *self) {
}

