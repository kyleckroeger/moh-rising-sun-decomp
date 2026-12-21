// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"

extern "C" void *DWI_alloc(const char *, unsigned int, int);
inline void *operator new(unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}
extern CDecalManager *g_pSingleton;

CDecalManager *CDecalManager::GetSingleton() {
    if (!g_pSingleton) {
        g_pSingleton = new ("source/gfx/decal.cpp:98") CDecalManager;
        g_pSingleton->Init();
    }
    return g_pSingleton;
}
void CDecalManager::ResetSingleton() {
    if (g_pSingleton) {
        delete g_pSingleton;
        g_pSingleton = 0;
    }
}
