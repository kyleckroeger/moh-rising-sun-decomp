// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"

void Gameloop_Progress(float progress, char *label) {
    if (progress != 0.0f)
        g_GameLoop.progress = progress;
    if (label)
        g_GameLoop.label = label;
}
