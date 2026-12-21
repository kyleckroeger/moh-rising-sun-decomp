// AI-assisted GR8E69 reconstruction. See docs/BPD.md.
#include "Toilet.h"
#include "PropertyData.h"

void LoadPropertyAndPBSPData(bool reset) {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)7, 0);
    char *properties = (char *)resource->data[0]->value;
    resource = TLT_FindNextResourceByType((TLTResourceID)6, 0);
    char *tree = (char *)resource->data[0]->value;
    LoadPropBSPTree(tree, reset);
    LoadPropertyBPD(properties, reset);
}
