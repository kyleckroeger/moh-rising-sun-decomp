// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "GlareManager.h"

void CGlareResource::Init(LevelFileContentsStruct_ *file) {
    resource = (CGlareLevelResource *)file;
    float disabledEnd = 0.0f;
    float near = resource->records->fadeStart->real, far = resource->records->fadeEnd->real;
    if (near != 0.0f || far != disabledEnd) {
        if (!(near >= 0.0f)) {
            resource->records->fadeStart->real = __builtin_fabsf(near);
        }
        // Compare against the original signed distance even after correcting the stored value.
        if (!(far > near) && near != 0.0f) {
            resource->records->fadeEnd->real = __builtin_fabsf(near) + 1.0f;
        }
    }

    float inner = resource->records->coneInner->real, outer = resource->records->coneOuter->real;
    if (inner != 0.0f || outer != disabledEnd) {
        if (inner < 0.0f || !(inner < 90.0f)) {
            inner = resource->records->coneInner->real = 0.0f;
        }
        if (!(outer > inner)) {
            outer = resource->records->coneOuter->real = inner + 30.0f;
        }
        resource->records->coneInner->real = cosf(inner * 0.017453294f);
        resource->records->coneOuter->real = cosf(outer * 0.017453294f);
    }

    int size;
    bool result;
    char *data = (char *)TLT_LoadFromRepository(resource->records->texture->text, &size, &result);
    tar.SwapShape((const SHAPE *)(data + ((int *)data)[5]));
    tar.SetClampMode((EAGL::ClampMode)0);
}

#endif
