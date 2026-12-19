// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptFog.h"

void BIFunc_SetFogParams(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float start = *(float *)(*stack - (count - 1));
    float end = *(float *)(*stack - (count - 2));
    float r = *(float *)(*stack - (count - 3));
    float g = *(float *)(*stack - (count - 4));
    float b = *(float *)(*stack - (count - 5));
    FogChannels c;
    if (r < 0.0f || g < 0.0f || !(b >= 0.0f)) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        if (resource) {
            ReadChannels(resource, c);
        } else {
            c.r = 255;
            c.g = 0;
            c.b = 255;
        }
    } else {
        c.r = (int)r;
        c.g = (int)g;
        c.b = (int)b;
    }
    ApplyFog(c, start, end);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
