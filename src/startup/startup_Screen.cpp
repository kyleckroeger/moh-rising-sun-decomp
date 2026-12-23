// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "StaticInitialization.h"
#include "CVector3.h"
#include "StartupStorage.h"

// The same four-byte colour and constructor as FogChannels in ScriptFog.h.
struct FogChannels {
    unsigned char r, g, b, a;
    FogChannels() : r(0), g(0), b(0), a(255) {}
};

// Constructor view of the 96-byte fog object; Fog.h is the view for ordinary use. The two planes are
// inferred from Frontline's CFog and from the two w components set here.
struct FogPlane {
    CVector3 normal;
    float distance;
    int unknown14[3];
};
struct FogConstruction {
    FogPlane nearPlane, farPlane;
    int field40;
    FogChannels colour; // +0x44
    int mode;
    int unknown4c;
    float start;
    int unknown54;
    float end;
    int unknown5c;
    FogConstruction() { field40 = 0; }
};
typedef char FogConstructionSizeCheck[sizeof(FogConstruction) == 96 ? 1 : -1];
extern FogConstruction g_fog;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start)
        new (StartupStorage(g_fog)) FogConstruction;
}
