// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "EAGLDynamicLoader.h"
#include "StartupStorage.h"

class CNormColor {
  public:
    float r, g, b, a;
    CNormColor(float v, float alpha) : r(v), g(v), b(v), a(alpha) {}
};
namespace GlobalColorModifier {
extern CNormColor defaultScale, defaultOffset, scale, offset;
}

// Only the startup-facing prefix is needed. The two 60-byte state objects
// have out-of-line constructors, also called from DrawContextShutdown.cpp.
namespace EAGL {
class RenderMethod;
class GeoPrimState {
  public:
    GeoPrimState();
    unsigned char storage[60];
};
class DrawArray {
  public:
    DrawArray();
    unsigned char storage[60];
};
class SingleDrawPrim {
  public:
    RenderMethod *method;
    unsigned char *pcode;
    struct Slot {
        int elementCount;
        void *value;
    } first, modelViewMatrix;
    SingleDrawPrim(RenderMethod *);
};
} // namespace EAGL

extern EAGL::RenderMethod rm_SingleDrawGouraud;
extern unsigned int sVertColors[2];
extern EAGL::SingleDrawPrim sGeoPrim;
extern EAGL::GeoPrimState sGeoPrimState;
extern EAGL::DrawArray sDrawArray;

// The lookup shares the literal from CDrawContextEAGL::ShutdownClass.
// Keep this string separate from the default-color constants.
static const char matrixName[] __attribute__((section(".rodata.matrix"), aligned(4))) =
    { 'E', 'A', 'G', 'L', ':', ':', 'V', 'i', 'e', 'w', 'P', 'o', 'r', 't', ':', ':',
      'g', 'p', 'M', 'o', 'd', 'e', 'l', 'V', 'i', 'e', 'w', 'M', 'a', 't', 'r', 'i', 'x', 0 };

namespace EAGL {
inline SingleDrawPrim::SingleDrawPrim(RenderMethod *render) {
    method = render;
    pcode = 0;
    bool found;
    modelViewMatrix.value = DynamicLoader::GetRegisteredVar(matrixName, found);
    modelViewMatrix.elementCount = 1;
}
} // namespace EAGL

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        using namespace GlobalColorModifier;
        new (StartupStorage(defaultScale)) CNormColor(1.0f, 1.0f);
        new (StartupStorage(defaultOffset)) CNormColor(0.0f, 0.0f);
        new (StartupStorage(scale)) CNormColor(0.0f, 1.0f);
        new (StartupStorage(offset)) CNormColor(0.0f, 1.0f);

        unsigned int *colors = sVertColors;
        *colors++ = ~0u;
        *colors = ~0u;
        new (StartupStorage(sGeoPrim)) EAGL::SingleDrawPrim(&rm_SingleDrawGouraud);
        ::new (StartupStorage(sGeoPrimState)) EAGL::GeoPrimState;
        new (StartupStorage(sDrawArray)) EAGL::DrawArray;
    }
}

GAME_STARTUP("Init__19GlobalColorModifierv");
