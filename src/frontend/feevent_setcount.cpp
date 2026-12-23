// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEEvent.h"
#include "FEngStrings.h"
#include "FEngMemory.h"
void FEEventList::SetCount(long newCount) {
    if (newCount == count) return;
    if (!newCount) {
        // The zero-count path uses scalar delete in the original.
        if (events) delete events;
        events = 0;
        count = 0;
        return;
    }
    FEEvent *replacement = new ("source/FEngine/FEEvent.cpp:161") FEEvent[newCount];
    if (newCount < count) {
        FECopyMemory(replacement, events, newCount * sizeof(FEEvent));
    } else {
        FECopyMemory(replacement, events, count * sizeof(FEEvent));
        FEClearMemory(replacement + count, (newCount - count) * sizeof(FEEvent));
    }
    if (events) delete[] events;
    events = replacement;
    count = newCount;
}
