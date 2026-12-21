// AI-assisted GR8E69 reconstruction. See docs/research/particle-drawing.md.
#include "ParticleRecipe.h"
#include "ParticleClock.h"

#include "Screen.h"
#include "EAGLDraw.h"

extern "C" void *DWI_alloc(const char *, int, int);
extern int g_bReady;
extern CScreen *g_pScreen;
extern CScene *g_pScene;
extern float g_WidthScale, g_HeightScale;
extern EAGL::DrawTextured eagl_draw_tex;

// The original pool's allocation is tagged with this line of its header.
static inline void InitPool(ParticleSystemList &list, int capacity) {
    list.capacity = capacity;
    list.storage = (ParticlePoolNode *)DWI_alloc("source/system/freepool.h:38", capacity * sizeof(ParticlePoolNode), 1024);
    list.active = 0;
    list.free = list.storage;
    list.count = 0;
    if (list.capacity > 0) {
        list.storage[list.capacity - 1].next = 0;
        for (int i = 0; i < list.capacity - 1; i++)
            list.free[i].next = &list.free[i + 1];
    }
}
// The signed width conversion uses an aligned double pool. The half-scale
// is a separate four-byte literal immediately before the bounds constants.
static const float halfScale[] __attribute__((section(".rodata.half"))) = {0.5f};

void CParticleSystem::InitClass(CScreen *screen, CScene *scene) {
    g_pScreen = screen;
    g_pScene = scene;
    g_bReady = 1;
    g_WidthScale = (int)CScreen::m_sWidth * halfScale[0];
    g_HeightScale = CScreen::m_sHeight * halfScale[0];
    InitPool(g_particleSystemList, 128);
    eagl_draw_tex.Init();
}
