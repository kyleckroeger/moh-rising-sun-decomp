// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "Rcmp.h"
#include <dolphin/os/OSCache.h>
#include "BigSwizzler.h"
#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXGeometry.h>

struct PaletteEntry { unsigned char alpha, intensity; };

struct tBigYUVSwizzler {
    PaletteEntry tables[3][256];
    tBigSwizzler *maps[2];
    GXTlutObj palettes[3];
};

void DELETE_tBigYUVSwizzler(tBigYUVSwizzler *swizzler) {
    DELETE_tBigSwizzler(swizzler->maps[0]);
    DELETE_tBigSwizzler(swizzler->maps[1]);
    RCMP::rcmp_sys.release(swizzler);
}

static const char allocationName[20] __attribute__((section(".rodata.name"))) = "VD::tBigSwizzler";

tBigYUVSwizzler *NEW_tBigYUVSwizzlerTexture(GXTexObj *luma, GXTexObj *secondChroma, GXTexObj *firstChroma) {
    tBigYUVSwizzler *s = (tBigYUVSwizzler *)RCMP::rcmp_sys.allocate(allocationName, 1600, 0, 0, (int)RCMP::rcmp_sys.field8);
    s->maps[0] = NEW_tBigSwizzlerTexture(luma);
    s->maps[1] = NEW_tBigSwizzlerTexture(secondChroma);
    for (int i = 0; i < 256; ++i) {
        float offset = i - 128.0f;
        s->tables[0][i].alpha = 255;
        s->tables[0][i].intensity = i;
        s->tables[1][i].alpha = (int)(offset * 0.701f + 128.0f);
        s->tables[1][i].intensity = (int)(offset * -0.35705f + 256.0f / 3.0f);
        s->tables[2][i].alpha = (int)(offset * -0.17205f + 128.0f / 3.0f);
        s->tables[2][i].intensity = (int)(offset * 0.886f + 128.0f);
    }
    DCFlushRange(s->tables[0], 512);
    DCFlushRange(s->tables[1], 512);
    DCFlushRange(s->tables[2], 512);
    GXInitTlutObj(&s->palettes[0], s->tables[0], GX_TL_IA8, 256);
    GXInitTlutObj(&s->palettes[1], s->tables[1], GX_TL_IA8, 256);
    GXInitTlutObj(&s->palettes[2], s->tables[2], GX_TL_IA8, 256);
    return s;
}

void tBigYUVSwizzler_DrawSetup(tBigYUVSwizzler *swizzler, GXTexObj *luma, GXTexObj *secondChroma, GXTexObj *firstChroma) {
    float m[2][3];
    GXColor yellow = {255, 255, 0, 0};
    GXColor cyan = {0, 255, 255, 0};
    tBigSwizzler *chromaMap = swizzler->maps[1];
    tBigSwizzler *lumaMap = swizzler->maps[0];

    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE2, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE3, GX_ITS_1, GX_ITS_1);

    GXInitTexObjLOD(firstChroma, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjLOD(secondChroma, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjLOD(luma, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTlut(&swizzler->palettes[2], 0);
    GXLoadTlut(&swizzler->palettes[1], 1);
    GXLoadTlut(&swizzler->palettes[0], 2);
    GXLoadTexObj(firstChroma, GX_TEXMAP0);
    GXLoadTexObj(secondChroma, GX_TEXMAP1);
    GXLoadTexObj(luma, GX_TEXMAP2);
    GXLoadTexObj(&chromaMap->tiles.texture, GX_TEXMAP3);
    GXLoadTexObj(&chromaMap->offsets.texture, GX_TEXMAP4);
    GXLoadTexObj(&lumaMap->tiles.texture, GX_TEXMAP5);
    GXLoadTexObj(&lumaMap->offsets.texture, GX_TEXMAP6);

    GXSetTevKColor(GX_KCOLOR0, yellow);
    GXSetTevKColor(GX_KCOLOR1, cyan);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_ALPHA, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_ALPHA, GX_CH_GREEN, GX_CH_GREEN);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEXCOORD0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEXCOORD0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);

    m[0][0] = (float)chromaMap->tileWidth * (1.0f / 16.0f);
    m[0][1] = 0.0f;
    m[1][1] = (float)chromaMap->tileHeight * (1.0f / 16.0f);
    m[1][0] = 0.0f;
    m[0][2] = 0.0f;
    m[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_0, m, 4);
    m[0][0] = 1.0f / 16.0f;
    m[0][1] = 0.0f;
    m[1][1] = 1.0f / 16.0f;
    m[1][0] = 0.0f;
    m[0][2] = 0.0f;
    m[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_1, m, 4);

    GXSetNumIndStages(4);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP3);
    GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE, GX_ITM_0,
                     GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD0, GX_TEXMAP4);
    GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_ITF_8, GX_ITB_T, GX_ITM_1,
                     GX_ITW_0, GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE2, GX_TEXCOORD1, GX_TEXMAP5);
    GXSetTevIndirect(GX_TEVSTAGE3, GX_INDTEXSTAGE2, GX_ITF_8, GX_ITB_NONE, GX_ITM_0,
                     GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE3, GX_TEXCOORD1, GX_TEXMAP6);
    GXSetTevIndirect(GX_TEVSTAGE4, GX_INDTEXSTAGE3, GX_ITF_8, GX_ITB_T, GX_ITM_1,
                     GX_ITW_0, GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);

    GXSetNumTevStages(5);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevIndRepeat(GX_TEVSTAGE2);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE4, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);

    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);

    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP1, GX_TEV_SWAP2);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);

    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP1, GX_TEV_SWAP1);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K0);

    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);

    GXSetTevColorOp(GX_TEVSTAGE4, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE4, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE4, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
}
