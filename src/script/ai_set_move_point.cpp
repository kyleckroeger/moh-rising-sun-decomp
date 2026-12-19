// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "AITargeting.h"
#include "CMatrix.h"
#include "TriggerObject.h"

void SetMovePoint(EMovePointType, ISceneNode *, CVector3 &, float);

static inline CMatrix *InitMatrix(CMatrix *m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return m;
}

static inline void GetFront(TriggerObject *trigger, CVector3 &point) {
    CMatrix matrix;
    CMatrix *m = InitMatrix(&matrix);
    trigger->GetMatrix(*m);
    point = matrix.GetFront();
}

static inline void Transform(CVector3 &vout, const CVector3 &v, const CMatrix &m) {
    vout.Set(v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x,
             v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y,
             v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z);
}

static inline void Offset(CVector3 &out, const CVector3 &p, const CMatrix &m, float amount) {
    CVector3 tmp;
    Transform(tmp, p, m);
    CVector3 v(tmp);
    out.Set(v.x * amount, v.y * amount, v.z * amount);
}

void BIFunc_AISetMovePoint(int **stack, void *object) {
    CVector3 point;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int found = 0;
    switch (type) {
    case 1:
    case 2:
        ((ISceneNode *)object)->GetAIObject()->targeting.GetTargetGuessPosition(point);
        found = 1;
        break;
    case 3: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target && target->gameObject && target->gameObject->GetSceneNode()) {
            target->gameObject->GetSceneNode()->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 4:
    case 5: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target) {
            target->nativeObject->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 6: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        GetFront(target->nativeObject, point);
        CVector3 position;
        target->nativeObject->GetPosition(position);
        point -= position;
        found = 1;
        break;
    }
    case 7: {
        ISceneNode *node = (ISceneNode *)*(*stack - (count - 2));
        node->GetPosition(point);
        found = 1;
        break;
    }
    case 10: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target) {
            target->nativeObject->GetPosition(point);
            CMatrix matrix;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            target->nativeObject->GetMatrix(matrix);
            CVector3 offset(0.0f, -1.0f, 0.0f);
            CVector3 scaled;
            Offset(scaled, offset, matrix, 1.5f);
            point += scaled;
            found = 1;
        }
        break;
    }
    case 11:
        point = *(CVector3 *)*(*stack - (count - 2));
        found = 1;
        break;
    }
    float arrival = *(float *)(*stack - (count - 3));
    if (found) {
        SetMovePoint((EMovePointType)type, (ISceneNode *)object, point, arrival);
    } else {
        ((ISceneNode *)object)->GetPosition(point);
        SetMovePoint(MovePointType3, (ISceneNode *)object, point, arrival);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}

void BIFunc_Soldier_AISetMovePoint(int **stack, void *) {
    CVector3 point;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int found = 0;
    switch (type) {
    case 1:
    case 2:
        soldier->gameObject->GetSceneNode()->GetAIObject()->targeting.GetTargetGuessPosition(point);
        found = 1;
        break;
    case 3: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->gameObject->GetSceneNode()->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 4:
    case 5: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->nativeObject->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 6: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        GetFront(target->nativeObject, point);
        CVector3 position;
        target->nativeObject->GetPosition(position);
        point -= position;
        found = 1;
        break;
    }
    case 7: {
        ISceneNode *node = (ISceneNode *)*(*stack - (count - 3));
        node->GetPosition(point);
        found = 1;
        break;
    }
    case 10: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->nativeObject->GetPosition(point);
            CMatrix matrix;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            target->nativeObject->GetMatrix(matrix);
            CVector3 offset(0.0f, -1.0f, 0.0f);
            CVector3 scaled;
            Offset(scaled, offset, matrix, 1.5f);
            point += scaled;
            found = 1;
        }
        break;
    }
    case 11:
        point = *(CVector3 *)*(*stack - (count - 3));
        found = 1;
        break;
    }
    // The soldier form dispatches even when the point was not filled in.
    SetMovePoint((EMovePointType)type, soldier->gameObject->GetSceneNode(), point,
                 *(float *)(*stack - (count - 4)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}
