// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "EAGLInitMap.h"

static void *EAGLResolveSymbol(const char *, bool &)
    __asm__("EAGLResolveSymbol__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPCcRb");
static void *EAGLResolveSymbol(const char *name, bool &found) {
    void *data = 0;
    found = false;
    if (g_pEAGLInitMap && name) {
        int hash = hashKey(name);
        EAGLInitMap::iterator it = g_pEAGLInitMap->find(hash);
        if (it != g_pEAGLInitMap->end()) {
            found = true;
            data = (void *)it.entry->data;
            // The original probes the next equal key but still returns the first match.
            const bool duplicate = ++it != g_pEAGLInitMap->end();
            (void)duplicate;
        }
    }
    return data;
}
