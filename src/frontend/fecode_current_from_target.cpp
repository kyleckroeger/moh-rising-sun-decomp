// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngElements.h"
#include "FEListIndex.h"

unsigned long FECodeListBox::CalculateCurrentFromTarget(unsigned long target, unsigned long total, unsigned long visible) {
    if (target >= total) target = total ? total - 1 : 0;
    unsigned long current = target;
    if (listFlags & 8) current = FEWrapIndex(current - (visible >> 1), total);
    return current;
}
