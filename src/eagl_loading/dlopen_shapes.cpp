// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "EAGLDynamicLoader.h"
#include <string.h>
#include <ctype.h>
#include "ShapeFile.h"

using namespace EAGL;

void DynamicLoader::RegisterShapes(char *base) {
    char key[16];
    const char *prefix = "shape_";
    strcpy(key, prefix);
    ShapeFile *file = (ShapeFile *)base;
    int count = file->count;
    for (int i = 0; i < count; ++i) {
        SHAPE *shape = file->Shape(i);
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
    ShapeFile *file = (ShapeFile *)base;
    for (int i = 0; i < file->count; ++i) {
        SHAPE_name(base, i, key + 6);
        key[10] = 0;
        // Unlike registration, removal pads the short key with spaces.
        for (int j = 9; !key[j] || isspace(key[j]); --j)
            key[j] = ' ';
        bool found;
        SHAPE *shape = file->Shape(i);
        void *symbol = gSymbolPool.Search(key, found);
        if (found && symbol == shape)
            gSymbolPool.RemoveSymbol(key);
    }
}
