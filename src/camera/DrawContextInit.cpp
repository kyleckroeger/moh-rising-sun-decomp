#include "DrawContextQueues.h"

// File statics of the original, whose storage is not reconstructed.
extern EAGL::GeoPrimState sGeoPrimState;
extern EAGL::DrawArray sDrawArray;
extern EAGL::GeoPrim sGeoPrim;
extern char sVertices[], sVertColors[], sParamBlock[];
extern int initialized;

void CDrawContextEAGL::InitClass() {
    if (!initialized) {
        sGeoPrimState.SetPrimitiveType((EAGL::PrimitiveType)-4);
        sGeoPrimState.SetShading(EAGL::S_GOURAUD);
        sGeoPrimState.SetTextureEnable(false);
        sGeoPrimState.SetAlphaTestEnable(false);
        sGeoPrimState.SetTransparencyMethod((EAGL::TransparencyMethod)0);
        sGeoPrimState.SetAlphaBlendMode((EAGL::AlphaBlendMode)0);
        sGeoPrimState.SetDepthTestMethod((EAGL::DepthTestMethod)6);
        sDrawArray.SetGeoPrim(&sGeoPrim);
        sDrawArray.SetPrimitiveType((EAGL::PrimitiveType)-4);
        sDrawArray.SetParamName("Parameters");
        sDrawArray.SetVar("Coordinates", sVertices, 16, -1);
        sDrawArray.SetVar("Colours", sVertColors, 4, -1);
        sDrawArray.SetVar("Parameters", sParamBlock, 0, -1);
        sDrawArray.SetVar("MVMatrix", EAGL::ViewPort::gpModelViewProjectionMatrix, 0, -1);
        initialized = 1;
    }
}

