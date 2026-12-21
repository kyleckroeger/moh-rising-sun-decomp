// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#include "AISplinePath.h"
#include "WorldRequest.h"
#include "IVolume.h"

void CAreaPathNode::UpdateOutOfArea() {
    CVector3 low, high;
    int count = borderVertexCount + linkCount;
    for (int i = 0; i < count; ++i) {
        float x = g_pAreaVertices[vertexIndices[i]].x;
        float y = g_pAreaVertices[vertexIndices[i]].y;
        int inside = 0;
        WorldCompartments::iterator it(0);
        for (it = Compartments(g_scene.world).begin(); it != Compartments(g_scene.world).end(); it++) {
            ISceneNode *compartment = (ISceneNode *)*it;
            IVolume *volume = (IVolume *)compartment->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
            volume->GetExtents(low, high);
            if (!(x < low.x || x > high.x || y < low.y) && y <= high.y) {
                inside = 1;
                break;
            }
        }
        if (!inside) {
            MarkAsOutOfArea();
            return;
        }
    }
    MarkAsInArea();
}
