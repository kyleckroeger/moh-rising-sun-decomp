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

extern "C" double acos(double);
static inline CVector3 &Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
    return out;
}

static int mapDirection(const CVector3 &forward) {
    float angle = acos(forward.y);
    static CVector3 yaxis(0.0f, 1.0f, 0.0f);
    static float kPI = 3.1415927f;
    CVector3 cross;
    const CVector3 &side = Cross(cross, forward, yaxis);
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
