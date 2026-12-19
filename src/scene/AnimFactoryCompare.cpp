// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "AnimFactoryDefinition.h"

static int CompareObjectDefinitions(const void *lhs, const void *rhs) {
    int a = (int)((const CAnimObjDef *)lhs)->id;
    int b = (int)((const CAnimObjDef *)rhs)->id;
    if (a < b)
        return -1;
    return a > b;
}
