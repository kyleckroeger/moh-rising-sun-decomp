// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"
#include <string.h>

extern CInputEvent masterEventTable[181];

int CGcDevice::Reset() {
    buttons = 0;
    memset(input, 0, sizeof(input));
    memcpy(events, masterEventTable, sizeof(events));
    field8e4 = 0;
    field8dc = 0.0f;
    field8e0 = 0.0f;
    field8e8 = 0.0f;
    return 1;
}
