#pragma implementation "StaticMesh.h"
// staticmesh.cpp: CStaticMesh, the mesh of the static, hierarchy and animated objects, and CStaticAnimMesh, a mesh
// with one image per frame. The unit is the whole file. A mesh image is read in place: Init walks it with a
// Serialize stream, loads its two EAGL models and binds its animated textures and matrices. Draw queues a command
// per model, the second sorted by its distance from the camera, and DrawMesh runs one. See
// docs/research/static-mesh-init.md.
//
// The symbols name the classes, the methods and the statics. Member names and the static helpers are inferred.
#include "profile.h"
#include <string.h>
#include <map>
#include <vector>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "SerializeInput.h"
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"
#include "EAGLModelShapes.h"
#include "EAGLTransform.h"
#include "TARExtension.h"
#include "AnimShape.h"
#include "MaterialAnim.h"
#include "StaticMesh.h"
#include "AnimObject.h"
#include "Camera.h"
#include "Light.h"
#include "Toilet.h"
#include "ToiletExtension.h"
#include "MeshMaterialVariables.h"

extern "C" int sprintf(char *, const char *, ...);

extern "C" char *SHAPE_name(void *, int, char *);
char *TLT_GetRelocationTable(int);
unsigned int GetFrameCount();


typedef _STL::vector<AnimShape> ShapeVector;
typedef _STL::map<StaticMesh *, ShapeVector> MeshShapeMap;

static const char *SHAPE_SYMBOLPREFIX = "shape_";
static float g_NearClip = 0.0f;
static CScreen *g_pScreen = 0;
bool CStaticMesh::m_shapesRegistered = false;
void *CStaticMesh::m_pSingleFrameTextures = 0;
static MeshShapeMap g_animShapesMap;

void CStaticMesh::Init(void *newMesh, bool load) {
    mesh = (StaticMesh *)newMesh;
    animShapes = 0;
    drawModes[0] = -1;
    drawModes[1] = -1;
    if (load)
        Init();
    else
        InitAnimatedTexturesOnly();
}

// Inferred: one 128-byte aligned block in the stream; the size is rounded up to the alignment.
struct MeshBlock {
    void *pointer;
    void *data;
    unsigned int size;
    unsigned int align;
    MeshBlock(void *&pointer, unsigned int size, unsigned int alignment) : pointer(&pointer), data(pointer), size(size) {
        align = alignment;
        this->size = RoundUp(this->size, align);
    }
};

static inline void ReadBlock(Serialize::Any &stream, void *&data, unsigned int size) {
    MeshBlock block(data, size, 128);
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}

static inline void ReadMaterial(Serialize::Any &stream, MaterialAnim *&slot) {
    if (stream.serialize_ptr(&slot, slot)) {
        stream.start(slot, sizeof(MaterialAnim), 4);
        MaterialAnim &m = *(MaterialAnim *)slot;
        stream << m.unknown00[0] << m.unknown00[1] << m.unknown00[2] << m.unknown00[3];
        stream << m.updateFrame << m.bindings << m.part << m.group << m.index << m.count;
        for (int j = 0; j < m.count; ++j) {
            unsigned int *words = m.entries[j].words;
            stream << words[0] << words[1] << words[2] << words[3] << words[4] << words[5] << words[6];
        }
        stream.finish(slot);
    }
}

static inline void ReadMaterials(Serialize::Any &stream, MaterialAnimList *&list) {
    if (!stream.serialize_ptr(&list, list))
        return;
    stream.start(list, 4 + 4 * list->count, 4);
    MaterialAnimList &table = *list;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        ReadMaterial(stream, table.anims[i]);
    }
    stream.finish(list);
}

static inline void ReadRow(Serialize::Any &stream, CMatrixRow &row) {
    stream << row.x << row.y << row.z << row.w;
}

static inline StaticMesh *ReadMesh(Serialize::In &stream) {
    Serialize::In::Ranges ranges;
    stream.ranges = &ranges;
    StaticMesh *image = (StaticMesh *)stream.base;
    stream.start(image, 80 + image->nodeCount * sizeof(StaticMesh::Node), 4);
    stream << image->unknown00 << image->size << image->nodeCount << image->shapeBytes;
    ReadBlock(stream, (void *&)image->shapes, image->shapeBytes);
    for (int i = 0; i < 2; ++i) {
        stream << image->blocks[i].size;
        ReadBlock(stream, image->blocks[i].data, image->blocks[i].size);
        stream << image->relocation[i];
    }
    stream << image->unknown3c;
    ReadMaterials(stream, image->materialAnims);
    for (int i = 0; i < image->nodeCount; ++i) {
        StaticMesh::Node &node = image->nodes[i];
        ReadRow(stream, node.matrix.row[0]);
        ReadRow(stream, node.matrix.row[1]);
        ReadRow(stream, node.matrix.row[2]);
        ReadRow(stream, node.matrix.row[3]);
        stream << node.id << node.unknown44;
    }
    stream.finish(image);
    stream.ranges = 0;
    return image;
}

