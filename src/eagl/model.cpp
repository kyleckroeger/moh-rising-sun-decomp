// EAGL's models: textures, drawing, dynamic models and the table of variables. See docs/Rendering.md.
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "EAGLModelShapes.h"
#include "EAShape.h"
#include <string.h>

extern "C" char *SHAPE_name(const char *, int, char *);

using namespace EAGL;
using namespace EAGLInternal;

namespace EAGLInternal {
void ModelSetScale(const COORD4 &, const COORD4 &);
}

namespace EAGL {
const int Model::DEFAULT_BASE_VERBOSITY;
VerbosityControl Model::sVerbosityControl(DEFAULT_BASE_VERBOSITY);
}

namespace EAGLInternal {
int CurrentVariation = 0;
}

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

Model::TARList Model::GetTARList(const char *name) const {
    TARList result;
    if (name) {
        ModelShape_iterator it = FirstShape(this), end = LastShape(this);
        for (; it != end; AdvanceShapeRecord(it.record)) {
            if (strcmp((*it).name, name) == 0) {
                result = *it;
                return result;
            }
        }
    }
    return result;
}
}

namespace EAGLInternal {
void ModelConstructor(void *data, DynamicLoader *, const char *) {
    Model *model = (Model *)data;
    model->lastFrame = RenderContext::gCurrentFrameNumber - 5;
    model->Optimize();
}

void ModelDestructor(void *data) {
    ((Model *)data)->CheckIfSafeToDelete();
}
}

void Model::Optimize() {
    DrawWord *p = commands;
    if (p++->count)
        return;
    if (!groupCount) {
        int n = p++->count;
        int index = 0;
        while (n--)
            (p++)->primitive->Optimize(index++);
    } else {
        for (int i = 0; i < groupCount; ++i) {
            int index = 0;
            int n = p++->count;
            while (n--)
                (p++)->primitive->Optimize(index++);
        }
    }
}

