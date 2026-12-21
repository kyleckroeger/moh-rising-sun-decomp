// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "Light.h"
#include "StartupStorage.h"

static unsigned char g_AnimLightManager[sizeof(CAnimLightManager)]
    __attribute__((aligned(__alignof__(CAnimLightManager))));
struct LightDirection {
    float x, y, z, w;
};
struct BlockColor {
    float r, g, b, a;
};
struct StartupLightBlock {
    LightDirection dirs[3];
    BlockColor colors[4]; // Three directional colors followed by ambient.
};
extern StartupLightBlock g_MOHLightBlock;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_AnimLightManager)) CAnimLightManager;
        StartupLightBlock &block = g_MOHLightBlock;
        int i;
        for (i = 0; i < 3; ++i) {
            block.dirs[i].x = block.dirs[i].y = block.dirs[i].z = block.dirs[i].w = 0.0f;
            block.colors[i].r = block.colors[i].g = block.colors[i].b = 0.0f;
        }
        block.colors[i].r = block.colors[i].g = block.colors[i].b = 0.0f;
    }
}
