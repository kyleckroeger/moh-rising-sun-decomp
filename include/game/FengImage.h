// AI-assisted scoped views from the two RenderImage methods. See docs/Frontend.md.
#ifndef GAME_FENG_IMAGE_H
#define GAME_FENG_IMAGE_H
#include "FengInterface.h"
#include "EAGLTransform.h"
#include "EAGLGeoPrimState.h"

// The calls that zero coordinates clear CR1 in these units, as for
// a variadic callee. The STLport includes already declare memset.
typedef void *(*FengClearMemory)(void *, int, ...);

// The front end's quads construct an array of four cleared colours, which other users of EAGL::Colour do not. The name is
// inferred.
struct FengColour : EAGL::Colour {
    FengColour() { packed = 0; }
};

// Only the four floats following the common FEObjData prefix are used here.
struct ImageData : FEObjData {
    float u0, v0, u1, v1;
};

inline unsigned int PackChannels(unsigned int a, unsigned int r, unsigned int g, unsigned int b) {
    return (r << 24) | ((g << 16) & 0xff0000) | ((b << 8) & 0xff00) | (a & 255);
}
#endif
