// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "ParticleRecipe.h"
#include "ParticleVertex.h"
#include "EAGLDraw.h"
#include "StartupStorage.h"

extern EAGL::DrawTextured eagl_draw_tex;
extern EAGL::DynamicModel g_EAGL_ParticleModelInit;
extern EAGL::DynamicModel g_EAGL_ParticleModelDraw;
extern EAGL::DynamicModel g_EAGL_ParticleModelDrawRot;
extern EAGL::DynamicModel g_EAGL_ParticleModelDrawFog;

struct ParticleInitView {
    unsigned char unknown00[48];
    CVector3 vectors[7];
    unsigned char unknownA0[112];
};
extern ParticleInitView g_PartSystemInitData;
extern unsigned short g_ComputationIndex[2];


// As in BotState, the four clearing calls use the variadic convention.
// EAGLDraw.h already pulls in the fixed-argument C library declaration.
extern "C" void *clearVertex(void *, int, unsigned int, ...) __asm__("memset");
static inline void InitVertex(ParticleVertex *p) {
    clearVertex(p, 0, sizeof(*p));
    p->position.x = 0.0f;
    p->position.y = 0.0f;
    p->position.z = 0.0f;
    p->position.w = 1.0f;
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        ::new (StartupStorage(eagl_draw_tex)) EAGL::DrawTextured;
        g_particleSystemList.storage = 0;
        g_particleSystemList.active = 0;
        g_particleSystemList.free = 0;
        g_particleSystemList.capacity = 0;
        g_particleSystemList.count = 0;
        ::new (StartupStorage(g_EAGL_ParticleModelInit)) EAGL::DynamicModel;
        ::new (StartupStorage(g_EAGL_ParticleModelDraw)) EAGL::DynamicModel;
        ::new (StartupStorage(g_EAGL_ParticleModelDrawRot)) EAGL::DynamicModel;
        ::new (StartupStorage(g_EAGL_ParticleModelDrawFog)) EAGL::DynamicModel;

        ParticleInitView &data = g_PartSystemInitData;
        new (StartupStorage(data.vectors[0])) CVector3;
        new (StartupStorage(data.vectors[1])) CVector3;
        new (StartupStorage(data.vectors[2])) CVector3;
        new (StartupStorage(data.vectors[3])) CVector3;
        new (StartupStorage(data.vectors[4])) CVector3;
        new (StartupStorage(data.vectors[5])) CVector3;
        new (StartupStorage(data.vectors[6])) CVector3;
        g_ComputationIndex[0] = 0;
        g_ComputationIndex[1] = 0;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();

        ParticleVertex *v = particleVertices;
        InitVertex(v);
        ++v;
        InitVertex(v);
        v->u = 1.0f;
        ++v;
        InitVertex(v);
        v->u = 1.0f;
        v->v = 1.0f;
        ++v;
        InitVertex(v);
        v->v = 1.0f;
    }
}
