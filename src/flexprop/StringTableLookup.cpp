// AI-assisted GR8E69 reconstruction. See docs/FlexProp.md.
#include "StringTable.h"

#if defined(DECOMP_COMPARE)
char *StringTableImpl::LookupString(int index) {
    if (!index) return 0;
    return data->strings[index];
}
#endif
