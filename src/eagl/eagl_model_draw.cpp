// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"
#include "EAGLModel.h"

using namespace EAGL;
using namespace EAGLInternal;

namespace EAGLInternal {
void ModelSetScale(const COORD4&, const COORD4&);
}

void Model::Draw(const MATRIX4& matrix) {
    if (!enabled)
        return;
    ViewPort* view = Device::Get()->GetCurrentContext()->GetCurrentViewPort();
    if (view->GetEnableModelSphereCull()) {
        COORD3 v;
        v.x = boundCenter.x;
        v.y = boundCenter.y;
        v.z = boundCenter.z;
        COORD3 center;
        center.x = v.x * matrix.m[0][0] + v.y * matrix.m[1][0] + v.z * matrix.m[2][0] + matrix.m[3][0];
        center.y = v.x * matrix.m[0][1] + v.y * matrix.m[1][1] + v.z * matrix.m[2][1] + matrix.m[3][1];
        center.z = v.x * matrix.m[0][2] + v.y * matrix.m[1][2] + v.z * matrix.m[2][2] + matrix.m[3][2];
        if (!view->IsSphereInView(center, boundRadius))
            return;
    }
    lastFrame = RenderContext::gCurrentFrameNumber;
    gGlobalModelMatrix = matrix;
    Transform t;
    t.BuildMatrix(&gGlobalViewProjectionMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4*)&t;
    t.BuildMatrix(&gGlobalViewMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4*)&t;
    if (patches)
        Patch(patches);
    CurrentVariation = variation;
    ModelSetScale(scale, translation);
    if (RenderContextExtension::GetDebugTokenEnable())
        RenderContextExtension::SendDebugToken();
    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    if (commands) {
        if (!groupCount) {
            DrawWord* p = commands + 1;
            int n = p++->count;
            while (n--) {
                GeoPrim* prim = p++->primitive;
                prim->method->draw(prim);
            }
        } else {
            DrawWord* p = commands + 1;
            for (int i = 0; i < groupCount; ++i) {
                int n = p++->count;
                if (Visible(i)) {
                    while (n--) {
                        GeoPrim* prim = p++->primitive;
                        prim->method->draw(prim);
                    }
                } else {
                    p += n;
                }
            }
        }
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
    // The three lists use the parent, child and composed matrices respectively.
    if ((unsigned int)inherited | (unsigned int)independent | (unsigned int)relative) {
        Model* m;
        for (m = inherited; m; m = m->next)
            m->Draw(matrix);
        for (m = independent; m; m = m->next)
            m->Draw(m->transform);
        for (m = relative; m; m = m->next) {
            t = *(Transform*)&m->transform;
            t.PrependMatrix(&matrix);
            m->Draw(*(MATRIX4*)&t);
        }
    }
}
