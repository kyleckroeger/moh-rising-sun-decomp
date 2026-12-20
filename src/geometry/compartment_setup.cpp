// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "AnimShapeSetup.h"
#include "SerializeInput.h"
#include "EAGLDynamicLoader.h"
#include "EAGLLoader.h"
#include "Compartment.h"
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

static inline void ReadBlock(Serialize::Any &stream, const SerializedBlock &block) {
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}

static inline void ReadFiles(Serialize::Any &stream, CompartmentModelData *&files) {
    if (!stream.serialize_ptr(&files, files))
        return;
    stream.start(files, 4 + 8 * files->count, 4);
    CompartmentModelData &table = *files;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        CompartmentModelData::Entry &entry = table.entries[i];
        stream << entry.size;
        ReadBlock(stream, SerializedBlock(&entry.data, entry.data, entry.size, 128));
    }
    stream.finish(files);
}

static inline void ReadMaterials(Serialize::Any &stream, CompartmentMaterials *&materials) {
    if (!stream.serialize_ptr(&materials, materials))
        return;
    stream.start(materials, 4 + 4 * materials->count, 4);
    CompartmentMaterials &table = *materials;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        CompartmentMaterials::Material *&slot = table.entries[i];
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
    stream.finish(materials);
}

static inline void ReadInstances(Serialize::Any &stream, CompartmentInstanceTable *&instances) {
    if (!stream.serialize_ptr(&instances, instances))
        return;
    stream.start(instances, 4 + 4 * instances->count, 4);
    CompartmentInstanceTable &table = *instances;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        InstanceDef *&slot = table.entries[i];
        if (stream.serialize_ptr(&slot, slot)) {
            stream.start(slot, sizeof(InstanceDef), 4);
            InstanceDef &def = *slot;
            ReadFiles(stream, def.models);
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
    stream.finish(instances);
}

static inline void ReadPrimers(Serialize::Any &stream, PrimerTable *&primers) {
    if (!stream.serialize_ptr(&primers, primers))
        return;
    // The stream reserves 20 bytes per range but visits pairs of consecutive words.
    stream.start(primers, 12 + 20 * primers->count, 4);
    PrimerTable &table = *primers;
    stream << table.unknown00 << table.count << table.end;
    for (int i = 0; i < table.count; ++i)
        stream << table.ranges[i].unknown00 << table.ranges[i].start;
    stream.finish(primers);
}

static inline CPTHeader *ReadCompartment(Serialize::In &stream) {
    Serialize::In::Ranges ranges;
    stream.ranges = &ranges;
    CPTHeader *header = (CPTHeader *)stream.base;
    stream.start(header, sizeof(CPTHeader), 4);
    stream << header->unknown00 << header->size << header->textureSize;
    ReadBlock(stream, SerializedBlock(&header->textures, (void *)header->textures, header->textureSize, 128));
    stream << header->unknown10;
    ReadFiles(stream, header->animated);
    stream << header->unknown18;
    ReadFiles(stream, header->registered);
    stream << header->unknown20;
    ReadFiles(stream, header->swaps);
    stream << header->unknown28;
    ReadFiles(stream, header->models);
    stream << header->unknown38;
    ReadMaterials(stream, header->materials);
    stream << header->unknown30;
    ReadInstances(stream, header->instances);
    stream << header->unknown40;
    ReadPrimers(stream, header->primers[0]);
    ReadPrimers(stream, header->primers[1]);
    stream << header->root << header->detailOffset;
    stream.finish(header);
    stream.ranges = 0;
    return header;
}

typedef _STL::vector<AnimShape> ShapeList;
typedef _STL::vector<EAGL::Model *> ModelList;
typedef _STL::vector<EALA::Resource::Pointer<EALA::EAGLLoader> > LoaderList;

static inline void RegisterFile(char *name, ShapeFile *file) {
    SHAPE_name(file, 0, name + 6);
    name[10] = 0;
    SHAPE *first = file->Shape(0);
    bool found = false;
    EAGL::DynamicLoader::GetRegisteredVar(name, found);
    if (!found)
        EAGL::DynamicLoader::RegisterVar(name, first);
}

static inline void BindSwap(AnimShape &shape, EAGL::Model *model, const char *pattern, const char *group) {
    EAGL::TAR *tar = 0;
    const char *groupName = model->GroupName(atoi(group));
    char text[256];
    if (groupName) {
        sprintf(text, pattern, groupName);
        pattern = text;
    }
    EAGL::Model::VariableTable &table = model->variableTable;
    EAGL::Model::VariableTable::Iterator it = table.find_first(pattern);
    if (it != table.end() && it.variable->IsModifiable())
        tar = (EAGL::TAR *)it.variable->data;
    if (tar)
        shape.RegisterTAR(*tar);
}

static inline void BindShapes(ShapeList &shapes, ModelList &models) {
    for (ShapeList::iterator it = shapes.begin(); it != shapes.end(); ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < tars.count; ++j)
                it->RegisterTAR(tars[j]);
        }
    }
}