static inline void FindVariable(EAGL::Model::VariableTable *table, const char *name, void *&value) {
    EAGL::Model::VariableTable::Iterator it = table->find_first(name);
    EAGL::Model::VariableTable::Iterator end = table->end();
    if (it.variable != end.variable) {
        EAGL::Model::Variable *variable = it.variable;
        void *data;
        bool found;
        if (variable->IsModifiable()) {
            data = variable->data;
            found = true;
        } else {
            data = 0;
            found = false;
        }
        if (found)
            value = data;
    }
}
static inline void FindMatrix(EAGL::Model *model, const char *name, void *&matrix) {
    FindVariable(&model->variableTable, name, matrix);
}

// Inferred: fetches one of the two models.
static inline EAGL::Model *MeshModel(StaticMesh *image, int part) {
    EAGL::Model **models = image->models;
    return models[part];
}

static inline int TextureCount(const EAGL::Model::TARList &list) {
    return list.count;
}

void CStaticMesh::Init() {
    RegisterAllTextures();
    Serialize::In stream((char *)mesh, mesh->size);
    mesh = ReadMesh(stream);
    if (mesh->shapeBytes > 0) {
        animShapes = &g_animShapesMap[mesh];
        char *name = (char *)mesh->shapes;
        int count = *(int *)name;
        name += sizeof(int);
        for (int i = 0; i < count; ++i) {
            AnimShape shape(*(ShapeFile *)TLT_LoadFileFromLevelBigFile(name, 0));
            animShapes->push_back(shape);
            name += strlen(name) + 1;
        }
    }
    char key[16];
    strcpy(key, SHAPE_SYMBOLPREFIX);
    // The original expects a valid list here even when the name block was absent.
    for (unsigned int i = 0; i < animShapes->size(); ++i) {
        SHAPE_name((*animShapes)[i].shapeFile, 0, key + 6);
        key[10] = 0;
        bool found;
        EAGL::DynamicLoader::GetRegisteredVar(key, found);
        if (found)
            EAGL::DynamicLoader::UnRegisterVar(key);
    }
    for (int i = 0; i < 2; ++i) {
        drawModes[i] = -1; // Invalidate the cached drawing mode for each part.
        if (mesh->blocks[i].data) {
            void *relocations = TLT_GetRelocationTable(mesh->relocation[i]);
            {
                EALA::Resource::Pointer<EALA::EAGLLoader> loader = EALA::EAGLLoader::LoadFromMemory(
                    mesh->blocks[i].data, mesh->blocks[i].size, relocations,
                    (const char *)m_pSingleFrameTextures);
                mesh->loaders[i] = loader;
            }
            EAGL::DynamicLoader::Symbol symbol;
            int iterator = 0;
            if (mesh->loaders[i]->dynamicLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType,
                                                                            iterator, symbol))
                mesh->models[i] = (EAGL::Model *)symbol.data;
            mesh->loaders[i]->dynamicLoader->Release();
        } else {
            mesh->models[i] = 0;
        }
    }
    if (animShapes) {
        for (AnimShape *shape = animShapes->begin();
             shape != animShapes->end(); ++shape) {
            for (int part = 0; part < 2; ++part) {
                EAGL::Model **models = mesh->models;
                EAGL::Model *model = models[part];
                if (model) {
                    EAGL::Model::TARList list = model->GetTARList(shape->name);
                    for (int i = 0; i < TextureCount(list); ++i)
                        shape->RegisterTAR(list[i]);
                }
            }
        }
    }
    if (mesh->materialAnims) {
        for (int i = 0; i < mesh->materialAnims->count; ++i) {
            MaterialAnim *material = mesh->materialAnims->anims[i];
            material->bindings = new ("source/staticmesh/staticmesh.cpp:333") _STL::vector<void *>;
            int part = material->part;
            char buffer[512];
            char *name = buffer;
            sprintf(name, "MOHMatrix::%s::MatAnim%d", MeshModel(mesh, part)->GroupName(material->group),
                    material->index);
            void *matrix = 0;
            FindMatrix(MeshModel(mesh, part), name, matrix);
            (mesh->materialAnims->anims[i])->bindings->push_back(matrix);
        }
    }
    StaticMesh::Node *node = mesh->nodes;
    for (int i = 0; i < mesh->nodeCount; ++i, ++node)
        node->matrix.Orthonormalize();
}

