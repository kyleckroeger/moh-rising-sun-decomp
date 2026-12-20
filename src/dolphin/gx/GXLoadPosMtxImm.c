// Release fragment of doldecomp/dolsdk2004 GXTransform.c. See docs/research/particle-drawing.md.
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>

#include "__gx.h"

static void WriteMTXPS4x3(const register f32 mtx[3][4], register volatile f32* dest) {
    register f32 a00_a01;
    register f32 a02_a03;
    register f32 a10_a11;
    register f32 a12_a13;
    register f32 a20_a21;
    register f32 a22_a23;

    asm {
        psq_l a00_a01, 0x00(mtx), 0, 0
        psq_l a02_a03, 0x08(mtx), 0, 0
        psq_l a10_a11, 0x10(mtx), 0, 0
        psq_l a12_a13, 0x18(mtx), 0, 0
        psq_l a20_a21, 0x20(mtx), 0, 0
        psq_l a22_a23, 0x28(mtx), 0, 0
        psq_st a00_a01, 0(dest), 0, 0
        psq_st a02_a03, 0(dest), 0, 0
        psq_st a10_a11, 0(dest), 0, 0
        psq_st a12_a13, 0(dest), 0, 0
        psq_st a20_a21, 0(dest), 0, 0
        psq_st a22_a23, 0(dest), 0, 0
    }
}

void GXLoadPosMtxImm(const Mtx mtx, u32 id) {
    u32 reg;
    u32 addr;

    CHECK_GXBEGIN(507, "GXLoadPosMtxImm");

    addr = id * 4;
    reg = addr | 0xB0000;

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(reg);
#if DEBUG
    GX_WRITE_MTX_ELEM(addr + 0, mtx[0][0]);
    GX_WRITE_MTX_ELEM(addr + 1, mtx[0][1]);
    GX_WRITE_MTX_ELEM(addr + 2, mtx[0][2]);
    GX_WRITE_MTX_ELEM(addr + 3, mtx[0][3]);
    GX_WRITE_MTX_ELEM(addr + 4, mtx[1][0]);
    GX_WRITE_MTX_ELEM(addr + 5, mtx[1][1]);
    GX_WRITE_MTX_ELEM(addr + 6, mtx[1][2]);
    GX_WRITE_MTX_ELEM(addr + 7, mtx[1][3]);
    GX_WRITE_MTX_ELEM(addr + 8, mtx[2][0]);
    GX_WRITE_MTX_ELEM(addr + 9, mtx[2][1]);
    GX_WRITE_MTX_ELEM(addr + 10, mtx[2][2]);
    GX_WRITE_MTX_ELEM(addr + 11, mtx[2][3]);
#else
    WriteMTXPS4x3(mtx, &GXWGFifo.f32);
#endif
}
