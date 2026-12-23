// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

LevelFileContentsStruct_ *TLT_FindNextResourceByTypeAndVal(TLTResourceID type, int field, int value,
                                                         LevelFileContentsStruct_ *) {
    // GR8E69 always begins with a null previous entry, ignoring argument four.
    LevelFileContentsStruct_ *entry = 0;
    do {
        entry = TLT_FindNextResourceByType(type, entry);
        if (entry) {
            if (entry->data[field]->value != value)
                continue;
            break;
        }
        return 0;
    } while (true);
    return entry;
}
