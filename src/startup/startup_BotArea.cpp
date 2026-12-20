// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
struct JumpDataView {
    float first[4], second[4];
    unsigned char rest[16];
};
struct CoverDataView {
    float points[5][4];
    unsigned char rest[32];
};
extern JumpDataView s_JumpData[32];
extern CoverDataView s_CoverData;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        JumpDataView *p = s_JumpData;
        for (int i = 0; i < 32; ++i, ++p) {
            p->first[3] = 1.0f;
            p->second[3] = 1.0f;
        }
        float (*point)[4] = s_CoverData.points;
        for (int j = 0; j < 5; ++j, ++point)
            (*point)[3] = 1.0f;
    }
}

GAME_STARTUP("InitBotAreaData__Fv");
