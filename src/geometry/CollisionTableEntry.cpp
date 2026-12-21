// AI-assisted reconstruction from GR8E69. See docs/Collision.md.
#include "SceneNode.h"

extern unsigned char g_theCollisionTable[1035];

unsigned char *CollisionTableEntry(EClsnId a, EClsnId b) {
    if ((int)a == -1 || (int)b == -1)
        return 0;
    int index;
    if (a <= b)
        index = b * (b + 1) / 2 + a;
    else
        index = a * (a + 1) / 2 + b;
    return &g_theCollisionTable[index];
}
