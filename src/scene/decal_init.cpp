// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"

void DebugMsg(const char *, ...);
enum TextureAllocator { DecalTexture };
inline void *operator new(unsigned int size, TextureAllocator) {
    return EAGLInternal::EAGLMalloc(size, 0);
}

void CDecalManager::Init() {
    renderer.Init();
    EAGL::GeoPrimState *state = renderer.GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestMethod(EAGL::ATM_GREATER);
    state->extension.SetZWritesEnable(false);

    for (LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)34, 0); resource;
         resource = TLT_FindNextResourceByType((TLTResourceID)34, resource)) {
        const char *name = (const char *)resource->data[1]->value;
        char *file = (char *)TLT_LoadFileFromLevelBigFile(name, 0);
        resource->data[6]->scalar *= 0.017453294f;
        sets.push_back(DecalSet(allocator));
        DecalSet &set = sets.back();
        if (file) {
            const SHAPE *shape = (const SHAPE *)(file + ((int *)file)[5]);
            set.texture = new (DecalTexture) EAGL::TAR(shape);
            set.texture->SetClampMode((EAGL::ClampMode)0);
        } else {
            DebugMsg("WARNING: Cannot find decal texture \"%s\".\n", name);
            set.texture = 0;
        }
        set.resource = resource;
    }
    g_scene.Add(*this, 0);
}
