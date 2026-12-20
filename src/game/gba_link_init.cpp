// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "GameSettings.h"
#include "CVector3.h"

namespace GBALink {
    void Init();
    void Update();
}
extern int g_bInitialized;
void GBAComms_Init();
void InitObjectList();

void GBALink::Init() {
    if (!g_bInitialized && !g_GameSettings.CurrentLevelIsShell()) {
        GBAComms_Init();
        InitObjectList();
        g_bInitialized = 1;
    }
}

#ifdef DECOMP_COMPARE
extern "C" double acos(double);
// Original file-local storage for the lazy +Y vector and PI.
extern CVector3 yaxis asm("yaxis.6513");
extern int yaxisGuard asm("_.tmp_0.6514");
extern float kPI asm("kPI.6515");

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 temp(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    out.Set(temp.x, temp.y, temp.z);
}

static int mapDirection(const CVector3 &forward) {
    float angle = acos(forward.y);
    if (!yaxisGuard) {
        yaxisGuard = 1;
        yaxis.x = 0.0f;
        yaxis.y = 1.0f;
        yaxis.z = 0.0f;
        yaxis.w = 1.0f;
    }
    CVector3 side;
    Cross(side, forward, yaxis);
    if (!(side.z >= 0.0f))
        angle = 2 * kPI - angle;
    angle += kPI * 0.125f;
    if (!(angle <= 2 * kPI)) {
        do {
            angle -= 2 * kPI;
        } while (angle > 2 * kPI);
    }
    return (int)(angle / (kPI * 0.25f));
}
#endif
