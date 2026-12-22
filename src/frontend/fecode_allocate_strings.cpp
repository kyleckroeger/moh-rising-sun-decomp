// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngElements.h"
#include "FEngMemory.h"
void FECodeListBox::AllocateStrings(unsigned long count, unsigned long length) {
    unsigned long row = 0, column;
    short *oldBlock = stringBlock;
    short **oldStrings = strings;
    unknown_8c = 0;
    stringsInUse = 0;
    unknown_90 = 0;
    stringBlock = 0;
    strings = 0;
    if (!count || !length) {
        // This empty walk is present in the target's zero-capacity path.
        for (row = 0; row < numRows; ++row)
            for (column = 0; column < numColumns; ++column) {}
    } else {
        unsigned long stride = length * sizeof(short);
        stringBlock = new ("source/FEngine/FECodeListBox.cpp:500") short[count * length];
        strings = new ("source/FEngine/FECodeListBox.cpp:504") short *[count];
        FEClearMemory(stringBlock, count * stride);
        for (row = 0; row < count; ++row) strings[row] = stringBlock + row * length;
        unknown_8c = count;
        unknown_90 = length;
        if (oldBlock && oldStrings) {
            for (row = 0; row < numRows; ++row) {
                for (column = 0; column < numColumns; ++column) {
                    FEListBoxCell &cell = cells[row * numColumns + column];
                    if (cell.type == 2) {
                        const short *source = cell.text;
                        cell.text = AllocateString();
                        CopyString<short>(cell.text, source, length);
                    }
                }
            }
        }
    }
    if (oldBlock) delete[] oldBlock;
    if (oldStrings) delete[] oldStrings;
}
