// AI-assisted GR8E69 reconstruction. See docs/research/static-mesh-init.md.
#ifdef DECOMP_COMPARE
#include "profile.h"
#include <string.h>
#include "StaticMeshShapes.h"
#include "SerializeInput.h"
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"
#include "EAGLModel.h"
#include "Toilet.h"

extern "C" int sprintf(char *, const char *, ...);
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" char *SHAPE_name(void *, int, char *);
extern const char *SHAPE_SYMBOLPREFIX;
char *TLT_GetRelocationTable(int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

// These are views of fields used by Init, including its variable-length tails.
struct MeshMaterial {
    unsigned int unknown00[4];
    unsigned int updateFrame;
    _STL::vector<void *> *bindings;
    int part, group, index, count;
    struct Entry {
        unsigned int words[7];
    } entries[1];
};

struct MeshImage {
    unsigned int unknown00, size;
    struct ShapeNames {
        int count;
        char names[1];
    } *shapes;
    int shapeBytes;
    struct Block {
        void *data;
        unsigned int size;
    } blocks[2];
    EAGL::Model *models[2];
    EALA::Resource::Pointer<EALA::EAGLLoader> loaders[2];
    int nodeCount; // +0x30
    int relocation[2], unknown3c;
    MaterialAnimList *materials;
    unsigned int unknown44[3];
    struct Node {
        CMatrix matrix;
        unsigned int id, unknown44, unknown48, unknown4c;
    } nodes[1];
};

typedef char CheckMeshHeaderAndFirstNode[sizeof(MeshImage) == 160 ? 1 : -1];
typedef char CheckMeshMaterial[sizeof(MeshMaterial) == 68 ? 1 : -1];
typedef char CheckMeshShape[sizeof(AnimShape) == 60 ? 1 : -1];

static inline MeshImage *Image(StaticMesh *mesh) {
    return reinterpret_cast<MeshImage *>(mesh);
}

static inline ShapeVector *Shapes(AnimShapeList *list) {
    return reinterpret_cast<ShapeVector *>(list);
}

static inline void ReadBlock(Serialize::Any &stream, const SerializedBlock &block) {
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}

static inline void ReadMaterials(Serialize::Any &stream, MaterialAnimList *&list) {
    if (!stream.serialize_ptr(&list, list))
        return;
    stream.start(list, 4 + 4 * list->count, 4);
    MaterialAnimList &table = *list;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        MaterialAnim *&slot = table.anims[i];
        if (stream.serialize_ptr(&slot, slot)) {
            stream.start(slot, sizeof(MeshMaterial), 4);
            MeshMaterial &m = *(MeshMaterial *)slot;
            stream << m.unknown00[0] << m.unknown00[1] << m.unknown00[2] << m.unknown00[3];
            stream << m.updateFrame << m.bindings << m.part << m.group << m.index << m.count;
            for (int j = 0; j < m.count; ++j) {
                unsigned int *words = m.entries[j].words;
                stream << words[0] << words[1] << words[2] << words[3] << words[4] << words[5] << words[6];
            }
            stream.finish(slot);
        }
    }
    stream.finish(list);
}

static inline void ReadRow(Serialize::Any &stream, CMatrixRow &row) {
    stream << row.x << row.y << row.z << row.w;
}