void CStaticMesh::InitAnimatedTexturesOnly() {
    MeshShapeMap::iterator it = g_animShapesMap.find(mesh);
    if (it != g_animShapesMap.end()) {
        animShapes = &it->second;
    }
}
static inline void LoadSingleFrameTextures(void *&textures) {
    textures = TLT_LoadFileFromLevelBigFile("single_frame_textures.gsh", 0);
}

static inline char *LoadShapeFile(TLT_FindExtData &f) {
    return (char *)TLT_LoadFileFromLevelBigFile(f.name, 0);
}
static inline bool NextShapeFile(TLT_FindExtData &f) {
    return TLT_FindNextExtension(f);
}
static inline bool FirstShapeFile(TLT_FindExtData &f) {
    return TLT_FindFirstExtension(f, ".gsh");
}
void CStaticMesh::RegisterAllTextures() {
    if (m_shapesRegistered) {
        return;
    }
    LoadSingleFrameTextures(m_pSingleFrameTextures);
    TLT_FindExtData files;
    bool foundFile = FirstShapeFile(files);
    if (foundFile) {
        char symbol[16];
        strcpy(symbol, SHAPE_SYMBOLPREFIX);
        while (foundFile) {
            char *file = LoadShapeFile(files);
            SHAPE_name(file, 0, symbol + 6);
            symbol[10] = 0;
            bool found;
            EAGL::DynamicLoader::GetRegisteredVar(symbol, found);
            if (!found) {
                EAGL::DynamicLoader::RegisterVar(symbol, file + ((int *)file)[5]);
            }
            foundFile = NextShapeFile(files);
        }
    }
    m_shapesRegistered = true;
}

void CStaticMesh::UnRegisterAllTextures() {
    g_animShapesMap.clear();
    TLT_FindExtData files;
    bool foundFile = FirstShapeFile(files);
    if (foundFile) {
        char symbol[16];
        strcpy(symbol, SHAPE_SYMBOLPREFIX);
        while (foundFile) {
            char *file = LoadShapeFile(files);
            SHAPE_name(file, 0, symbol + 6);
            symbol[10] = 0;
            bool found;
            EAGL::DynamicLoader::GetRegisteredVar(symbol, found);
            if (found) {
                EAGL::DynamicLoader::UnRegisterVar(symbol);
            }
            foundFile = NextShapeFile(files);
        }
    }
    m_pSingleFrameTextures = 0;
    m_shapesRegistered = false;
}

void CStaticMesh::SetAllShapesClamped() {
    for (int i = 0; i < 2; i++) {
        EAGL::Model *model = mesh->models[i];
        if (!model) {
            continue;
        }
        EAGL::Model::ModelShape_iterator it = EAGL::FirstShape(model), end = EAGL::LastShape(model);
        for (; it != end; EAGL::AdvanceShapeRecord(it.record)) {
            EAGL::Model::TARList list = *it;
            for (EAGL::Model::ModelShape::TAR_iterator t = list.begin(), last = list.end(); t != last;
                 ++t.index) {
                int offset = t.mask->GetBit(t.index) ? t.stride : 0;
                reinterpret_cast<EAGL::TAR *>(t.items[t.index] + offset)->SetClampMode(EAGL::CM_CLAMP);
            }
        }
    }
}

CStaticMesh::CStaticMesh(StaticMesh *newMesh, bool load) {
    mesh = newMesh;
    lighting = true;
    fogging = true;
    animShapes = 0;
    drawModes[0] = -1;
    drawModes[1] = -1;
    if (load)
        Init();
    else
        InitAnimatedTexturesOnly();
}

CStaticMesh::~CStaticMesh() {
    if (mesh) {
        if (mesh->materialAnims) {
            for (int i = 0; i < mesh->materialAnims->count; ++i) {
                MaterialAnim *anim = mesh->materialAnims->anims[i];
                delete anim->bindings;
                anim->bindings = 0;
            }
        }
        for (int i = 0; i < 2; i++) {
            mesh->loaders[i] = 0;
        }
    }
}

