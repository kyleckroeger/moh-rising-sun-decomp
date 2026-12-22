// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FETypeNode.h"
#include "FEngInterpolation.h"
// The first field, reached through the list object. Name inferred.
static inline FEMinNode *Head(FEMinList &list) { return list.head; }
FETypeNode *FETypeLib::CreateBaseObjectType(const char *name) {
    FEVector3 zero(0, 0, 0);
    FEVector3 one;
    one.x = one.y = one.z = 0;
    FEQuaternion rotation;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    rotation.w = 1;
    FEColor color;
    FETypeNode *type = new ("source/FEngine/FETypeLib.cpp:39") FETypeNode;
    type->SetName(name);
    type->AddField("Color", 6);
    type->AddField("Pivot", 4);
    type->AddField("Position", 4);
    type->AddField("Rotation", 5);
    type->AddField("Size", 4);
    zero.x = zero.y = zero.z = 0;
    rotation.x = rotation.y = rotation.z = 0;
    rotation.w = 1;
    one.x = one.y = one.z = 1;
    color = FEColor(0xffffffff);
    FEFieldNode *colorField = (FEFieldNode *)Head(type->fields);
    colorField->SetDefault(&color);
    FEFieldNode *pivot = (FEFieldNode *)colorField->next;
    pivot->SetDefault(&zero);
    FEFieldNode *position = (FEFieldNode *)pivot->next;
    position->SetDefault(&zero);
    FEFieldNode *rotationField = (FEFieldNode *)position->next;
    rotationField->SetDefault(&rotation);
    FEFieldNode *size = (FEFieldNode *)rotationField->next;
    size->SetDefault(&one);
    return type;
}