static inline MeshImage *ReadMesh(Serialize::In &stream) {
    Serialize::In::Ranges ranges;
    stream.ranges = &ranges;
    MeshImage *image = (MeshImage *)stream.base;
    stream.start(image, 80 + image->nodeCount * sizeof(MeshImage::Node), 4);
    stream << image->unknown00 << image->size << image->nodeCount << image->shapeBytes;
    ReadBlock(stream, SerializedBlock(&image->shapes, image->shapes, image->shapeBytes, 128));
    for (int i = 0; i < 2; ++i) {
        stream << image->blocks[i].size;
        ReadBlock(stream, SerializedBlock(&image->blocks[i].data, image->blocks[i].data,
                                          image->blocks[i].size, 128));
        stream << image->relocation[i];
    }
    stream << image->unknown3c;
    ReadMaterials(stream, image->materials);
    for (int i = 0; i < image->nodeCount; ++i) {
        MeshImage::Node &node = image->nodes[i];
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

void CStaticMesh::Init() {
    RegisterAllTextures();
    Serialize::In stream((char *)mesh, Image(mesh)->size);
    mesh = (StaticMesh *)ReadMesh(stream);
    if (Image(mesh)->shapeBytes > 0) {
        animShapes = (AnimShapeList *)&g_animShapesMap[mesh];
        MeshImage::ShapeNames *files = Image(mesh)->shapes;
        int count = files->count;
        char *name = files->names;
        for (int i = 0; i < count; ++i) {
            AnimShape shape(*(ShapeFile *)TLT_LoadFileFromLevelBigFile(name, 0));
            Shapes(animShapes)->push_back(shape);
            name += strlen(name) + 1;
        }
    }
    char key[16];
    strcpy(key, SHAPE_SYMBOLPREFIX);
    // The original expects a valid list here even when the name block was absent.
    for (unsigned int i = 0; i < Shapes(animShapes)->size(); ++i) {
        SHAPE_name((*Shapes(animShapes))[i].shapeFile, 0, key + 6);
        key[10] = 0;
        bool found;
        EAGL::DynamicLoader::GetRegisteredVar(key, found);
        if (found)
            EAGL::DynamicLoader::UnRegisterVar(key);
    }
    for (int i = 0; i < 2; ++i) {
        drawModes[i] = -1; // Invalidate the cached drawing mode for each part.
        if (Image(mesh)->blocks[i].data) {
            void *relocations = TLT_GetRelocationTable(Image(mesh)->relocation[i]);
            MeshImage::Block &block = Image(mesh)->blocks[i];
            Image(mesh)->loaders[i] = EALA::EAGLLoader::LoadFromMemory(
                block.data, block.size, relocations,
                (const char *)m_pSingleFrameTextures);
            EAGL::DynamicLoader::Symbol symbol;
            int iterator = 0;
            if (Image(mesh)->loaders[i]->dynamicLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType,
                                                                            iterator, symbol))
                Image(mesh)->models[i] = (EAGL::Model *)symbol.data;
            Image(mesh)->loaders[i]->dynamicLoader->Release();
        } else {
            Image(mesh)->models[i] = 0;
        }
    }
    if (animShapes) {
        for (AnimShape *shape = Shapes(animShapes)->begin();
             shape != Shapes(animShapes)->end(); ++shape) {
            for (int part = 0; part < 2; ++part) {
                EAGL::Model **models = Image(mesh)->models;
                EAGL::Model *model = models[part];
                if (model) {
                    EAGL::Model::TARList list = model->GetTARList(shape->name);
                    for (int i = 0; i < list.count; ++i)
                        shape->RegisterTAR(list[i]);
                }
            }
        }
    }
    if (mesh->materialAnims) {
        for (int i = 0; i < mesh->materialAnims->count; ++i) {
            MeshMaterial *material = (MeshMaterial *)mesh->materialAnims->anims[i];
            material->bindings = new ("source/staticmesh/staticmesh.cpp:333") _STL::vector<void *>;
            int part = material->part;
            char name[512];
            sprintf(name, "MOHMatrix::%s::MatAnim%d", Image(mesh)->models[part]->GroupName(material->group),
                    material->index);
            void *matrix = 0;
            FindMatrix(Image(mesh)->models[part], name, matrix);
            ((MeshMaterial *)mesh->materialAnims->anims[i])->bindings->push_back(matrix);
        }
    }
    MeshImage::Node *node = Image(mesh)->nodes;
    for (int i = 0; i < Image(mesh)->nodeCount; ++i, ++node)
        node->matrix.Orthonormalize();
}
#endif
