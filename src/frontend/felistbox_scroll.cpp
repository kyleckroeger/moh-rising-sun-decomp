// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEListBox.h"
#include "FEngInterpolation.h"
#include <math.h>

// Inferred inline helpers.
static inline void Assign(FEVector2 &out, const FEVector2 &in) { out.x = in.x; out.y = in.y; }
static inline FEVector2 Subtract(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x - b.x, a.y - b.y); }
static inline float Length(const FEVector2 &v) { return sqrtf(v.x * v.x + v.y * v.y); }
static inline FEListEntryData &EntryAt(FEListEntryData *entries, long index) { return entries[index]; }

void FEListBox::ScrollSelection(long column, long row) {
    if ((listFlags & 0x60) == 0x60) return;
    if (listFlags & 0x20) column = 0;
    if (listFlags & 0x40) row = 0;
    if (!column && !row) return;
    if (column && !(listFlags & 0x20)) {
        long next = currentColumn + column;
        if (listFlags & 4) {
            if (next >= (long)numColumns) next = numColumns - 1;
            if (next < 0) next = 0;
            currentColumn = next;
            targetX = EntryAt(columns, next).cumulative;
        } else if (next < 0) {
            long at = numColumns + next;
            scrollX = targetX = EntryAt(columns, at).cumulative;
            do {
                scrollX += EntryAt(columns, at).size;
                at = (unsigned long)(at + 1) % numColumns;
            } while (at != currentColumn);
            listFlags |= 8;
            currentColumn = (unsigned long)next % numColumns;
        } else if (next >= (long)numColumns) {
            targetX = scrollX;
            long at = currentColumn;
            do {
                targetX += EntryAt(columns, (unsigned long)at % numColumns).size;
                ++at;
            } while (at != next);
            listFlags |= 8;
            currentColumn = (unsigned long)next % numColumns;
        } else {
            currentColumn = next;
            targetX = EntryAt(columns, next).cumulative;
        }
        float remaining = 0.0f;
        for (unsigned long i = currentColumn; i < numColumns; ++i) remaining += EntryAt(columns, i).size;
        if (listFlags & 4) {
            if (!(remaining >= unknown_64)) targetX -= unknown_64 - remaining;
        } else if (!(remaining >= unknown_64)) listFlags |= 8;
        listFlags |= 32;
    }
    if (row && !(listFlags & 0x40)) {
        long next = currentRow + row;
        if (listFlags & 4) {
            if (next >= (long)numRows) next = numRows - 1;
            if (next < 0) next = 0;
            currentRow = next;
            targetY = EntryAt(rows, next).cumulative;
        } else if (next < 0) {
            long at = numRows + next;
            scrollY = targetY = EntryAt(rows, at).cumulative;
            do {
                scrollY += EntryAt(rows, at).size;
                at = (unsigned long)(at + 1) % numRows;
            } while (at != currentRow);
            listFlags |= 8;
            currentRow = (unsigned long)next % numRows;
        } else if (next >= (long)numRows) {
            targetY = scrollY;
            long at = currentRow;
            do {
                targetY += EntryAt(rows, (unsigned long)at % numRows).size;
                ++at;
            } while (at != next);
            listFlags |= 8;
            currentRow = (unsigned long)next % numRows;
        } else {
            currentRow = next;
            targetY = EntryAt(rows, next).cumulative;
        }
        float remaining = 0.0f;
        for (unsigned long i = currentRow; i < numRows; ++i) remaining += EntryAt(rows, i).size;
        if (listFlags & 4) {
            if (!(remaining >= unknown_68)) targetY -= unknown_68 - remaining;
        } else if (!(remaining >= unknown_68)) listFlags |= 16;
        listFlags |= 64;
    }
    listFlags |= 2;
    FEVector2 &target = *(FEVector2 *)&targetX;
    FEVector2 &scroll = *(FEVector2 *)&scrollX;
    FEVector2 &direction = *(FEVector2 *)&unknown_98;
    Assign(direction, Subtract(target, scroll));
    if (!(Length(direction) >= 0.1f)) {
        CompleteScroll();
    } else {
        direction *= 1.0f / Length(direction);
    }
}
