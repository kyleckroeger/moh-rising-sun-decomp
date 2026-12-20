// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLModelShapes.h"
#include "TARExtension.h"
#include <string.h>

#include "EAShape.h"
extern "C" char *SHAPE_name(const char *, int, char *);

namespace EAGL {
void Model::SetTextures(const char *file) {
    ModelShape_iterator it(shapeDirectory, variation), last = shapeEnd();
    for (; it != last; ++it) {
        const char *wanted = (*it).name;
        const SHAPE *match = 0;
        if (file) {
            int count = ((const int *)file)[2];
            for (int i = 0; i < count; ++i) {
                const SHAPE *shape = (const SHAPE *)(file + ((const int *)file)[5 + i * 2]);
                char shortName[5];
                char *name = const_cast<char *>(SHAPE_longname(shape));
                if (!name || strlen(name) > 4) {
                    SHAPE_name(file, i, shortName);
                    char *end = shortName + 4;
                    while (end != shortName && end[-1] == ' ')
                        *--end = 0;
                    name = shortName;
                }
                name[4] = 0;
                if (strcmp(wanted, name) == 0) {
                    match = shape;
                    break;
                }
            }
        }
        for (ModelShape::TAR_iterator tar = (*it).begin(); tar != (*it).end(); ++tar.index) {
            TAR *target = tar.current();
            if (match)
                target->SwapShape(match);
            else if (!file)
                target->SwapShape(0);
        }
    }
}
}
#endif
