// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Volume.h"

extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
extern "C" float sqrtf(float);

static inline void Transform(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void Direction(CVector3 &result, const CVector3 &to, const CVector3 &from) {
    result.x = to.x - from.x;
    result.y = to.y - from.y;
    result.z = to.z - from.z;
    float length = sqrtf(result.LengthSquared());
    if (length)
        result *= 1.0f / length;
}

static inline ISceneNode *Other(const CCollision &collision, CStaticObject *self) {
    return (ISceneNode *)(collision.first != self ? collision.first : collision.second);
}

void CStaticObject::OnCollision(const CCollision &collision) {
    const float wallLimit = 0.642f;
    AttemptCollisionDamage(collision);
    if (pathState > 1) {
        scriptMoveStep = 0.0f;
        scriptRotateStep = 0.0f;
        scriptScaleStep = 0.0f;
        scriptTargetOrientation = orientation;
        if (!Other(collision, this)->AsBullet()) {
            transform.SetPos(pathPosition);
            pathSpeed = pathPreviousSpeed = 0.0f;
        }
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        ISceneNode *player = (ISceneNode *)Other(collision, this)->AsPlayerObject();
        int stop = 1;
        if (player && collision.contacts && !ScriptScaling()) {
            CMatrix tmp;
            CMatrix &matrix = tmp;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            CVector3 previous, contact;
            contact = collision.contacts->position;
            matrix.FastInverse(transform);
            ::Transform(previous, matrix, contact);
            orientation.GetMatrix(matrix);
            matrix.SetPos(pathPosition);
            ::Transform(previous, matrix, previous);
            CVector3 position, fromPlayer, fromPrevious;
            player->GetPosition(position);
            Direction(fromPlayer, contact, position);
            Direction(fromPrevious, contact, previous);
            float dot = fromPlayer.x * fromPrevious.x;
            dot += fromPlayer.y * fromPrevious.y;
            dot += fromPlayer.z * fromPrevious.z;
            if (!(dot <= 0.0f))
                stop = 0;
        }
        if (stop) {
            flags.attached = 1;
            scriptMoveStep = 0.0f;
            scriptRotateStep = 0.0f;
            scriptScaleStep = 0.0f;
            scriptTargetOrientation = orientation;
            orientation.GetMatrix(transform);
            transform.SetPos(pathPosition);
            CMatrix scaleMatrix;
            CMatrix &scale = scaleMatrix;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            scale.BuildScale(scriptScaleBase);
            CMatrix::s_TempMat = transform;
            transform.Multiply(scale, CMatrix::s_TempMat);
        }
    } else if (flags.motionPlaying) {
        scriptMoveStep = 0.0f;
        scriptRotateStep = 0.0f;
        scriptScaleStep = 0.0f;
        scriptTargetOrientation = orientation;
        velocity.Zero();
        motionResetOrientation.SetFromMatrix(transform);
    }
    ISceneNode *other = Other(collision, this);
    if (other->AsStaticObject() || other->AsHierObject() || other->AsWorldObject()) {
        BSObjectTriggerEvent(script, 171, (void *)&collision, 0, true);
        for (SClsnContact *hit = collision.contacts; hit; hit = hit->next) {
            if (!(__builtin_fabsf(hit->normal.z) >= wallLimit))
                BSObjectTriggerEvent(script, 142, (void *)&collision, 0, true);
        }
    }
}
