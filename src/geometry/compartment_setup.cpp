// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "AnimShapeSetup.h"
#include "SerializeInput.h"
#include "EAGLDynamicLoader.h"
#include "EAGLLoader.h"
#include "CompartmentStorage.h"
#include "CompartmentGeometry.h"
#include "CompartmentInstanceData.h"
#include "CompartmentSymbols.h"
#include "LevelAllocationScope.h"
#include "Endian.h"
#include "Toilet.h"
#include <stdlib.h>

extern CCompartment g_GlobalCpt;
extern const char *SHAPE_SYMBOLPREFIX;
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
extern int _GetGeomRangeEnd(const PrimerTable &, int);

struct CompartmentMaterials {
    struct Material {
        unsigned int unknown00[4], updateFrame;
        _STL::vector<void *> *bindings;
        int model, firstGroup, index, count;
        struct Entry {
            unsigned int words[7];
        } entries[1];
    };
    int count;
    Material *entries[1];
};

struct CompartmentSwap {
    unsigned int name;
    char group[40];
    int model, shapeIndex;
};

typedef char CheckCompartmentHeader[sizeof(CPTHeader) == 84 ? 1 : -1];
typedef char CheckInstanceRecord[sizeof(InstanceDef) == 96 ? 1 : -1];
typedef char CheckMaterialSize[sizeof(CompartmentMaterials::Material) == 68 ? 1 : -1];
typedef char CheckAnimatedShape[sizeof(AnimShape) == 60 ? 1 : -1];

// Inferred: one 128-byte aligned block in the stream; the size is rounded up to the alignment.
struct FileBlock {
    void *pointer;
    void *data;
    unsigned int size;
    unsigned int align;
    FileBlock(void *&pointer, unsigned int size, unsigned int alignment) : pointer(&pointer), data(pointer), size(size) {
        align = alignment;
        this->size = RoundUp(this->size, align);
    }
};

static inline void ReadBlock(Serialize::Any &stream, void *&data, unsigned int size) {
    FileBlock block(data, size, 128);
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}

// Inferred: the file tables are padded to whole words.
static inline unsigned int PadSize(const unsigned int &size, const unsigned int &align) {
    unsigned int padded = size + align - 1;
    return padded - padded % align;
}

static inline Serialize::Any &operator<<(Serialize::Any &stream, CompartmentModelData *&files) {
    if (!stream.serialize_ptr(&files, files))
        return stream;
    stream.start(files, PadSize(sizeof(CompartmentModelData) + (files->count - 1) * sizeof(CompartmentModelData::Entry), 4), 4);
    CompartmentModelData &table = *files;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        CompartmentModelData::Entry &entry = table.entries[i];
        stream << entry.size;
        ReadBlock(stream, entry.data, entry.size);
    }
    stream.finish(files);
    return stream;
}

static inline void ReadMaterial(Serialize::Any &stream, CompartmentMaterials::Material *&slot) {
    if (stream.serialize_ptr(&slot, slot)) {
        stream.start(slot, sizeof(*slot), 4);
        CompartmentMaterials::Material &m = *slot;
        stream << m.unknown00[0] << m.unknown00[1] << m.unknown00[2] << m.unknown00[3];
        stream << m.updateFrame << m.bindings << m.model << m.firstGroup << m.index << m.count;
        for (int j = 0; j < m.count; ++j) {
            unsigned int *words = m.entries[j].words;
            stream << words[0] << words[1] << words[2] << words[3] << words[4] << words[5] << words[6];
        }
        stream.finish(slot);
    }
}

static inline Serialize::Any &operator<<(Serialize::Any &stream, CompartmentMaterials *&materials) {
    if (!stream.serialize_ptr(&materials, materials))
        return stream;
    stream.start(materials, 4 + 4 * materials->count, 4);
    CompartmentMaterials &table = *materials;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        ReadMaterial(stream, table.entries[i]);
    }
    stream.finish(materials);
    return stream;
}

static inline void ReadInstance(Serialize::Any &stream, InstanceDef *&slot) {
    if (stream.serialize_ptr(&slot, slot)) {
        stream.start(slot, sizeof(InstanceDef), 4);
        InstanceDef &def = *slot;
        stream << def.models;
        stream << def.variationCount << def.type;
        for (int j = 0; j < def.variationCount; ++j) {
            InstanceDef::Variation &v = def.variations[j];
            unsigned int *m = v.matrix;
            stream << m[0] << m[1] << m[2] << m[3];
            stream << m[4] << m[5] << m[6] << m[7];
            stream << m[8] << m[9] << m[10] << m[11];
            stream << m[12] << m[13] << m[14] << m[15];
            stream << v.extra[0] << v.extra[1];
        }
        stream.finish(slot);
    }
}

static inline Serialize::Any &operator<<(Serialize::Any &stream, CompartmentInstanceTable *&instances) {
    if (!stream.serialize_ptr(&instances, instances))
        return stream;
    stream.start(instances, 4 + 4 * instances->count, 4);
    CompartmentInstanceTable &table = *instances;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        ReadInstance(stream, table.entries[i]);
    }
    stream.finish(instances);
    return stream;
}

