// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "EAGLDynamicLoader.h"
#include <string.h>
#include <ctype.h>

using namespace EAGL;

extern "C" const char *SHAPE_longname(void *);
extern "C" void SHAPE_name(char *, int, char *);

// Only the count, entry stride and relative offsets are known here.
struct ShapeDirectory {
    unsigned int unknown[2];
    int count;
    unsigned int unknown_0c;
    struct Entry {
        char unknown[4];
        int offset;
    };
};

void DynamicLoader::RegisterShapes(char *base) {
    char key[16];
    const char *prefix = "shape_";
    strcpy(key, prefix);
    ShapeDirectory *dir = (ShapeDirectory *)base;
    int count = dir->count;
    // The directory header occupies the first two eight-byte slots.
    for (int i = 0; i < count; ++i) {
        void *shape = base + ((ShapeDirectory::Entry *)base)[i + 2].offset;
        const char *name = SHAPE_longname(shape);
        if (!name || strlen(name) > 4) {
            SHAPE_name(base, i, key + 6);
            for (char *p = key + 9; p >= key && *p == ' '; --p)
                *p = 0;
        } else {
            strncpy(key + 6, name, 4);
        }
        key[10] = 0;
        bool found;
        gSymbolPool.Search(key, found);
        if (!found)
            gSymbolPool.AddSymbol(key, shape);
    }
}

void DynamicLoader::UnRegisterShapes(char *base) {
    char key[24];
    strcpy(key, "shape_");
    key[10] = 0;
    ShapeDirectory *dir = (ShapeDirectory *)base;
    for (int i = 0; i < dir->count; ++i) {
        SHAPE_name(base, i, key + 6);
        key[10] = 0;
        // Unlike registration, removal pads the short key with spaces.
        for (int j = 9; !key[j] || isspace(key[j]); --j)
            key[j] = ' ';
        bool found;
        void *shape = base + ((ShapeDirectory::Entry *)base)[i + 2].offset;
        void *symbol = gSymbolPool.Search(key, found);
        if (found && symbol == shape)
            gSymbolPool.RemoveSymbol(key);
    }
}
