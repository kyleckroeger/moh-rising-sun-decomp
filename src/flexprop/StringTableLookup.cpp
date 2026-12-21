// AI-assisted GR8E69 reconstruction. See docs/FlexProp.md.
#include "StringTable.h"

char *StringTableImpl::LookupString(int index) {
    if (!index)
        return 0;
    // The serialized buffer begins with a count before the pointer array.
    char *entry = (char *)data + index * sizeof(char *);
    return *(char **)(entry + sizeof(data->count));
}