void CStaticMesh::InitClass(CScreen *screen) {
    static bool bReady = false; // Never set.
    if (!bReady) {
        g_pScreen = screen;
    }
    g_animShapesMap.clear();
}

void CStaticMesh::GetCenter(CVector3 &center) const {
    const StaticMesh *m = mesh;
    if (m->part0) {
        const StaticMeshPart *part = m->part0;
        center.x = part->center[0];
        center.y = part->center[1];
        center.z = part->center[2];
    } else if (m->part1) {
        const StaticMeshPart *part = m->part1;
        center.x = part->center[0];
        center.y = part->center[1];
        center.z = part->center[2];
    }
}

static const float kLimit = 3.402823466e+38F;
template <class T> T min(T, T);
template <class T> T max(T, T);

void CStaticMesh::GetBasis(CVector3 &right, CVector3 &up, CVector3 &front) const {
    struct Bounds {
        float x, y, z, padding;
    };
    // Missing parts supply neutral extrema for the union of the two boxes.
    Bounds min0, max0, min1, max1;
    if (mesh->part0) {
        const StaticMeshPart *part = mesh->part0;
        Bounds &firstMinimum = min0;
        firstMinimum.x = part->boxMin.x;
        firstMinimum.y = part->boxMin.y;
        firstMinimum.z = part->boxMin.z;
        max0.x = part->boxMax.x;
        max0.y = part->boxMax.y;
        max0.z = part->boxMax.z;
    } else {
        min0.x = kLimit;
        min0.y = kLimit;
        min0.z = kLimit;
        max0.x = -kLimit;
        max0.y = -kLimit;
        max0.z = -kLimit;
    }
    if (mesh->part1) {
        const StaticMeshPart *part = mesh->part1;
        min1.x = part->boxMin.x;
        min1.y = part->boxMin.y;
        min1.z = part->boxMin.z;
        max1.x = part->boxMax.x;
        max1.y = part->boxMax.y;
        max1.z = part->boxMax.z;
    } else {
        min1.x = kLimit;
        min1.y = kLimit;
        min1.z = kLimit;
        max1.x = -kLimit;
        max1.y = -kLimit;
        max1.z = -kLimit;
    }
    CVector3 low, high;
    low.x = min(min0.x, min1.x);
    low.y = min(min0.y, min1.y);
    low.z = min(min0.z, min1.z);
    high.x = max(max0.x, max1.x);
    high.y = max(max0.y, max1.y);
    high.z = max(max0.z, max1.z);
    right.Zero();
    up.Zero();
    front.Zero();
    CVector3 half((high.x - low.x) * 0.5f, (high.y - low.y) * 0.5f, (high.z - low.z) * 0.5f);
    right.x = half.x;
    up.y = half.y;
    front.z = half.z;
}

void CStaticMesh::Update(float elapsed) {
    if (animShapes) {
        unsigned int frame = GetFrameCount();
        for (AnimShape *shape = animShapes->begin(); shape != animShapes->end(); shape++) {
            if (shape->updateFrame != frame) {
                shape->Update(elapsed);
                shape->updateFrame = frame;
            }
        }
    }
    if (mesh->materialAnims) {
        unsigned int frame = GetFrameCount();
        for (int i = 0; i < mesh->materialAnims->count; i++) {
            MaterialAnim *anim = mesh->materialAnims->anims[i];
            if (anim->updateFrame != frame) {
                anim->Update(elapsed);
                anim->updateFrame = frame;
            }
        }
    }
}

void CStaticMesh::RebindAnimatedTextures() {
    if (animShapes) {
        for (AnimShape *shape = animShapes->begin(); shape != animShapes->end(); shape++)
            shape->RebindTARs();
    }
}

static inline void GetSphereCenter(COORD3 &center, const StaticMeshPart &part) {
    center.x = part.center[0];
    center.y = part.center[1];
    center.z = part.center[2];
}

// The depth of a point in view space.
static inline float ViewDepth(const COORD3 &point, const MATRIX4 *matrix) {
    EAGL::Transform transform;
    transform.BuildMatrix(matrix);
    COORD3 out;
    transform.TransformPoint(point, out);
    return out.z;
}

