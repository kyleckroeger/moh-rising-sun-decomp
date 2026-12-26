#pragma implementation "Compartment.h"
// compartment.cpp: CCompartment, one streamed piece of a level. Init reads the file in place, plays its animated
// textures, loads its models and binds the variables of their render methods; Draw walks the partition tree against the
// view and the lights and queues the models and the placed instances. The unit is the whole file.
//
// The symbols name the classes, their functions, the statics and the file's globals. Member names and the static
// inline helpers are inferred. See docs/Rendering.md, docs/research/level-setup.md and
// docs/research/compartment-instances.md.
#include "profile.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <vector>
#include "PartitionNodes.h"
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "Compartment.h"
#include "CRC.h"
#include "CompartmentMaterialVariables.h"
#include "AnimShape.h"
#include "Camera.h"
#include "Color.h"
#include "CPTHeader.h"
#include "DrawContext.h"
#include "EAGLDynamicLoader.h"
#include "EAGLLoader.h"
#include "EAGLModelShapes.h"
#include "Endian.h"
#include "LevelAllocationScope.h"
#include "Light.h"
#include "MaterialAnim.h"
#include "NormColor.h"
#include "RegisterSerializable.h"
#include "ShapeFile.h"
#include "Toilet.h"

int GetFrameCount();

static float Clamp0to255(const float &);

// The lights that reach a compartment, copied from Draw to DrawCompartment by way of four slots per frame. The render
// methods find ms_CompartmentLights by the name that InitClass gives it.
class CLightCache {
  public:
    struct Vector {
        float x, y, z, w;
        Vector() {}
        Vector(const Vector &o) : x(o.x), y(o.y), z(o.z), w(o.w) {}
        Vector &operator=(const Vector &o) {
            x = o.x;
            y = o.y;
            z = o.z;
            w = o.w;
            return *this;
        }
    };
    struct Entry {
        Vector color, position; // The colour's w is the light's radius.
        Entry operator=(const Entry &o) {
            color = o.color;
            position = o.position;
            return *this;
        }
    };
    struct CLightBlock {
        Entry lights[16];
        int count;
        CLightBlock() { Reset(); }
        void Reset();
        void AddLight(const CNormColor &color, const CVector3 &position, float radius);
        int GetNumLights();
    } __attribute__((aligned(16)));
    struct Slot {
        CLightBlock block;
        int index; // The compartment's address.
    };
    static int ms_iCurrSlot, ms_iLastSlot, ms_iCurrFrame;
    static int ms_iUnknown; // A zero after ms_iCurrFrame that nothing reads and the symbol table lacks.
    static Slot ms_slots[4];
    static CLightBlock ms_CompartmentLights;

    // Makes a slot for the compartment current, the one it already has if it has one this frame.
    static void Select(int key) {
        if (ms_iCurrFrame != GetFrameCount()) {
            ms_iCurrFrame = GetFrameCount();
            ms_iCurrSlot = ms_iLastSlot = 0;
            for (int i = 3; i >= 0; --i)
                ms_slots[i].index = 0;
        } else {
            // The compiled code still tests this flag, which no path here sets.
            bool found = false;
            for (int i = 0; i < 4; ++i) {
                Slot &slot = ms_slots[i];
                if (key == slot.index) {
                    ms_iCurrSlot = i;
                    slot.block.Reset();
                    return;
                }
            }
            if (!found)
                ms_iCurrSlot = ++ms_iLastSlot;
        }
        Slot &slot = ms_slots[ms_iCurrSlot];
        slot.index = key;
        slot.block.Reset();
    }
    // Adds a light to the current slot.
    static void AddLight(const CNormColor &color, const CVector3 &position, float radius) {
        ms_slots[ms_iCurrSlot].block.AddLight(color, position, radius);
    }
    // Copies the compartment's active lights from its slot.
    static void Load(CLightBlock &target, int index) {
        Slot *slot = ms_slots;
        for (int i = 0; i < 4; i++, slot++) {
            if (index == slot->index) {
                int count = slot->block.GetNumLights();
                if (count) {
                    for (int j = 0; j < count; ++j) {
                        target.lights[j] = ms_slots[i].block.lights[j];
                    }
                }
                break;
            }
        }
    }
};

// Defined after the functions above, which therefore call them out of line.
inline void CLightCache::CLightBlock::Reset() { count = 0; }

inline void CLightCache::CLightBlock::AddLight(const CNormColor &color, const CVector3 &position, float radius) {
    if (count < 16) {
        int slot = count;
        Entry *entries = lights;

        float red = Clamp0to255(color.r);
        float green = Clamp0to255(color.g);
        float blue = Clamp0to255(color.b);
        entries[slot].color.x = red;
        entries[slot].color.y = green;
        entries[slot].color.z = blue;
        entries[slot].color.w = radius;
        entries[count].position.x = position.x;
        entries[count].position.y = position.y;
        entries[count].position.z = position.z;
        entries[count].position.w = 1.0f;
        ++count;
    }
}

inline int CLightCache::CLightBlock::GetNumLights() { return count; }

