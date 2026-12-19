// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptFog.h"

void BIFunc_SetDefaultFogParams(int **stack, void *) {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (resource) {
        FogChannels c;
        ReadChannels(resource, c);
        float start = *(float *)&resource->data[11]->value;
        float end = *(float *)&resource->data[12]->value;
        ApplyFog(c, start, end);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
