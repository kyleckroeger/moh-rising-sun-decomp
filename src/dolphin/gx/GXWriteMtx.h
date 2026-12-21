// Shared release helper from dolsdk2004 GXTransform.c. See docs/Dolphin.md.
#ifndef GX_WRITE_MTX_H
#define GX_WRITE_MTX_H

static inline void WriteMTXPS4x3(const register f32 mtx[3][4], register volatile f32* dest) {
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

static inline void Copy6Floats(const register f32 src[6], register volatile f32* dest) {
    register f32 ps01, ps23, ps45;

    asm {
        psq_l  ps01,  0(src), 0, 0
        psq_l  ps23,  8(src), 0, 0
        psq_l  ps45, 16(src), 0, 0
        psq_st ps01,  0(dest), 0, 0
        psq_st ps23,  8(dest), 0, 0
        psq_st ps45, 16(dest), 0, 0
    }
}

#endif
