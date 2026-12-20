// AI-assisted GR8E69 reconstruction. See docs/research/compartment-instances.md.
#include "CompartmentInstance.h"
#include "CompartmentInstanceData.h"
#include "EAGLDynamicLoader.h"
#include "Toilet.h"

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
