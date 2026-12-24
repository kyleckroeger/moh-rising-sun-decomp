// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIFilterStorage.h"
#include "PlacementNew.h"

CAIFilterPlayerObject::CAIFilterPlayerObject(BSObject *script) : CAIFilterObject(script) {
    void *storage = FilterObjectStorage(this, SeparateAIObject);
    if (!storage)
        storage = DWI_alloc("source/ai_core/Filter/AIFilter.cpp:1265", sizeof(CAIPlayerObject), 1024);
    object = (CAIObject *)new (storage) CAIPlayerObject(this);
}
