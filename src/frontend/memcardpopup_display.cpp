// AI-assisted GR8E69 reconstruction; see docs/research/save-popups.md.
#include "SaveGamePopups.h"

#ifdef DEBUG
#include <assert.h>
#endif

// Inferred label contract. The retail code retains the four text checks
// across the SetString calls. The original diagnostic is unknown.
static inline void AssertOptionLabel(bool valid) {
#ifdef DEBUG
    assert(valid);
#endif
}

void CMemoryCardPopup::Display(const unsigned short *text, const unsigned short *a,
                               const unsigned short *b, const unsigned short *c,
                               const unsigned short *d) {
    displayed = 1;
    SetString(message, text, true);
    selectable[0] = 0;
    selectable[1] = 0;
    selectable[2] = 0;
    selectable[3] = 0;

    AssertOptionLabel(!a || labels[0]);
    AssertOptionLabel(!b || labels[1]);
    AssertOptionLabel(!c || labels[2]);
    AssertOptionLabel(!d || labels[3]);

    if (labels[0])
        SetString(labels[0], a, false);
    if (labels[1])
        SetString(labels[1], b, false);
    if (labels[2])
        SetString(labels[2], c, false);
    if (labels[3])
        SetString(labels[3], d, false);

    selectable[0] = a != 0;
    selectable[1] = b != 0;
    selectable[2] = c != 0;
    selectable[3] = d != 0;
    if (!waitingForReply)
        HideSelections();
}
