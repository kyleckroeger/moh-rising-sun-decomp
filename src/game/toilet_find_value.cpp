// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

#if defined(DECOMP_COMPARE)
LevelFileContentsStruct_ *TLT_FindNextResourceByTypeAndVal(TLTResourceID type, int field, int value,
                                                         LevelFileContentsStruct_ *) {
    // GR8E69 always begins with a null previous entry, ignoring argument four.
    LevelFileContentsStruct_ *entry = 0;
next:
    entry = TLT_FindNextResourceByType(type, entry);
    if (entry) {
        if (entry->data[field]->value != value)
            goto next;
    } else
        return 0;
    return entry;
}
#endif
