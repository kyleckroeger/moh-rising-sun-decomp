// AI-assisted adaptation of Frontline v1.0, dolsdk2001/gx/GXTransform.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/gx.h>
#include "__gx.h"

void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht)
{
    u32 tp;
    u32 lf;
    u32 bm;
    u32 rt;

    CHECK_GXBEGIN(0x3B4, "GXSetScissor");

    ASSERTMSGLINE(0x3B5, left < 1708, "GXSetScissor: Left origin > 1708");
    ASSERTMSGLINE(0x3B6, top < 1708, "GXSetScissor: top origin > 1708");
    ASSERTMSGLINE(0x3B7, left + wd < 1708, "GXSetScissor: right edge > 1708");
    ASSERTMSGLINE(0x3B8, top + ht < 1708, "GXSetScissor: bottom edge > 1708");

    tp = top + 342;
    lf = left + 342;
    bm = tp + ht - 1;
    rt = lf + wd - 1;

    SET_REG_FIELD(0x3BF, __GXData->suScis0, 11, 0, tp);
    SET_REG_FIELD(0x3C0, __GXData->suScis0, 11, 12, lf);
    SET_REG_FIELD(0x3C2, __GXData->suScis1, 11, 0, bm);
    SET_REG_FIELD(0x3C3, __GXData->suScis1, 11, 12, rt);

    GX_WRITE_RAS_REG(__GXData->suScis0);
    GX_WRITE_RAS_REG(__GXData->suScis1);
    __GXData->bpSentNot = 0;
}

void GXSetScissorBoxOffset(s32 x_off, s32 y_off)
{
    u32 reg = 0;
    u32 hx;
    u32 hy;

    CHECK_GXBEGIN(0x3FB, "GXSetScissorBoxOffset");

    ASSERTMSGLINE(0x3FE, (u32)(x_off + 342) < 2048, "GXSetScissorBoxOffset: x offset > 2048");
    ASSERTMSGLINE(0x400, (u32)(y_off + 342) < 2048, "GXSetScissorBoxOffset: y offset > 2048");

    hx = (u32)(x_off + 342) >> 1;
    hy = (u32)(y_off + 342) >> 1;

    SET_REG_FIELD(0x405, reg, 10, 0, hx);
    SET_REG_FIELD(0x406, reg, 10, 10, hy);
    SET_REG_FIELD(0x407, reg, 8, 24, 0x59);
    GX_WRITE_RAS_REG(reg);
    __GXData->bpSentNot = 0;
}

void GXSetClipMode(GXClipMode mode)
{
    CHECK_GXBEGIN(0x41B, "GXSetClipMode");
    GX_WRITE_XF_REG(5, mode);
    __GXData->bpSentNot = 1;
}

void __GXSetMatrixIndex(GXAttr matIdxAttr)
{
    if (matIdxAttr < GX_VA_TEX4MTXIDX) {
        GX_WRITE_SOME_REG4(8, 0x30, __GXData->matIdxA, -12);
        GX_WRITE_XF_REG(24, __GXData->matIdxA);
    } else {
        GX_WRITE_SOME_REG4(8, 0x40, __GXData->matIdxB, -12);
        GX_WRITE_XF_REG(25, __GXData->matIdxB);
    }
    __GXData->bpSentNot = 1;
}
