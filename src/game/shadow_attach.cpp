// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "CharacterShadow.h"
#include "Projector.h"
#include "SceneObjects.h"
static inline CMatrix &InitTransform(CMatrix &m) {
    if (!CMatrix::s_ClassInit) {
        CMatrix::InitClass();
    }
    m.GetSlot(0);
    return m;
}
static inline void Transform(const CVector3 &v, const CMatrix &m, CVector3 &q) {
    q.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    q.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    q.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
}
void CCharacterShadow::AttachProjector() {
    InitProjector();
    if (caster && projector) {
        CVector3 pos;
        if (hipJoints[0] > 0 && hipJoints[1] > 0) {
            const CMatrix *joints = caster->JointMatrices();
            pos = joints[hipJoints[0]].GetPos();
            pos += joints[hipJoints[1]].GetPos();
            pos *= 0.5f;
            CMatrix world;
            if (!CMatrix::s_ClassInit) {
                CMatrix::InitClass();
            }
            reinterpret_cast<ISceneNode *>(caster)->GetTMLocalToWorld(world);
            CVector3 worldPosition;
            Transform(pos, world, worldPosition);
            pos = worldPosition;
        } else {
            reinterpret_cast<ISceneNode *>(caster)->GetPosition(pos);
        }
        CVector3 &origin = pos;
        origin.z += 3.0f;
        CMatrix storage;
        CMatrix &matrix = InitTransform(storage);
        matrix.SetPos(origin);
        matrix.SetRight(CVector3(1.0f, 0.0f, 0.0f));
        matrix.SetFront(CVector3(0.0f, 0.0f, -1.0f));
        matrix.SetUp(CVector3(0.0f, 1.0f, 0.0f));
        projector->SetTMLocalToWorld(matrix);
    }
}