// The value of a group's ActiveLightIndices variable: up to four lights of the block, -1 for none.
class CActiveLightIndices {
  public:
    void SetLightIndex(int slot, int light);
    void Clear() {
        index[0] = -1;
        index[1] = -1;
        index[2] = -1;
        index[3] = -1;
    }
    // The first four of the lights in the mask.
    void Collect(dwi::fast_vec<CompartmentLight> &lights, unsigned mask) {
        if (!mask)
            return;
        Clear();
        int i = 0, count = 0;
        for (CompartmentLight *it = lights.begin(); it != lights.end(); ++it, ++i) {
            unsigned int bit = 1U << i;
            if (mask & bit) {
                if (count >= 4) {
                    break;
                }
                SetLightIndex(count++, it->index);
            }
        }
    }
    int index[4];
};

inline void CActiveLightIndices::SetLightIndex(int slot, int light) { index[slot] = light; }

// The variables of a model by a hash of the model's number and the name. The signed shifts and remainder follow the
// PowerPC code, including offsets before the first bucket.
class CompartmentSymbols {
  public:
    typedef EAGL::Model::Variable Variable;
    struct Entry {
        int hash;
        Variable *variable;
        Entry *next;
        Entry() : variable(0) {}
    };
    int count;
    Entry entries[4096];
    Entry *buckets[4096];

    CompartmentSymbols() : count(0) {
        memset(entries, 0, sizeof(entries));
        memset(buckets, 0, sizeof(buckets));
    }
    static int Accumulate(const char *text, int h) {
        while (*text) {
            h = (unsigned int)h + *text++;
            h += (unsigned int)h << 10;
            h ^= h >> 6;
        }
        return h;
    }
    // The name's hash includes the final mixing; the digits' does not.
    static int Finish(const char *text, int h) {
        while (*text) {
            h = (unsigned int)h + *text++;
            h += (unsigned int)h << 10;
            h ^= h >> 6;
        }
        h += (unsigned int)h << 3;
        h ^= h >> 11;
        return h + ((unsigned int)h << 15);
    }
    static int Hash(const char *digits, const char *name) {
        int h = Accumulate(digits, 0);
        return Finish(name, h);
    }
    Entry *&Bucket(int key) {
        // A negative remainder addresses the tail of the entry storage.
        int offset = key % 4096 * (int)sizeof(Entry *);
        char *base = (char *)this + sizeof(count) + sizeof(entries);
        return *(Entry **)(base + offset);
    }
    void Insert(int key, Variable *const &v) {
        Entry *&slot = Bucket(key);
        int n = count++;
        Entry *entry = &entries[n];
        entry->hash = key;
        entry->variable = v;
        entry->next = slot;
        slot = entry;
    }
    struct Iterator {
        int hash;
        Entry *entry;
        Iterator(int hash = 0, Entry *entry = 0) : hash(hash), entry(entry) {}
        void operator++() {
            while (entry) {
                entry = entry->next;
                if (!entry || entry->hash == hash)
                    break;
            }
        }
        bool operator!=(const Iterator &other) const { return entry != other.entry; }
    };
    Iterator Find(int key) {
        for (Entry *entry = Bucket(key); entry; entry = entry->next) {
            if (entry->hash == key)
                return Iterator(key, entry);
        }
        return Iterator();
    }
};

CProjector *CCompartment::ms_pProjector = 0;
dwi::fast_vec<CompartmentLight> *CCompartment::ms_pLights = 0;
void *CCompartment::ms_pUnknown = 0;
static const char *SHAPE_SYMBOLPREFIX = "shape_";
static CScreen *g_pScreen = 0;
static CFrustum *g_pFrustum = 0;
static int g_SharedCompartmentSize = 0;
static CCompartment g_GlobalCpt; // The parts that every compartment of the level uses.
RegisterSerializable<PartitionNode> g_registerPartitionNode;
RegisterSerializable<BranchNode> g_registerBranchNode;
RegisterSerializable<LeafNode> g_registerLeafNode;
int CLightCache::ms_iCurrSlot = 0;
int CLightCache::ms_iLastSlot = 0;
int CLightCache::ms_iCurrFrame = -1;
int CLightCache::ms_iUnknown = 0;
CLightCache::CLightBlock CLightCache::ms_CompartmentLights;
CLightCache::Slot CLightCache::ms_slots[4];
static CVector3 g_Scale(256.0f, 256.0f, 256.0f, 1.0f);
static CProjector *g_ProjectorMem[32];
static dwi::fast_vec<CProjector *> g_Projectors(g_ProjectorMem, 32, -1);

static float Clamp0to255(const float &value) {
    if (value > 255.0f) {
        return 255.0f;
    }
    if (!(value >= 0.0f)) {
        return 0.0f;
    }
    return value;
}

void CCompartment::Init(int newIndex, char *newName, CPTHeader *table, CDB *cdb, CRtcFile *file) {
    index = newIndex;
    name = newName;
    primerTable = table;
    database = cdb;
    Init(file);
    collisionVolume.Init(database);
}

void CCompartment::InitCDB(int, char *, CDB *cdb) {
    database = cdb;
    collisionVolume.Init(database);
}

void CCompartment::GlobalReset() {}

