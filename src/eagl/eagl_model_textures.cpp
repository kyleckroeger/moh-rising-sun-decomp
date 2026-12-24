// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModelShapes.h"
#include "TARExtension.h"
#include <string.h>

#include "EAShape.h"
extern "C" char *SHAPE_name(const char *, int, char *);

namespace EAGL {
static inline const SHAPE *FindShape(const char *file, const char *wanted) {
    int count = ((const int *)file)[2];
    for (int i = 0; i < count; ++i) {
        const SHAPE *shape = (const SHAPE *)(file + ((const int *)file)[5 + i * 2]);
        char shortName[5];
        char *name = const_cast<char *>(SHAPE_longname(shape));
        if (!name || strlen(name) > 4) {
            SHAPE_name(file, i, shortName);
            // The original scans the last four bytes backwards using unsigned addresses.
            unsigned int end = (unsigned int)(shortName + 3);
            while (end >= (unsigned int)shortName && *(char *)end == ' ') {
                *(char *)end-- = 0;
            }
            name = shortName;
        }
        name[4] = 0;
        if (strcmp(wanted, name) == 0) {
            return shape;
        }
    }
    return 0;
}

static inline TAR *Current(const Model::ModelShape::TAR_iterator &tar, char **const &items) {
    int offset = tar.mask->GetBit(tar.index) ? tar.stride : 0;
    return reinterpret_cast<TAR *>(items[tar.index] + offset);
}

static inline bool NotAtEnd(const Model::ModelShape::TAR_iterator &tar,
                            const Model::ModelShape::TAR_iterator &other, char **const &items) {
    TAR *left = tar.index >= tar.count ? (TAR *)tar.items : Current(tar, items);
    return left != other.current();
}

static inline void Next(Model::ModelShape::TAR_iterator &tar) {
    ++tar.index;
}

void Model::SetTextures(const char *file) {
    ModelShape_iterator it = FirstShape(this), last = LastShape(this);
    for (; it != last; AdvanceShapeRecord(it.record)) {
        const char *wanted = (*it).name;
        const SHAPE *match = 0;
        if (file) {
            match = FindShape(file, wanted);
        }
        ModelShape::TAR_iterator tar = (*it).begin();
        // The item table is read through the same iterator slot after each variation test.
        char **const &items = tar.items;
        for (; NotAtEnd(tar, (*it).end(), items); Next(tar)) {
            TAR *target = Current(tar, items);
            if (match) {
                target->SwapShape(match);
            } else if (!file) {
                target->SwapShape(0);
            }
        }
    }
}
} // namespace EAGL
