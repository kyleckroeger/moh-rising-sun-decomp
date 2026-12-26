// AI-assisted reconstruction of source/system/EAGLLoader.cpp; see docs/research/loader-resolution.md.
#pragma implementation "EAGLLoader.h"
#include "profile.h"
#include "CRC.h"
#include <map>
#include <string>
#include "DwiNew.h"
#include "EAGLInitMap.h"
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"
#include "ShapeFile.h"
#include "TARExtension.h"

using namespace EAGL;

void *TLT_LoadFileFromLevelBigFile(const char *, int *);
void *TLT_LoadFileNormal(const char *, int *, int);

extern const char *SHAPE_SYMBOLPREFIX; // "shape_". In this file's .data, behind failed_shape.

namespace {
struct Compare : public _STL::binary_function<_STL::string, _STL::string, bool> {
    bool operator()(const _STL::string &a, const _STL::string &b) const { return a.compare(b) < 0; }
};
typedef _STL::map<_STL::string, EALA::EAGLLoader *, Compare> FilenameMap;
typedef _STL::map<const void *, EALA::EAGLLoader *> PointerMap;

static EAGLInitMap *g_pEAGLInitMap = 0;
extern unsigned char failed_shape[16464]; // The texture drawn for a missing one: artwork, so not in the source.
static FilenameMap g_mapByFilename;
static PointerMap g_mapByPointer;
static Constructor oldTARConstructor;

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

// This 88-byte record is replaced in place by the runtime TAR.
struct StoredTAR {
    unsigned int unknown00;
    char code[4];
    unsigned char unknown08[20];
    GCClampMode u, v;
    FilterMode filter;
    unsigned char unknown28[48];
};
typedef char StoredTarSize[sizeof(StoredTAR) == sizeof(TAR) ? 1 : -1];

static inline const SHAPE *MissingShape() {
    return ((ShapeFile *)failed_shape)->Shape(0);
}

static void TARConstructor(void *data, DynamicLoader *loader, const char *symbol) {
    if (strncmp(symbol, "moh_tar", 7)) {
        oldTARConstructor(data, loader, symbol);
        return;
    }

    StoredTAR *source = (StoredTAR *)data;
    StoredTAR saved = *source;
    char name[24];
    strcpy(name, "shape_");
    name[6] = source->code[0];
    name[7] = source->code[1];
    name[8] = source->code[2];
    name[9] = source->code[3];
    name[10] = 0;

    bool found;
    void *address = EAGLResolveSymbol(name, found);
    if (!found)
        address = DynamicLoader::gSymbolPool.Search(name, found);
    if (!found) {
        void *shape = 0;
        loader->GetAddr(DynamicLoader::ShapeType, name, shape);
        address = shape;
    }
    TAR *tar = (TAR *)data;
    if (address)
        new (tar) TAR((const SHAPE *)address);
    else
        new (tar) TAR(MissingShape());
    tar->GetShape();
    tar->extension.SetClampModeU(saved.u);
    tar->extension.SetClampModeV(saved.v);
    tar->SetFilterMode(saved.filter);
}

} // namespace

void EALA::EAGLLoader::Shutdown() {
    g_mapByFilename.clear();
    g_mapByPointer.clear();
}

namespace EALA {
EAGLLoader::EAGLLoader(void *data, unsigned int size, bool owns, void *relocations, const char *shapes)
    : ownsData(owns) {
    dynamicLoader = new ("source/system/EAGLLoader.cpp:677") DynamicLoader(data, size, relocations, true, EAGLResolveSymbol);
    if (dynamicLoader) {
        char name[16];
        strcpy(name, SHAPE_SYMBOLPREFIX);
        EAGLInitMap initMap;
        g_pEAGLInitMap = &initMap;

        DynamicLoader::Symbol symbol;
        int index = 0;
        while (dynamicLoader->GetNextSymbol("EAGL::TAR", index, symbol)) {
            if (symbol.data && !strncmp(symbol.name, "moh_tar", 7)) {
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

EAGLLoader::~EAGLLoader() {
    void *data = dynamicLoader->GetElfData();
    delete dynamicLoader;
    dynamicLoader = 0;
    if (ownsData)
        delete (char *)data;

    {
        FilenameMap::iterator it = g_mapByFilename.begin();
        FilenameMap::iterator end = g_mapByFilename.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                g_mapByFilename.erase(it);
                return;
            }
        }
    }
    {
        PointerMap::iterator it = g_mapByPointer.begin();
        PointerMap::iterator end = g_mapByPointer.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                g_mapByPointer.erase(it);
                return;
            }
        }
    }
}

Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromFile(const char *name, bool inLevel) {
    if (inLevel) {
        int size;
        void *data = TLT_LoadFileFromLevelBigFile(name, &size);
        if (data) {
            PointerMap::iterator found = g_mapByPointer.find(data);
            if (found != g_mapByPointer.end())
                return found->second;
            EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:844")
                EAGLLoader(data, size, false, 0, 0);
            if (loader) {
                g_mapByPointer[data] = loader;
                return loader;
            }
        }
    } else {
        FilenameMap::iterator found = g_mapByFilename.find(name);
        if (found != g_mapByFilename.end())
            return found->second;
        int size;
        void *data = TLT_LoadFileNormal(name, &size, 0);
        if (data) {
            EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:886")
                EAGLLoader(data, size, true, 0, 0);
            if (loader) {
                g_mapByFilename[name] = loader;
                return loader;
            }
        }
    }
    return 0;
}

Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromMemory(void *data, unsigned int size, const char *name) {
    PointerMap::iterator found = g_mapByPointer.find(data);
    if (found != g_mapByPointer.end())
        return found->second;
    EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:919")
        EAGLLoader(data, size, false, 0, name);
    if (loader) {
        g_mapByPointer[data] = loader;
        return loader;
    }
    return 0;
}

Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromMemory(void *data, unsigned int size,
                                                       void *relocations, const char *shapes) {
    PointerMap::iterator found = g_mapByPointer.find(data);
    if (found != g_mapByPointer.end())
        return found->second;
    EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:950")
        EAGLLoader(data, size, false, relocations, shapes);
    if (loader) {
        g_mapByPointer[data] = loader;
        return loader;
    }
    return 0;
}
} // namespace EALA