void CStaticMesh::Draw(CDrawContext &context, int, unsigned int, ERenderBins bin0, ERenderBins bin1) {
    int mode = 3;
    RebindAnimatedTextures();
    g_NearClip = context.camera->nearClip;
    if (lighting)
        mode = 4;
    if (mesh->part0) {
        DrawCommand command;
        command.sortKey = (int)mesh->part0;
        command.secondKey = (unsigned int)this;
        command.execute = DrawMesh;
        command.parameters[2] = (void *)context.drawArgument;
        command.parameters[3] = 0;
        command.parameters[0] = this;
        command.parameters[1] = (void *)mode;
        context.AddCommand(bin0, command);
    }
    StaticMeshPart *part = mesh->part1;
    if (part) {
        COORD3 center;
        GetSphereCenter(center, *part);
        float distance = ViewDepth(center, (const MATRIX4 *)&context.modelView);
        distance *= distance;
        const float limit = 1000000.0f;
        if (!(distance <= limit))
            distance = limit;
        distance *= 256.0f;
        DrawCommand command;
        command.execute = DrawMesh;
        command.parameters[0] = this;
        command.sortKey = (int)distance;
        command.parameters[1] = (void *)mode;
        command.parameters[2] = (void *)context.drawArgument;
        command.parameters[3] = (void *)1;
        context.AddCommand(bin1, command);
    }
}

void CStaticMesh::DrawMesh(CDrawContext &context, void **parameters) {
    CStaticMesh *self = (CStaticMesh *)parameters[0];
    int index = (int)parameters[3];
    IMovingSceneNode *node = (IMovingSceneNode *)parameters[2];
    EAGL::Model *model = self->mesh->models[index];
    const MATRIX4 *matrix = (const MATRIX4 *)context.modelView;
    if (node) {
        BPDLightVolume *volume = node->GetLightVolume();
        CLight::SetLightBlock(volume, &context, ((CAnimObject *)node)->FadeValue());
    }
    int mode = (int)parameters[1];
    if (mode != self->drawModes[index]) {
        self->drawModes[index] = mode;
        EAGL::Model::VariableTable *table = &model->variableTable;
        EAGL::Model::VariableTable::Iterator it = table->find_first("ComputationIndex::ComputationIndex");
        EAGL::Model::VariableTable::Iterator end = table->find_end("ComputationIndex::ComputationIndex");
        for (EAGL::Model::Variable *variable = it.variable; variable != end.variable; variable++) {
            short value = mode;
            short *data = 0;
            bool modifiable;
            if (variable->IsModifiable()) {
                data = (short *)variable->data;
                modifiable = true;
            } else
                modifiable = false;
            if (modifiable)
                *data = value;
        }
    }
    model->Draw(*matrix);
}

unsigned int CStaticMesh::IsDrawEnabled() const {
    return 1;
}

int CStaticMesh::IsVisible(CDrawContext &context) const {
    bool visible = false;
    if (mesh) {
        StaticMeshPart *part = mesh->part0;
        if (part) {
            COORD3 center;
            GetSphereCenter(center, *part);
            bool hit = context.IsSphereInView(*(const CVector3 *)&center, part->radius) != 0;
            visible = hit;
        }
        if (mesh) {
            part = mesh->part1;
            if (part) {
                COORD3 center;
                GetSphereCenter(center, *part);
                visible = (visible != 0) | (context.IsSphereInView(*(const CVector3 *)&center, part->radius) != 0);
            }
        }
    }
    return visible;
}

CStaticAnimMesh::~CStaticAnimMesh() {
    for (int frame = 0; frame < numFrames; ++frame)
        delete frames[frame];
    delete[] frames;
}

void CStaticAnimMesh::Draw(CDrawContext &context, int a, unsigned int b, ERenderBins c, ERenderBins d) {
    SetFrame(a);
    CStaticMesh::Draw(context, a, b, c, d);
    SetFrame(0);
}

void CStaticAnimMesh::Init(int frameCount, int ticks) {
    ticksPerFrame = ticks;
    numFrames = frameCount;
    frames = (StaticMesh **)DWI_alloc("source/staticmesh/staticmesh.cpp:890", frameCount * 4, 0x400);
    for (int i = 0; i < numFrames; i++)
        frames[i] = 0;
}

void CStaticAnimMesh::Init(int frame, void *newMesh, bool load) {
    mesh = (StaticMesh *)newMesh;
    animShapes = 0;
    if (load)
        CStaticMesh::Init();
    else
        InitAnimatedTexturesOnly();
    frames[frame] = mesh;
    mesh = frames[0];
}

int CStaticAnimMesh::GetNumFrames() const {
    return numFrames;
}

int CStaticAnimMesh::GetTicksPerFrame() const {
    return ticksPerFrame;
}