static inline void RemoveFiles(CompartmentModelData *table) {
    int count = table->count;
    CompartmentModelData::Entry *files = table->entries;
    for (int i = 0; i < count; ++i)
        EAGL::DynamicLoader::UnRegisterShapes((char *)files[i].data);
}

void CCompartment::Init(CRtcFile *file) {
    LevelAllocationScope allocation("CCompartment::Init");
    unsigned int detailSize = 0;
    if (primerTable->detailOffset) {
        detailDatabase = (CDB *)((char *)primerTable + primerTable->detailOffset);
        detailVolume.Init(detailDatabase);
        detailSize = detailDatabase->byteSize;
    } else {
        detailDatabase = 0;
    }
    Serialize::In stream((char *)primerTable, primerTable->size - detailSize);
    primerTable = ReadCompartment(stream);
    char textureName[16];
    strcpy(textureName, SHAPE_SYMBOLPREFIX);
    ShapeList &animated = (ShapeList &)animShapes;
    ShapeList &swaps = (ShapeList &)swapShapes;
    ModelList &loaded = (ModelList &)models;
    LoaderList &loaders = *(LoaderList *)unknowncc;
    if (primerTable->animated) {
        int count = primerTable->animated->count;
        animated.reserve(count);
        CompartmentModelData::Entry *files = primerTable->animated->entries;
        for (int i = 0; i < count; ++i) {
            RegisterFile(textureName, (ShapeFile *)files[i].data);
            animated.push_back(AnimShape(*(ShapeFile *)files[i].data));
        }
    }
    if (primerTable->registered) {
        int count = primerTable->registered->count;
        CompartmentModelData::Entry *files = primerTable->registered->entries;
        for (int i = 0; i < count; ++i)
            RegisterFile(textureName, (ShapeFile *)files[i].data);
    }
    if (primerTable->models) {
        int count = primerTable->models->count;
        loaded.reserve(count);
        loaders.reserve(count);
        CompartmentModelData::Entry *entries = primerTable->models->entries;
        for (int i = 0; i < count; ++i) {
            if (!entries[i].size)
                continue;
            void *relocations = 0;
            if (file) {
                RelocationTable table;
                table.key = i;
                file->GetRelocationTable(table);
                relocations = table.data;
            }
            loaders.push_back(EALA::EAGLLoader::LoadFromMemory(entries[i].data, entries[i].size,
                                                             relocations, primerTable->textures));
            EAGL::DynamicLoader *loader = loaders.back()->dynamicLoader;
            EAGL::DynamicLoader::Symbol symbol;
            int cursor = 0;
            loader->GetNextSymbol(EAGL::DynamicLoader::ModelType, cursor, symbol);
            loaded.push_back((EAGL::Model *)symbol.data);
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
        swaps.reserve(count);
        CompartmentModelData::Entry *entries = primerTable->swaps->entries;
        for (int i = 0; i < count; ++i) {
            CompartmentSwap *swap = (CompartmentSwap *)entries[i].data;
            ShapeFile *source = 0;
            for (int j = 0; j < registeredCount; ++j) {
                union { unsigned int tag; char text[8]; } name;
                ShapeFile *candidate = (ShapeFile *)registered[j].data;
                SHAPE_name(candidate, 0, name.text);
                if (name.tag == swap->name) {
                    source = candidate;
                    break;
                }
            }
            if (!source)
                continue;
            swap->shapeIndex = swaps.size();
            swaps.push_back(AnimShape());
            AnimShape &shape = swaps.back();
            shape.Init(*source);
            shape.state = AnimShape::StateO;
            shape.StepToNextFrame();
            for (unsigned int j = 0; j < loaded.size(); ++j) {
                int model = swap->model;
                ChangeEndian(model);
                if (model == j) {
                    static const char *tarVarNames[] = {
                        "TAR::VId_0::%s::Texture", "TAR::VId_0::%s::Texture1", "TAR::VId_0::%s::Texture2"
                    };
                    for (const char **p = tarVarNames; p <= tarVarNames + 2; ++p)
                        BindSwap(shape, loaded[j], *p, swap->group);
                }
            }
        }
    }
    if (primerTable->animated && primerTable->models)
        RemoveFiles(primerTable->animated);
    if (primerTable->registered && primerTable->models)
        RemoveFiles(primerTable->registered);
    BindShapes(animated, loaded);
    BindShapes((ShapeList &)g_GlobalCpt.animShapes, loaded);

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
                sprintf(variable, "MOHMatrix::%s::MatAnim%d", loaded[model]->GroupName(j), m->index);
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
    for (int i = 0; i < (int)loaded.size(); ++i) {
        int count = loaded[i]->groupCount;
        for (int j = 0; j < count; ++j)
            loaded[i]->GetGroup(j)->visible = 0;
    }
    drawEnabled = 1;
}
#endif