static inline Serialize::Any &operator<<(Serialize::Any &stream, PrimerTable *&primers) {
    if (!stream.serialize_ptr(&primers, primers))
        return stream;
    // The stream reserves 20 bytes per range but visits pairs of consecutive words.
    stream.start(primers, 12 + 20 * primers->count, 4);
    PrimerTable &table = *primers;
    stream << table.unknown00 << table.count << table.end;
    for (int i = 0; i < table.count; ++i)
        stream << table.ranges[i].unknown00 << table.ranges[i].start;
    stream.finish(primers);
    return stream;
}

// Inferred: visits every part of the compartment file and returns its header.
static inline CPTHeader *ReadCompartment(Serialize::In &stream) {
    Serialize::In::Ranges ranges;
    stream.ranges = &ranges;
    CPTHeader *header = (CPTHeader *)stream.base;
    stream.start(header, sizeof(CPTHeader), 4);
    stream << header->unknown00;
    stream << header->size;
    stream << header->textureSize;
    ReadBlock(stream, (void *&)header->textures, header->textureSize);
    stream << header->unknown10 << header->animated;
    stream << header->unknown18 << header->registered;
    stream << header->unknown20 << header->swaps;
    stream << header->unknown28 << header->models;
    stream << header->unknown38 << header->materials;
    stream << header->unknown30 << header->instances;
    stream << header->unknown40;
    stream << header->primers[0];
    stream << header->primers[1];
    stream << header->root;
    stream << header->detailOffset;
    stream.finish(header);
    stream.ranges = 0;
    return header;
}

typedef _STL::vector<AnimShape> ShapeList;

typedef EAGL::Model::VariableTable::Iterator VariableIterator;
static inline bool operator==(const VariableIterator &a, const VariableIterator &b) { return a.variable == b.variable; }

// Inferred: helpers that look up a model variable by name; Init uses them to find texture bindings.
static inline bool GetData(EAGL::Model::Variable *variable, void *&data) {
    if (variable->IsModifiable()) {
        data = variable->data;
        return true;
    }
    return false;
}

static inline void FindVariable(EAGL::Model::VariableTable &table, const char *const &name, void *&value) {
    void *data = 0;
    VariableIterator it = table.find_first(name);
    if (!(it == table.end())) {
        if (GetData(it.variable, data))
            value = data;
    }
}

static inline const char *GroupVariableName(char *text, const char *pattern, const char *group) {
    if (group) {
        sprintf(text, pattern, group);
        pattern = text;
    }
    return pattern;
}

static inline void RegisterGroupTexture(AnimShape &shape, EAGL::Model *model,
                                        const char *pattern, const char *group, void *&value) {
    char text[256];
    value = 0;
    FindVariable(model->variableTable, GroupVariableName(text, pattern, group), value);
    if (value)
        shape.RegisterTAR(*(EAGL::TAR *)value);
}

static inline int TextureCount(const EAGL::Model::TARList &list) {
    return list.count;
}

static inline void RemoveFiles(CompartmentModelData *table) {
    int count = table->count;
    CompartmentModelData::Entry *files = table->entries;
    for (int i = 0; i < count; ++i)
        EAGL::DynamicLoader::UnRegisterShapes((char *)files[i].data);
}