static int _GetGeomRangeEnd(const PrimerTable &table, int start) {
    int found = -1;
    for (int i = 0; i < table.count; ++i) {
        if (table.ranges[i].start == start) {
            found = i;
            break;
        }
    }
    return found == table.count - 1 ? table.end : table.ranges[found + 1].start;
}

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

static inline void ReadMaterial(Serialize::Any &stream, MaterialAnim *&slot) {
    if (stream.serialize_ptr(&slot, slot)) {
        stream.start(slot, sizeof(MaterialAnim), 4);
        MaterialAnim &m = *slot;
        stream << m.unknown00[0] << m.unknown00[1] << m.unknown00[2] << m.unknown00[3];
        stream << m.updateFrame << m.bindings << m.part << m.group << m.index << m.count;
        for (int j = 0; j < m.count; ++j) {
            unsigned int *words = m.entries[j].words;
            stream << words[0] << words[1] << words[2] << words[3] << words[4] << words[5] << words[6];
        }
        stream.finish(slot);
    }
}

static inline Serialize::Any &operator<<(Serialize::Any &stream, MaterialAnimList *&materials) {
    if (!stream.serialize_ptr(&materials, materials))
        return stream;
    stream.start(materials, 4 + 4 * materials->count, 4);
    MaterialAnimList &table = *materials;
    stream << table.count;
    for (int i = 0; i < table.count; ++i) {
        ReadMaterial(stream, table.anims[i]);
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
            stream << v.scale << v.offset;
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
    stream << header->unknown38 << header->materialAnims;
    stream << header->unknown30 << header->instances;
    stream << header->unknown40;
    stream << header->primers[0];
    stream << header->primers[1];
    stream << (Serializable *&)header->root;
    stream << header->detailOffset;
    stream.finish(header);
    stream.ranges = 0;
    return header;
}

typedef _STL::vector<AnimShape> ShapeList;

typedef EAGL::Model::VariableTable::Iterator VariableIterator;

static inline bool operator==(const VariableIterator &a, const VariableIterator &b) { return a.variable == b.variable; }

// Inferred: helpers that look up a model variable by name; Init uses them to find texture bindings.
static inline bool GetData(EAGL::Model::Variable *variable, void *&output) {
    if (variable->IsModifiable()) {
        output = variable->data;
        return true;
    }
    output = 0;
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

static inline void FindGroupVariable(EAGL::Model *model, const char *pattern, const char *group, void *&value) {
    char text[256];
    value = 0;
    FindVariable(model->variableTable, GroupVariableName(text, pattern, group), value);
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

static inline void GetVariable(EAGL::Model::VariableTable *table, const char *name, void *&value) {
    void *data = 0;
    bool found;
    EAGL::Model::VariableTable::Iterator it = table->find_first(name);
    EAGL::Model::VariableTable::Iterator end = table->end();
    if (it.variable != end.variable) {
        EAGL::Model::Variable *variable = it.variable;
        if (variable->IsModifiable()) {
            data = variable->data;
            found = true;
        } else {
            found = false;
        }
        if (found)
            value = data;
    }
}

static inline void GetFormatted(EAGL::Model::VariableTable *table, void *&value, const char *format, const char *suffix) {
    char buffer[256];
    if (suffix) {
        sprintf(buffer, format, suffix);
        format = buffer;
    }
    GetVariable(table, format, value);
}

template <class T>
void CCompartment::GetVariableFromSymbolLookup(T &value, const char *format,
                                               const char *suffix, int part) {
    value = 0;
    char buffer[256];
    const char *name = format;
    if (suffix) {
        sprintf(buffer, format, suffix);
        name = buffer;
    }

    char digits[16];
    sprintf(digits, "%d", part);
    int key = CompartmentSymbols::Hash(digits, name);
    CompartmentSymbols::Iterator found = symbols->Find(key);
    void *data = 0;
    for (; found != CompartmentSymbols::Iterator(); ++found) {
        EAGL::Model::Variable *var = found.entry->variable;
        if (strcmp(var->name, name) == 0) {
            data = var->IsModifiable() ? var->data : 0;
            break;
        }
    }

    if (!data)
        GetFormatted(&models[part]->variableTable, data, format, suffix);
    value = (T)data;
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
        InitGeomExt(primerTable->root);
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
                        FindGroupVariable(models[j], tarVarNames[k], group, tar);
                        if (tar)
                            shape.RegisterTAR(*(EAGL::TAR *)tar);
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

    if (this != &g_GlobalCpt && primerTable->materialAnims) {
        BuildSymbolLookup();
        for (int i = 0; i < primerTable->materialAnims->count; ++i) {
            MaterialAnim *m = primerTable->materialAnims->anims[i];
            m->bindings = new ("source/compartment/compartment.cpp:982") _STL::vector<void *>;
            int model = m->part;
            int first = m->group;
            int end = _GetGeomRangeEnd(*primerTable->primers[model], first);
            primerTable->materialAnims->anims[i]->bindings->reserve(end - first);
            for (int j = first; j < end; ++j) {
                char variable[80];
                const char *group = models[model]->GroupName(j);
                sprintf(variable, "MOHMatrix::%s::MatAnim%d", group, m->index);
                void *data = 0;
                GetVariableFromSymbolLookup(data, variable, 0, model);
                primerTable->materialAnims->anims[i]->bindings->push_back(data);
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

// Where the variables of one model's groups go: for each group the addresses of its light indices and its computation
// in the tree's records. InitGeomExt collects them from the tree and fills them in from the model.
class VariableMap {
  public:
    VariableMap(int n) : count(n), used(0), slots(0) {}
    void Free() {
        count = 0;
        used = 0;
        DWI_free(slots);
        slots = 0;
    }
    ~VariableMap() { Free(); }
    void Allocate() { slots = (unsigned int **)DWI_alloc("source/compartment/compartment.cpp:1057", capacity(), 1024); }
    int capacity() const; // In bytes.
    static int index(int item, int side);
    unsigned int *slot(int number, int side) { return slots[index(number, side)]; }
    void Record(int number, int side, unsigned int *value) {
        slots[index(number, side)] = value;
        ++used;
    }
    int count;
    int used;
    unsigned int **slots;
};

inline int VariableMap::capacity() const { return count * 8; }
inline int VariableMap::index(int item, int side) { return item * 2 + side; }

static VariableMap *g_pGeomExtMap = 0;

static inline EAGL::Model *&ModelAt(EAGL::Model **start, int index) { return start[index]; }

void CCompartment::InitGeomExt(PartitionNode *root) {
    int total = models.end() - models.begin();
    for (int i = 0; i < total; ++i) {
        EAGL::Model *model = ModelAt(models.begin(), i);
        VariableMap map(model->groupCount);
        map.Allocate();
        g_pGeomExtMap = &map;
        int count = 0;
        InitGeomExt(root, i, model, count);
        EAGL::Model::VariableTable::Iterator it(model->variableTable.variables);
        EAGL::Model::VariableTable::Iterator end = model->variableTable.end();
        for (; it.variable != end.variable; ++it.variable) {
            EAGL::Model::Variable *v = it.variable;
            const char *text = v->name;
            int side;
            switch (*text) {
            case 'I':
                side = 0;
                text += 7;
                break;
            case 'C':
                side = 1;
                text += 19;
                break;
            default:
                side = -1;
            }
            if (side != -1) {
                int number = 0;
                while (isdigit(*text))
                {
                    number *= 10;
                    number += *text++ - '0';
                }
                unsigned int *slot = g_pGeomExtMap->slot(number, side);
                if (v->IsModifiable())
                    *slot = (unsigned int)v->data;
                else
                    *slot = 0;
            }
        }
        g_pGeomExtMap = 0;
    }
}

void CCompartment::InitGeomExt(PartitionNode *node, int part, EAGL::Model *model, int &count) {
    switch (node->type) {
    case PartitionNode::Branch:
    default: {
        BranchNode *branch = (BranchNode *)node;
        if (branch->children[0])
            InitGeomExt(branch->children[0], part, model, count);
        if (branch->children[1])
            InitGeomExt(branch->children[1], part, model, count);
        break;
    }
    case PartitionNode::Leaf: {
        LeafNode::Table *table = ((LeafNode *)node)->table;
        unsigned offset = part * sizeof(*table->groups);
        LeafNode::Group *group = ((LeafNode::Group **)((char *)table + offset))[1];
        if (!group)
            return;
        count += group->count * 2;
        for (int i = 0; i < group->count; ++i) {
            LeafNode::Record &record = group->records[i];
            g_pGeomExtMap->Record(record.group, 0, (unsigned int *)&record.lights);
            g_pGeomExtMap->Record(record.group, 1, (unsigned int *)&record.computation);
        }
        break;
    }
    }
}

void CCompartment::DeInit() {
    drawEnabled = 0;

    for (ShapeList::iterator it = g_GlobalCpt.animShapes.begin(); it != g_GlobalCpt.animShapes.end();
         ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < TextureCount(tars); ++j) {
                it->UnRegisterTAR(tars[j]);
            }
        }
    }
    ShapeList &animated = animShapes;
    animated.~ShapeList();
    new (&animated) ShapeList;
    for (ShapeList::iterator it = g_GlobalCpt.swapShapes.begin(); it != g_GlobalCpt.swapShapes.end();
         ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < TextureCount(tars); ++j) {
                it->UnRegisterTAR(tars[j]);
            }
        }
    }

    if (primerTable) {
        if (this != &g_GlobalCpt && primerTable->materialAnims) {
            for (int i = 0; i < primerTable->materialAnims->count; ++i) {
                delete primerTable->materialAnims->anims[i]->bindings;
            }
        }
        if (primerTable) {
            if (primerTable->animated && !primerTable->models) {
                RemoveFiles(primerTable->animated);
            }
            if (primerTable->registered && !primerTable->models) {
                RemoveFiles(primerTable->registered);
            }
            if (!primerTable->models && primerTable->textures) {
                EAGL::DynamicLoader::UnRegisterShapes((char *)primerTable->textures);
            }
            primerTable = 0;
        }
    }
    DeleteInstanceLoaders();
    if (symbols) {
        delete symbols;
        symbols = 0;
    }
}

CCompartment::CCompartment()
    : collisionVolume(0), detailVolume(0), index(-1), name(0), primerTable(0), database(0),
      detailDatabase(0), drawEnabled(0), releasePending(0) {
    symbols = 0;
}

CCompartment::~CCompartment() {
    DeInit();
}

void CCompartment::InitClass(CScreen *screen) {
    static bool bReady = false; // Never set.
    if (!bReady) {
        g_pScreen = screen;
        EAGL::DynamicLoader::RegisterVar("Compartment::Lights", &CLightCache::ms_CompartmentLights);
    }
}

void CCompartment::LoadShared() {
    g_GlobalCpt.primerTable = 0;
    LevelFileContentsStruct_ *header = TLT_FindNextResourceByType((TLTResourceID)5, 0);
    if (!header)
        return;
    LevelFileContentsStruct_ *db = TLT_FindNextResourceByType((TLTResourceID)4, 0);
    if (!db)
        return;
    const char *databaseName = (const char *)db->data[0]->value;
    g_GlobalCpt.primerTable = (CPTHeader *)TLT_LoadFileFromLevelBigFile(
        (const char *)header->data[0]->value, &g_SharedCompartmentSize);
    g_GlobalCpt.database = (CDB *)TLT_LoadFileFromLevelBigFile(databaseName, 0);
    g_GlobalCpt.Init(0);
    g_GlobalCpt.collisionVolume.Init(g_GlobalCpt.database);
    CSurfaceType::InitClass(g_GlobalCpt.database, g_GlobalCpt.detailDatabase);
}

void CCompartment::UnLoadShared() {
    g_GlobalCpt.DeInit();
}

CCompartment *CCompartment::GetShared() {
    return &g_GlobalCpt;
}

int CCompartment::DoTextureSwap(int index) {
    CompartmentModelData *table = primerTable->swaps;
    int count = table->count;
    if (index >= 0 && index < count) {
        CompartmentModelData::Entry &entry = table->entries[index];
        int shape = ((CompartmentSwap *)entry.data)->shapeIndex;
        if (shape >= 0 && shape < swapShapes.end() - swapShapes.begin()) {
            AnimShape *animShape = &swapShapes[shape];
            if (animShape->state != AnimShape::StateDefault) {
                animShape->StepToNextFrame();
                return 1;
            }
        }
    }
    return 0;
}

void CCompartment::HandleExplosion(const CExplosion &) {}

void CCompartment::BeginUpdate(float elapsed) {
    for (AnimShape *shape = animShapes.begin(); shape != animShapes.end(); shape++)
        shape->Update(elapsed);
    if (primerTable->materialAnims) {
        for (int i = 0; i < primerTable->materialAnims->count; i++)
            primerTable->materialAnims->anims[i]->Update(elapsed);
    }
}

// A stand-in for a function that the original linker dropped: the string pool has a 1.0f of its own before
// CullTreeNodes' constants. What it did is not known.
CVector3 CCompartment::RemovedFunction() const { return CVector3(); }

void CCompartment::HideNodes(PartitionNode *node) {
    if (node->flags & PartitionNode::Shown) {
        switch (node->type) {
        case PartitionNode::Branch: {
            BranchNode *branch = (BranchNode *)node;
            if (branch->children[0]) {
                HideNodes(branch->children[0]);
            }
            if (branch->children[1]) {
                HideNodes(branch->children[1]);
            }
            break;
        }
        case PartitionNode::Leaf: {
            LeafNode::Table *table = ((LeafNode *)node)->table;
            int count = models.end() - models.begin();
            for (int part = 0; part < count; ++part) {
                // Group pointers follow the table's four-byte count.
                LeafNode::Group **entry = (LeafNode::Group **)table + part;
                LeafNode::Group *group = entry[1];
                EAGL::Model **modelEntry = &models[part];
                EAGL::Model *model = *modelEntry;
                if (!group) {
                    continue;
                }
                for (int i = 0; i < group->count; i++) {
                    model->GetGroup(group->records[i].group)->visible = 0;
                }
            }
            break;
        }
        }
        node->flags &= ~PartitionNode::Shown;
    }
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline int Outside(const CompartmentBounds &bounds, unsigned int mask, unsigned int *intersecting) {
    *intersecting = 0;
    if (!g_pFrustum)
        return 1;
    if (!mask)
        return 0;
    CVector3 half(bounds.half[0], bounds.half[1], bounds.half[2]);
    CVector3 axisX(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 axisY(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 axisZ(bounds.up[0], bounds.up[1], bounds.up[2]);
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    const CPlane *plane = g_pFrustum->planes;
    for (int i = 0; i < 10; ++plane, ++i) {
        unsigned int bit = 1U << i;
        if (mask & bit) {
            CVector3 projected;
            float x = Dot(axisX, plane->normal);
            float y = Dot(axisY, plane->normal);
            float z = Dot(axisZ, plane->normal);
            projected.x = __builtin_fabsf(x);
            projected.y = __builtin_fabsf(y);
            projected.z = __builtin_fabsf(z);
            float reach = projected.x * half.x;
            reach += projected.y * half.y;
            reach += projected.z * half.z;
            float distance = Dot(plane->normal, center) - plane->distance;
            if (distance > reach)
                return 1;
            if (!(distance < -reach))
                *intersecting |= bit;
        }
    }
    return 0;
}

static inline bool FarFrom(float x, float y, float z, float hx, float hy, float hz, float radius) {
    float distance = 0.0f;
    float d;
    if (!(x <= hx)) {
        d = x - hx;
        distance = d * d;
    }
    if (!(y <= hy)) {
        d = y - hy;
        distance += d * d;
    }
    if (!(z <= hz)) {
        d = z - hz;
        distance += d * d;
    }
    return !(distance <= radius * radius);
}

static inline bool OutsideLight(const CompartmentBounds &bounds, CLight &light) {
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    CVector3 delta;
    light.GetPosition(delta);
    delta -= center;
    CVector3 projected;
    CVector3 x(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 y(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 z(bounds.up[0], bounds.up[1], bounds.up[2]);
    float dx = Dot(x, delta);
    float dy = Dot(y, delta);
    float dz = Dot(z, delta);
    projected.x = __builtin_fabsf(dx);
    projected.y = __builtin_fabsf(dy);
    projected.z = __builtin_fabsf(dz);
    return FarFrom(projected.x, projected.y, projected.z, bounds.half[0], bounds.half[1], bounds.half[2], light.radius);
}

void CCompartment::CullTreeNodes(PartitionNode *node, unsigned int planes, unsigned int lights) {
    unsigned int intersecting;
    int outside = Outside(node->bounds, planes, &intersecting);
    if (outside != 1) {
        unsigned int mask = lights;
        if (mask) {
            int i = 0;
            for (CompartmentLight *it = ms_pLights->begin(); it != ms_pLights->end(); ++it, ++i) {
                unsigned bit = 1U << i;
                if (lights & bit) {
                    const CompartmentBounds &bounds = node->bounds;
                    if (OutsideLight(bounds, *it->light)) {
                        mask &= ~bit;
                        if (!mask) {
                            break;
                        }
                    }
                }
            }
        }
        switch (node->type) {
        case PartitionNode::Branch:
        default: {
            BranchNode *branch = (BranchNode *)node;
            if (branch->children[0]) {
                CullTreeNodes(branch->children[0], intersecting, mask);
            }
            if (branch->children[1]) {
                CullTreeNodes(branch->children[1], intersecting, mask);
            }
            break;
        }
        case PartitionNode::Leaf: {
            CActiveLightIndices active;
            active.Collect(*ms_pLights, mask);
            int count = models.end() - models.begin();
            LeafNode::Table *table = ((LeafNode *)node)->table;
            bool show = !(node->flags & PartitionNode::Shown);
            for (int part = 0; part < count; part++) {
                EAGL::Model *model = models[part];
                LeafNode::Group **slot = (LeafNode::Group **)table + part;
                LeafNode::Group *group = slot[1];
                if (!group) {
                    continue;
                }
                for (int i = 0; i < group->count; i++) {
                    LeafNode::Record *record = &group->records[i];
                    if (show) {
                        model->GetGroup(record->group)->visible = 1;
                    }
                    unsigned short kind = 3;
                    if (record->lights && mask) {
                        *record->lights = active;
                        if (record->flags & 2) {
                            kind = 4;
                        }
                    }
                    if (record->computation) {
                        *record->computation = kind;
                    }
                }
            }
            break;
        }
        }
        node->flags |= PartitionNode::Shown;
    } else if (node->flags & PartitionNode::Shown) {
        HideNodes(node);
    }
}

// Draw tests a light against the whole compartment like FarFrom and OutsideLight, but compares the other way around,
// which differs only for a NaN.
static inline bool BeyondReach(float x, float y, float z, float hx, float hy, float hz, float radius) {
    float distance = 0.0f;
    float d;
    if (!(x <= hx)) {
        d = x - hx;
        distance = d * d;
    }
    if (!(y <= hy)) {
        d = y - hy;
        distance += d * d;
    }
    if (!(z <= hz)) {
        d = z - hz;
        distance += d * d;
    }
    return distance > radius * radius;
}

static inline bool OutOfLightsReach(const CompartmentBounds &bounds, CLight &light) {
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    CVector3 delta;
    light.GetPosition(delta);
    delta -= center;
    CVector3 projected;
    CVector3 x(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 y(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 z(bounds.up[0], bounds.up[1], bounds.up[2]);
    float dx = Dot(x, delta);
    float dy = Dot(y, delta);
    float dz = Dot(z, delta);
    projected.x = __builtin_fabsf(dx);
    projected.y = __builtin_fabsf(dy);
    projected.z = __builtin_fabsf(dz);
    return BeyondReach(projected.x, projected.y, projected.z, bounds.half[0], bounds.half[1], bounds.half[2], light.radius);
}

// Inferred: multiplies a matrix in place, by way of the class's scratch matrix.
static inline void MultiplyBy(CMatrix &matrix, const CMatrix &other) {
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(CMatrix::s_TempMat, other);
}

static inline void GetCenter(const EAGL::Model *model, CVector3 &out) {
    out.x = model->boundCenter.x;
    out.y = model->boundCenter.y;
    out.z = model->boundCenter.z;
}

static inline void Delta(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

void CCompartment::Draw(CDrawContext &context) {
    g_pFrustum = &context.camera->frustum;
    for (AnimShape *shape = animShapes.begin(); shape != animShapes.end(); ++shape) {
        shape->RebindTARs();
    }
    for (AnimShape *shape = swapShapes.begin(); shape != swapShapes.end(); ++shape) {
        shape->RebindTARs();
    }
    if (!models.empty()) {
        if (primerTable->root) {
            CLightCache::Select((int)this);
            // The original binds a fixed 16-entry workspace and does not clamp the input.
            CompartmentLight entries[16];
            dwi::fast_vec<CompartmentLight> lights;
            lights.UseBuffer(entries, 16);
            ms_pLights = &lights;
            unsigned int mask = 0;
            int index = 0;
            PartitionNode *root = primerTable->root;
            for (CLight **it = ((dwi::fast_vec<CLight *> *)context.lights)->begin();
                 it != ((dwi::fast_vec<CLight *> *)context.lights)->end(); ++it) {
                CLight *light = *it;
                if (OutOfLightsReach(root->bounds, *light)) {
                    continue;
                }
                CompartmentLight entry;
                entry.light = *it;
                entry.index = index;
                lights.push_back(entry);
                mask |= 1U << index++;
                CVector3 position;
                light->GetPosition(position);
                CNormColor color = *(CNormColor *)&light->color;
                CLightCache::AddLight(color, position, light->radius);
            }
            CullTreeNodes(primerTable->root, 1023, mask);
            EnableOrDisablePrimers(0);
            EnableOrDisablePrimers(1);
        }
        for (unsigned int i = 0; i < models.size(); ++i) {
            DrawCommand command;
            command.execute = DrawCompartment;
            command.parameters[0] = this;
            command.parameters[1] = models[i];
            command.parameters[3] = (void *)i;
            if (i) {
                CVector3 point, delta;
                GetCenter(models[i], point);
                Delta(delta, point, context.camera->localToWorld.GetPos());
                command.sortKey = (int)delta.LengthSquared();
                command.secondKey = (unsigned int)models[i];
                context.AddCommand((ERenderBins)8, command);
            } else {
                command.sortKey = (unsigned int)models[0];
                context.AddCommand((ERenderBins)3, command);
            }
        }
    }

    // Instance variations carry their own 4x4 transform and draw parameters.
    if (!instanceModels.empty()) {
        CMatrix *saved = context.modelView;
        for (unsigned int i = 0; i < instanceModels.size(); ++i) {
            int count = primerTable->instances->entries[i]->variationCount;
            for (int j = 0; j < count; ++j) {
                COORD3 center;
                context.modelView = (CMatrix *)&primerTable->instances->entries[i]->variations[j];
                CMatrix view(*context.modelView);
                MultiplyBy(view, *context.worldToCamera);
                instanceModels[i].SetModelMatrix(*(MATRIX4 *)&view);
                float radius;
                instanceModels[i].GetBoundingSphere(center, radius);

                DrawCommand command;
                CVector3 delta;
                Delta(delta, context.modelView->GetPos(), context.camera->localToWorld.GetPos());
                float distance = delta.LengthSquared();
                EAGL::Model *model = GetInstanceModel(i, j);
                command.execute = DrawInstance;
                command.sortKey = (int)distance;
                command.secondKey = (unsigned int)model;
                command.parameters[0] = this;
                command.parameters[1] = model;
                command.parameters[2] = (void *)primerTable->instances->entries[i]->type;
                command.parameters[3] = &primerTable->instances->entries[i]->variations[j];
                context.AddCommand((ERenderBins)9, command);
            }
        }
        context.modelView = saved;
    }
}

void CCompartment::DrawCompartment(CDrawContext &, void **arguments) {
    int index = (int)arguments[0];
    EAGL::Model *model = (EAGL::Model *)arguments[1];
    CLightCache::Load(CLightCache::ms_CompartmentLights, index);
    model->Draw(model->transform);
}

struct DrawInstanceData {
    unsigned char unknown00[64];
    CColor scale, offset;
};

// Set each writable occurrence, leaving other variables intact.
static inline void SetComputation(EAGL::Model &m) {
    EAGL::Model::VariableTable *table = &m.variableTable;
    EAGL::Model::VariableTable::Iterator it = table->find_first("ComputationIndex::ComputationIndex");
    EAGL::Model::VariableTable::Iterator end = table->find_end("ComputationIndex::ComputationIndex");
    for (EAGL::Model::Variable *variable = it.variable; variable != end.variable; ++variable) {
        short *data = 0;
        bool modifiable;
        if (variable->IsModifiable()) {
            data = (short *)variable->data;
            modifiable = true;
        } else {
            modifiable = false;
        }
        if (modifiable) {
            *data = 3;
        }
    }
}

void CCompartment::DrawInstance(CDrawContext &context, void **arguments) {
    EAGL::Model *model = (EAGL::Model *)arguments[1];
    const MATRIX4 *matrix = (MATRIX4 *)context.modelView;
    DrawInstanceData *instance = (DrawInstanceData *)arguments[3];
    SetComputation(*model);
    CNormColor offset;
    CNormColor *bias = &offset;
    const CColor &c = instance->offset;
    offset.r = (unsigned int)c.r * (1.0f / 127.0f) - 1.0f;
    offset.g = (unsigned int)c.g * (1.0f / 127.0f) - 1.0f;
    offset.b = (unsigned int)c.b * (1.0f / 127.0f) - 1.0f;
    offset.a = (unsigned int)c.a * (1.0f / 127.0f) - 1.0f;
    GlobalColorModifier::SetScale(instance->scale);
    GlobalColorModifier::SetOffset(*bias);
    model->Draw(*matrix);
    GlobalColorModifier::SetDefaults();
}

void CCompartment::DrawShadows(CDrawContext &) {
    // Opaque stack storage outside the eight-byte linkage area. Local types are unknown.
    unsigned char frameStorage[56 - 8];
}

unsigned int CCompartment::IsDrawEnabled() const { return drawEnabled; }

int CCompartment::IsVisible(CDrawContext &) const {
    unsigned int intersecting;
    return !Outside(primerTable->root->bounds, 0x3ff, &intersecting);
}

void CCompartment::DeleteInstanceLoaders() {
    unsigned int count = instanceModels.size();
    for (unsigned int i = 0; i < count; i++)
        instanceModels[i].DeleteLoaders();
}

void CCompartment::InitInstances(CRtcFile *file) {
    int count = primerTable->instances->count;
    if (!count)
        return;
    instanceModels.reserve(count);
    int key = primerTable->models->count;
    for (int i = 0; i < count; ++i) {
        CInstanceModel instance;
        instanceModels.push_back(instance);
        instanceModels[i].LoadInstDef(primerTable->instances->entries[i], key, file, primerTable);
        ++key;
    }
}

int CCompartment::GetInstanceType(int index) {
    return primerTable->instances->entries[index]->type;
}

EAGL::Model *CCompartment::CInstanceModel::GetVariation(int index) {
    if ((unsigned int)index >= models.size())
        return models[0];
    return models[index];
}

void CCompartment::CInstanceModel::ReserveModelSpace(int count) {
    models.reserve(count);
    loaders.reserve(count);
}

void CCompartment::CInstanceModel::DeleteLoaders() {
    loaders.clear();
}

EAGL::Model *CCompartment::GetInstanceModel(int index, int variation) {
    if (GetInstanceType(index) == 1)
        return instanceModels[index].GetVariation(variation);
    return instanceModels[index].GetVariation(0);
}

void CCompartment::CInstanceModel::LoadInstDef(InstanceDef *definition, int key, CRtcFile *file,
                                              CPTHeader *header) {
    ReserveModelSpace(definition->variationCount);
    CompartmentModelData::Entry &entry = definition->models->entries[0];
    if (entry.size <= 0)
        return;
    void *relocations = 0;
    if (file) {
        RelocationTable table;
        table.key = key;
        file->GetRelocationTable(table);
        relocations = table.data;
    }
    loaders.push_back(EALA::EAGLLoader::LoadFromMemory(entry.data, entry.size, relocations, 0));
    EAGL::DynamicLoader::Symbol symbol;
    int index = 0;
    EAGL::DynamicLoader *loader = loaders.back()->dynamicLoader;
    while (loader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol)) {
        models.push_back((EAGL::Model *)symbol.data);
        if (header->textureSize && header->textures)
            models.back()->SetTextures(header->textures);
    }
    loader->Release();
}

void CCompartment::CInstanceModel::SetModelMatrix(const MATRIX4 &matrix) {
    unsigned int count = models.size();
    for (unsigned int i = 0; i < count; i++)
        models[i]->transform = matrix;
}

void CCompartment::CInstanceModel::GetBoundingSphere(COORD3 &center, float &radius) {
    EAGL::Model *model = models[0];
    center.x = model->boundCenter.x;
    center.y = model->boundCenter.y;
    center.z = model->boundCenter.z;
    radius = model->boundRadius;
}

// A compartment without a detail database reports no detail volume. Helper name inferred.
static inline const CCDBObject *LoadedVolume(const CCDBObject *volume) {
    if (!volume->database)
        return 0;
    return volume;
}

IVolume *CCompartment::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    if (type == 5)
        return (IVolume *)LoadedVolume(&detailVolume);
    return (IVolume *)&collisionVolume;
}

IVolume *CCompartment::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    return GetLocalBoundingVolume(type);
}

void CCompartment::EnableOrDisablePrimers(int) {}

void CCompartment::BuildSymbolLookup() {
    int n = models.end() - models.begin();
    if (symbols)
        delete symbols;
    symbols = new ("source/compartment/compartment.cpp:3296") CompartmentSymbols;
    for (int i = 0; i < n; ++i) {
        EAGL::Model::VariableTable *table = &ModelAt(models.begin(), i)->variableTable;
        VariableIterator it = table->find_first("MOHM");
        for (; !(it == table->end()); ++it.variable) {
            const char *name = it.variable->name;
            if (!strncmp(name, "MOHM", 4)) {
                char digits[16];
                sprintf(digits, "%d", i);
                int hash = CompartmentSymbols::Hash(digits, name);
                symbols->Insert(hash, it.variable);
            }
        }
    }
}
