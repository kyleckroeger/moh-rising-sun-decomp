// FEEvent.cpp and FEButtonMap.cpp: small resizable arrays.
// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngStandard.h"
#include "FEEvent.h"
#include "FEngMemory.h"

extern "C" void *DWI_alloc(const char *, int, int);

// Stand-ins for two functions the original linker dropped: the pool holds these two labels before SetCount's.
// FEEvent.cpp's other allocations are of event arrays, so these are too; the rest is unknown.
void *RemovedFunction1(unsigned long count) { return new ("source/FEngine/FEEvent.cpp:36") FEEvent[count]; }
void *RemovedFunction2(unsigned long count) { return new ("source/FEngine/FEEvent.cpp:122") FEEvent[count]; }

void FEEventList::operator=(FEEventList &other) {
    SetCount(other.count);
    { void *to = events; void *from = other.events; memcpy(to, from, count * sizeof(FEEvent)); }
}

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
