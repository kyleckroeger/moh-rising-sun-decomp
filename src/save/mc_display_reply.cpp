// AI-assisted GR8E69 reconstruction; see docs/research/save-flow.md.
#include "MemoryCardFlow.h"
void CMemoryCard::Display(const wchar_t *message, const wchar_t *a, const wchar_t *b, const wchar_t *c, const wchar_t *d) {
    CMemoryCardPopup::Instance()->Display(message, a, b, c, d);
}
void CMemoryCard::RequestReply() {
    if (g_bMinimalInteraction) ProcessReply(DefaultReply());
    else {
        CMemoryCardPopup::Instance()->RequestReply();
        g_bWaitingForReply = 1;
    }
}
