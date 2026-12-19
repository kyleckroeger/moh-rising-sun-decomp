// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "Projector.h"
#include "MatrixProduct.h"

extern CMatrix g_MOH3TextureProjector;

static inline void InitMatrix(CMatrix& m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    m.GetSlot(0);
}

void CProjector::StateSetup() {
    CMatrix view;
    InitMatrix(view);
    CVector3 right = localToWorld.GetRight();
    CVector3 front = localToWorld.GetFront();
    CVector3 up = localToWorld.GetUp();
    CVector3 pos = localToWorld.GetPos();
    // Texture projection uses right, up, front axis order.
    CVector3 v(right.x, up.x, front.x);
    view.SetRight(v);
    v.Set(right.y, up.y, front.y);
    v.w = 1.0f;
    view.SetFront(v);
    v.Set(right.z, up.z, front.z);
    v.w = 1.0f;
    view.SetUp(v);
    v.Set(-(right.x * pos.x + right.y * pos.y + right.z * pos.z),
          -(up.x * pos.x + up.y * pos.y + up.z * pos.z),
          -(front.x * pos.x + front.y * pos.y + front.z * pos.z));
    v.w = 1.0f;
    view.SetPos(v);

    MultiplyRows(g_MOH3TextureProjector.row, view, projection);
    CMatrix bias;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    bias.BuildTrans(CVector3(0.5f, 0.5f, 0.0f));
    CMatrix::s_TempMat = g_MOH3TextureProjector;
    g_MOH3TextureProjector.Multiply(CMatrix::s_TempMat, bias);
}
