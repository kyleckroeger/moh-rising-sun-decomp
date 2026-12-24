// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "GlareManager.h"

void CGlareResource::Init(LevelFileContentsStruct_ *file) {
    resource = (CGlareLevelResource *)file;
    // ProDG uses a separate zero for the fade and cone checks. The local
    // register name reproduces the fade operand without extending its lifetime.
    register float fadeZero __asm__("fr11") = 0.0f;
    float near = resource->records->fadeStart->real;
    float far = resource->records->fadeEnd->real;
    if (near != fadeZero || far != fadeZero) {
        if (!(near >= fadeZero)) {
            resource->records->fadeStart->real = __builtin_fabsf(near);
        }
        // Compare against the original signed distance even after correcting the stored value.
        if (!(far > near) && near != fadeZero) {
            resource->records->fadeEnd->real = __builtin_fabsf(near) + 1.0f;
        }
    }

    float inner = resource->records->coneInner->real;
    float outer = resource->records->coneOuter->real;
    if (inner != 0.0f || outer != 0.0f) {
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
