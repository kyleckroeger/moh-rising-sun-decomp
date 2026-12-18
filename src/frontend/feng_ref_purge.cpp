// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngLists.h"

void FERefList::Purge() {
    FEMinNode *node = RemHead();
    while (node) {
        delete node;
        node = RemHead();
    }
}