void Model::Draw(const MATRIX4& matrix) {
    if (!enabled)
        return;
    ViewPort* view = Device::Get()->GetCurrentContext()->GetCurrentViewPort();
    if (view->GetEnableModelSphereCull()) {
        COORD3 v;
        v.x = boundCenter.x;
        v.y = boundCenter.y;
        v.z = boundCenter.z;
        COORD3 center;
        center.x = v.x * matrix.m[0][0] + v.y * matrix.m[1][0] + v.z * matrix.m[2][0] + matrix.m[3][0];
        center.y = v.x * matrix.m[0][1] + v.y * matrix.m[1][1] + v.z * matrix.m[2][1] + matrix.m[3][1];
        center.z = v.x * matrix.m[0][2] + v.y * matrix.m[1][2] + v.z * matrix.m[2][2] + matrix.m[3][2];
        if (!view->IsSphereInView(center, boundRadius))
            return;
    }
    lastFrame = RenderContext::gCurrentFrameNumber;
    gGlobalModelMatrix = matrix;
    Transform t;
    t.BuildMatrix(&gGlobalViewProjectionMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4*)&t;
    t.BuildMatrix(&gGlobalViewMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4*)&t;
    if (patches)
        Patch(patches);
    CurrentVariation = variation;
    ModelSetScale(scale, translation);
    if (RenderContextExtension::GetDebugTokenEnable())
        RenderContextExtension::SendDebugToken();
    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    if (commands) {
        if (!groupCount) {
            DrawWord* p = commands + 1;
            int n = p++->count;
            while (n--) {
                GeoPrim* prim = p++->primitive;
                prim->method->draw(prim);
            }
        } else {
            DrawWord* p = commands + 1;
            for (int i = 0; i < groupCount; ++i) {
                int n = p++->count;
                if (Visible(i)) {
                    while (n--) {
                        GeoPrim* prim = p++->primitive;
                        prim->method->draw(prim);
                    }
                } else {
                    p += n;
                }
            }
        }
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
    // The three lists use the parent, child and composed matrices respectively.
    if ((unsigned int)inherited | (unsigned int)independent | (unsigned int)relative) {
        Model* m;
        for (m = inherited; m; m = m->next)
            m->Draw(matrix);
        for (m = independent; m; m = m->next)
            m->Draw(m->transform);
        for (m = relative; m; m = m->next) {
            t = *(Transform*)&m->transform;
            t.PrependMatrix(&matrix);
            m->Draw(*(MATRIX4*)&t);
        }
    }
}

void Model::Patch(Variation *data) {
    if (data && data->count > 0) {
        int n = data->count;
        Variation::Word *e = data->words;
        while (n--) {
            unsigned int *address = e++->target;
            *address = e++->value;
        }
    }
}

// Stand-ins for functions that the linker dropped. Their numbers and names stand here in the pool; the uses are guesses.
void DynamicModel::UnknownIdentity(float *out) {
    float unknown[2] = {1.0f, 0.0f};
    out[0] = unknown[0];
    out[1] = unknown[1];
}

const char *DynamicModel::UnknownDisplayList() {
    return "DisplayList";
}

DynamicModel::DynamicModel()
    : unknown_40(0), capacity(0), count(0), primitives(0), arrays(0) {
    transform.m[0][0] = 1.0f;
    transform.m[0][1] = 0.0f;
    transform.m[0][2] = 0.0f;
    transform.m[0][3] = 0.0f;
    transform.m[1][0] = 0.0f;
    transform.m[1][1] = 1.0f;
    transform.m[1][2] = 0.0f;
    transform.m[1][3] = 0.0f;
    transform.m[2][0] = 0.0f;
    transform.m[2][1] = 0.0f;
    transform.m[2][2] = 1.0f;
    transform.m[2][3] = 0.0f;
    transform.m[3][0] = 0.0f;
    transform.m[3][1] = 0.0f;
    transform.m[3][2] = 0.0f;
    transform.m[3][3] = 1.0f;
}

DynamicModel::~DynamicModel() {
    if (primitives)
        EAGLFree(primitives, capacity * sizeof(GeoPrim*));
    primitives = 0;
    if (arrays) {
        for (int i = 0; i < count; ++i) {
            delete arrays[i];
            arrays[i] = 0;
        }
        EAGLFree(arrays, capacity * sizeof(DrawArray*));
    }
    arrays = 0;
}

void DynamicModel::SetModelMatrix(const MATRIX4& matrix) {
    transform = matrix;
}

int DynamicModel::AddGeoPrim(GeoPrim* primitive) {
    if (count >= capacity) {
        int oldCapacity = capacity;
        if (capacity < 16)
            capacity = 16;
        else
            capacity *= 2;
        GeoPrim** newPrimitives =
            (GeoPrim**)EAGLMalloc(capacity * sizeof(GeoPrim*), "Dynamic Model Geoprim list");
        for (int i = 0; i < count; ++i)
            newPrimitives[i] = primitives[i];
        if (primitives)
            EAGLFree(primitives, oldCapacity * sizeof(GeoPrim*));
        primitives = newPrimitives;

        // Stand-in for code that was compiled out. This label stands in the pool between the two that are used.
        if (0)
            EAGLMalloc(capacity * sizeof(DrawArray *), "Dynamic Model DrawArray list");
        DrawArray** newArrays =
            (DrawArray**)EAGLMalloc(capacity * sizeof(DrawArray*), "Dynamic Model Draw Array list");
        memset(newArrays, 0, capacity * sizeof(DrawArray*));
        for (int j = 0; j < count; ++j)
            newArrays[j] = arrays[j];
        if (arrays)
            EAGLFree(arrays, oldCapacity * sizeof(DrawArray*));
        arrays = newArrays;
    }
    primitives[count++] = primitive;
    return count - 1;
}

void DynamicModel::Draw() {
    gGlobalModelMatrix = transform;
    Transform t;
    t.BuildMatrix(&gGlobalViewProjectionMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4*)&t;
    t.BuildMatrix(&gGlobalViewMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4*)&t;
    CurrentVariation = 0;
    if (RenderContextExtension::GetDebugTokenEnable())
        RenderContextExtension::SendDebugToken();
    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    for (int i = 0; i < count; ++i) {
        if (arrays[i]) {
            arrays[i]->SetLocalMatrix(transform);
            arrays[i]->Draw(arrays[i]->unknown_34);
        } else {
            primitives[i]->method->draw(primitives[i]);
        }
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
}

const char *DynamicModel::UnknownDrawName() {
    return "Dynamic Model Draw";
}

// The conversions of an unsigned and of a signed number to a float.
float DynamicModel::UnknownUnsigned(unsigned int value) {
    return value;
}

float DynamicModel::UnknownSigned(int value) {
    return value;
}


namespace EAGL {
Model::VariableTable::Iterator Model::VariableTable::find_first(const char *prefix) const {
    Iterator it(variables);
    for (;;) {
        const Iterator &stop = Iterator(variables + count);
        if (it.variable == stop.variable) {
            break;
        }
        const char *name = it.variable->name;
        if (!strncmp(prefix, name, strlen(prefix))) {
            return it;
        }
        it.variable++;
    }
    return it;
}

Model::VariableTable::Iterator Model::VariableTable::find_end(const char *prefix) const {
    Iterator it = end(), before = begin() - 1;
    for (;;) {
        it = it - 1;
        if (it.variable == before.variable)
            break;
        const char *name = (*it).name;
        if (!strncmp(prefix, name, strlen(prefix))) {
            it = it + 1;
            return it;
        }
    }
    return end();
}

bool Model::Variable::IsModifiable() const {
    return (flags & 3) != 0;
}
}

inline void Model::CheckIfSafeToDelete() {
    if (RenderContext::gCurrentFrameNumber - lastFrame <= 1)
        RenderContextExtension::WaitForDrawsToComplete();
}
