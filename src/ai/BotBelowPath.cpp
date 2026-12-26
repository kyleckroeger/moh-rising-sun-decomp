// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

static inline float Height(const CVector3 &p) { return p.z; }

void CBotObject::CheckTrigger() {}

int CBotObject::BelowAStarCheck() {
    static float BELOW_ASTAR_TEST_HEIGHT = 1.5f;
    CVector3 position(aiObject->physics.position);
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    if (!node || !aiObject->areaPathFinding.onNetwork)
        return 0;
    float lowest = 9999999.0f;
    int count = node->linkCount + node->borderVertexCount;
    for (int i = 0; i < count; i++) {
        float z = g_pAreaVertices[node->vertexIndices[i]].z;
        if (!(z >= lowest))
            lowest = z;
    }
    return Height(position) < lowest - BELOW_ASTAR_TEST_HEIGHT;
}
