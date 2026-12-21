// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

struct Offset {
    float x, y;
    void set(float dx, float dy) {
        x = dx;
        y = dy;
    }
};
extern Offset DirectionVectors[8];
extern Offset PassOffsets[5];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        Offset *direction = DirectionVectors;
        direction->set(0.0f, -1.0f);
        ++direction;
        direction->set(0.70711f, -0.70711f);
        ++direction;
        direction->set(1.0f, 0.0f);
        ++direction;
        direction->set(0.70711f, 0.70711f);
        ++direction;
        direction->set(0.0f, 1.0f);
        ++direction;
        direction->set(-0.70711f, 0.70711f);
        ++direction;
        direction->set(-1.0f, 0.0f);
        ++direction;
        direction->set(-0.70711f, -0.70711f);

        Offset *pass = PassOffsets;
        pass->set(0.0f, 0.0f);
        ++pass;
        pass->set(640.0f, 0.0f);
        ++pass;
        pass->set(-640.0f, 0.0f);
        ++pass;
        pass->set(0.0f, 480.0f);
        ++pass;
        pass->set(0.0f, -480.0f);
    }
}

GAME_STARTUP("FEDirection_Message");
