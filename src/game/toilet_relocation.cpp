// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

char *TLT_GetRelocationTable(int key) {
    RelocationTable entry;
    // The wrapper supplies only the key and ignores the success flag.
    entry.key = key;
    ((CRtcFile *)g_toilet.rtcStorage)->GetRelocationTable(entry);
    return entry.data;
}
