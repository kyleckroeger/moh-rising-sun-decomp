// AI-assisted adaptation of Frontline v1.0, dolsdk2001/gx/GXTransform.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/gx.h>
#include "__gx.h"

void GXSetCurrentMtx(u32 id)
{
    CHECK_GXBEGIN(0x2A1, "GXSetCurrentMtx");
    SET_REG_FIELD(0x2A5, __GXData->matIdxA, 6, 0, id);
    __GXSetMatrixIndex(GX_VA_PNMTXIDX);
}