void CCompartment::Init(CRtcFile *file) {
    LevelAllocationScope allocation("CCompartment::Init");
    unsigned int detailSize;
    if (primerTable->detailOffset) {
        detailDatabase = (CDB *)((char *)primerTable + primerTable->detailOffset);
        detailVolume.Init(detailDatabase);
        detailSize = detailDatabase->byteSize;
    } else {
        detailDatabase = 0;
        detailSize = 0;
    }
    Serialize::In stream((char *)primerTable, primerTable->size - detailSize);
    primerTable = ReadCompartment(stream);
    char textureName[16];
    strcpy(textureName, SHAPE_SYMBOLPREFIX);
    if (primerTable->animated) {
        int count = primerTable->animated->count;
        animShapes.reserve(count);
        CompartmentModelData::Entry *files = primerTable->animated->entries;
        for (int i = 0; i < count; ++i) {
            CompartmentModelData::Entry &entry = files[i];
            SHAPE_name(entry.data, 0, textureName + 6);
            textureName[10] = 0;
            ShapeFile *shapes = (ShapeFile *)entry.data;
            SHAPE *first = shapes->Shape(0);
            bool found = false;
            EAGL::DynamicLoader::GetRegisteredVar(textureName, found);
            if (!found)
                EAGL::DynamicLoader::RegisterVar(textureName, first);
            animShapes.push_back(AnimShape(*(ShapeFile *)entry.data));
        }
    }
    if (primerTable->registered) {
        int count = primerTable->registered->count;
        CompartmentModelData::Entry *files = primerTable->registered->entries;
        for (int i = 0; i < count; ++i) {
            SHAPE_name(files[i].data, 0, textureName + 6);
            textureName[10] = 0;
            ShapeFile *shapes = (ShapeFile *)files[i].data;
            SHAPE *first = shapes->Shape(0);
            bool found = false;
            EAGL::DynamicLoader::GetRegisteredVar(textureName, found);
            if (!found)
                EAGL::DynamicLoader::RegisterVar(textureName, first);
        }
    }
    if (primerTable->models) {
        int count = primerTable->models->count;
        models.reserve(count);
        loaders.reserve(count);
        CompartmentModelData::Entry *entries = primerTable->models->entries;
        for (int i = 0; i < count; ++i) {
            CompartmentModelData::Entry &entry = entries[i];
            if (!entry.size)
                continue;
            void *relocations = 0;
            if (file) {
                RelocationTable table;
                table.key = i;
                file->GetRelocationTable(table);
                relocations = table.data;
            }
            loaders.push_back(EALA::EAGLLoader::LoadFromMemory(entry.data, entry.size,
                                                             relocations, primerTable->textures));
            EAGL::DynamicLoader *loader = loaders.back()->dynamicLoader;
            EAGL::DynamicLoader::Symbol symbol;
            int cursor = 0;
            loader->GetNextSymbol(EAGL::DynamicLoader::ModelType, cursor, symbol);
            models.push_back((EAGL::Model *)symbol.data);
            loader->Release();
        }
        InitGeomExt((PartitionNode *)primerTable->root);
    } else if (primerTable->textures) {
        EAGL::DynamicLoader::RegisterShapes((char *)primerTable->textures);
    }
    if (primerTable->instances)
        InitInstances(file);

    if (primerTable->swaps && primerTable->registered) {
        int count = primerTable->swaps->count;
        int registeredCount = primerTable->registered->count;
        CompartmentModelData::Entry *registered = primerTable->registered->entries;
        swapShapes.reserve(count);
        CompartmentModelData::Entry *entries = primerTable->swaps->entries;
        for (int i = 0; i < count; ++i) {
            CompartmentSwap *swap = (CompartmentSwap *)entries[i].data;
            ShapeFile *source = 0;
            bool found = false;
            for (int j = 0; j < registeredCount; ++j) {
                unsigned int name;
                source = (ShapeFile *)registered[j].data;
                SHAPE_name(source, 0, (char *)&name);
                if (name == swap->name) {
                    found = true;
                    break;
                }
            }
            if (!found)
                continue;
            swap->shapeIndex = swapShapes.size();
            swapShapes.push_back(AnimShape());
            AnimShape &shape = swapShapes.back();
            shape.Init(*source);
            shape.state = AnimShape::StateO;
            shape.StepToNextFrame();
            for (unsigned int j = 0; j < models.size(); ++j) {
                int model = swap->model;
                ChangeEndian(model);
                if (model == j) {
                    static const char *tarVarNames[] = {
                        "TAR::VId_0::%s::Texture", "TAR::VId_0::%s::Texture1", "TAR::VId_0::%s::Texture2"
                    };
                    for (int k = 0; k < 3; ++k) {
                        void *tar = 0;
                        int index = atoi(swap->group);
                        const char *group = models[j]->GroupName(index);
                        RegisterGroupTexture(shape, models[j], tarVarNames[k], group, tar);
                    }
                }
            }
        }
    }
    if (primerTable->animated && primerTable->models)
        RemoveFiles(primerTable->animated);
    if (primerTable->registered && primerTable->models)
        RemoveFiles(primerTable->registered);
    for (ShapeList::iterator it = animShapes.begin(); it != animShapes.end(); ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < TextureCount(tars); ++j)
                it->RegisterTAR(tars[j]);
        }
    }
    if (!g_GlobalCpt.animShapes.empty()) {
        for (ShapeList::iterator it = g_GlobalCpt.animShapes.begin(); it != g_GlobalCpt.animShapes.end(); ++it) {
            for (unsigned int i = 0; i < models.size(); ++i) {
                EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
                for (int j = 0; j < TextureCount(tars); ++j)
                    it->RegisterTAR(tars[j]);
            }
        }
    }

    if (this != &g_GlobalCpt && primerTable->materials) {
        BuildSymbolLookup();
        for (int i = 0; i < primerTable->materials->count; ++i) {
            CompartmentMaterials::Material *m = primerTable->materials->entries[i];
            m->bindings = new ("source/compartment/compartment.cpp:982") _STL::vector<void *>;
            int model = m->model;
            int first = m->firstGroup;
            int end = _GetGeomRangeEnd(*primerTable->primers[model], first);
            primerTable->materials->entries[i]->bindings->reserve(end - first);
            for (int j = first; j < end; ++j) {
                char variable[80];
                const char *group = models[model]->GroupName(j);
                sprintf(variable, "MOHMatrix::%s::MatAnim%d", group, m->index);
                void *data = 0;
                GetVariableFromSymbolLookup(data, variable, 0, model);
                primerTable->materials->entries[i]->bindings->push_back(data);
            }
        }
        if (symbols) {
            delete symbols;
            symbols = 0;
        }
    }
    for (int i = 0; i < (int)models.size(); ++i) {
        int count = models[i]->groupCount;
        for (int j = 0; j < count; ++j)
            models[i]->GetGroup(j)->visible = 0;
    }
    drawEnabled = 1;
}
#endif
