// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "EAGLInitMap.h"
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"
#include <string.h>

using namespace EAGL;

extern "C" char *SHAPE_name(void *, int, char *);
extern const char *SHAPE_SYMBOLPREFIX;
static const char tarPrefix[] __attribute__((section(".rodata.prefix"), aligned(4))) = "moh_tar";


extern Constructor oldTARConstructor __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.oldTARConstructor");
extern void *EAGLResolveSymbol(const char *, bool &)
    __asm__("EAGLResolveSymbol__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPCcRb");
extern void TARConstructor(void *, DynamicLoader *, const char *)
    __asm__("TARConstructor__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPvPQ24EAGL13DynamicLoaderPCc");

namespace EALA {
EAGLLoader::EAGLLoader(void *data, unsigned int size, bool owns, void *relocations, const char *shapes)
    : ownsData(owns) {
    dynamicLoader = new DynamicLoader(data, size, relocations, true, EAGLResolveSymbol);
    if (dynamicLoader) {
        char name[16];
        strcpy(name, SHAPE_SYMBOLPREFIX);
        EAGLInitMap initMap;
        g_pEAGLInitMap = &initMap;

        DynamicLoader::Symbol symbol;
        int index = 0;
        while (dynamicLoader->GetNextSymbol("EAGL::TAR", index, symbol)) {
            if (symbol.data && !strncmp(symbol.name, tarPrefix, 7)) {
                unsigned prefix = hashPart(0, "RUNTIME_ALLOC::");
                int hash = hashKey(symbol.name, prefix);
                g_pEAGLInitMap->insert(hash, symbol.data);
            }
        }
        if (shapes) {
            const int *directory = (const int *)shapes;
            int count = directory[2];
            for (int i = 0; i < count; ++i) {
                SHAPE_name((void *)shapes, i, name + 6);
                name[10] = 0;
                const char *shape = shapes + directory[5 + 2 * i];
                int hash = hashKey(name);
                g_pEAGLInitMap->insert(hash, shape);
            }
        }

        oldTARConstructor = DynamicLoader::gConsPool.FindConstructor("EAGL::TAR");
        Destructor destroy = DynamicLoader::gConsPool.FindDestructor("EAGL::TAR");
        DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
        DynamicLoader::gConsPool.AddType("EAGL::TAR", TARConstructor, destroy);
        dynamicLoader->Resolve();
        DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
        DynamicLoader::gConsPool.AddType("EAGL::TAR", oldTARConstructor, destroy);
        g_pEAGLInitMap = 0;
    } else if (ownsData) {
        ::operator delete(data);
    }
}
} // namespace EALA
