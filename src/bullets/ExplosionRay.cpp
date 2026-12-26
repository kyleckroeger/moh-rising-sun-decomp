// AI-assisted partial reconstruction from GR8E69.
// See docs/research/explosion-grenade-updates.md.
#include "Explosion.h"
#include "CLine3.h"
#include "WorldObject.h"

// Descriptive helper; the temporary form is a reconstruction choice.
static inline void TransformPoint(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

bool CExplosion::TestRay(const CVector3 &position, const CVector3 &startOffset,
                         const CVector3 &endOffset, const CMatrix &matrix) {
    CVector3 center = sphere.GetCenter();
    CVector3 end, start;
    TransformPoint(end, matrix, endOffset);
    TransformPoint(start, matrix, startOffset);
    end += position;
    start += center;
    CLine3 line(start, end);
    CCollision collision;
    collision.lineTest = 0;
    const IVolume *volume = (const IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume(
        (ISceneNode::EVolumeType)0);
    return volume->TestCollision(line, collision, false) != 1;
}
