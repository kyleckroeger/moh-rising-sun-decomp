// AI-assisted adaptation of Frontline v1.0, dolsdk2001/gx/GXTransform.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/gx.h>
#include "__gx.h"

void GXSetViewportJitter(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz, u32 field)
{
    CHECK_GXBEGIN(0x340, "GXSetViewport");  // not the correct function name

    if (field == 0) {
        top -= 0.5f;
    }
    __GXData->vpLeft = left;
    __GXData->vpTop = top;
    __GXData->vpWd = wd;
    __GXData->vpHt = ht;
    __GXData->vpNearz = nearz;
    __GXData->vpFarz = farz;
    __GXSetViewport();
    __GXData->bpSentNot = 1;
}

void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz)
{
    GXSetViewportJitter(left, top, wd, ht, nearz, farz, 1U);
}
