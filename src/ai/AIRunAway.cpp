// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AITargeting.h"
#include "SceneNode.h"

int CAIObject::FindRunAwayPoint(const ISceneNode *source, float distance, CVector3 *out, bool option) {
    if (!g_scene.IsNodeInScene(source))
        return 0;
    CVector3 point;
    if (source)
        source->GetPosition(point);
    if (!(physics.position.Distance(point) + 0.01f < distance))
        return 0;
    CAreaPathNode *node = areaPathFinding.GreedySearchAwayFromPoint(point, distance, option);
    if (node) {
        node->GetFurthestVertex(physics.position, point, out, option);
        node->BiasTowardCentroid(out, 0.01f);
        return 1;
    }
    return 0;
}
