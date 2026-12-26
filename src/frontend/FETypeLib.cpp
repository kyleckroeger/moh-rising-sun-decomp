// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEString.h"
#include "FEModel.h"
#include "FEGroup.h"
#include "FEListBox.h"
#include "FEMovie.h"
#include "FEImage.h"
#include "FEColoredImage.h"
#include "FEAnimImage.h"
#include "FETypeNode.h"
#include "FEngInterpolation.h"
#include "FEngine.h"

static const char *FEColor1Name = "Top Left";
static const char *FEColor2Name = "Top Right";
static const char *FEColor3Name = "Bottom Right";
static const char *FEColor4Name = "Bottom Left";
static const char *FEFrameNumName = "Frame Number";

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

// Two floats copied member by member in line, unlike FEVector2, whose assignment is a call, and unlike the list
// box's FECorner, which has no copy constructor of its own. Type and member names inferred.
struct FECorner {
    float x, y;
    FECorner() {}
    FECorner(float ax, float ay) { x = ax; y = ay; }
    FECorner(const FECorner &other) { x = other.x; y = other.y; }
    FECorner &operator=(const FECorner &other) { x = other.x; y = other.y; return *this; }
    void Zero() { x = y = 0.0f; }
};

FETypeNode *FETypeLib::CreateImageObjectType(const char *name) {
    FECorner upperLeft, lowerRight;
    upperLeft.Zero();
    lowerRight.x = lowerRight.y = 0.0f;
    FETypeNode *type = CreateBaseObjectType(name);
    type->AddField("Upper Left", 3);
    type->AddField("Lower Right", 3);
    upperLeft = FECorner(0.0f, 0.0f);
    FEFieldNode *field = type->GetField("Upper Left");
    field->SetDefault(&upperLeft);
    lowerRight = FECorner(1.0f, 1.0f);
    ((FEFieldNode *)field->next)->SetDefault(&lowerRight);
    return type;
}

int FETypeLib::Startup() {
    FETypeNode *type = CreateImageObjectType("Image");
    type->type = 1; types.AddNode(types.tail, type);
    type = CreateImageObjectType("CBV Image");
    type->AddField(FEColor1Name, 6); type->AddField(FEColor2Name, 6);
    type->AddField(FEColor3Name, 6); type->AddField(FEColor4Name, 6);
    FEColor white; white = FEColor(0xffffffff);
    type->GetField(FEColor1Name)->SetDefault(&white); type->GetField(FEColor2Name)->SetDefault(&white);
    type->GetField(FEColor3Name)->SetDefault(&white); type->GetField(FEColor4Name)->SetDefault(&white);
    type->type = 9; types.AddNode(types.tail, type);
    type = CreateImageObjectType("Anim Image");
    type->AddField(FEFrameNumName, 1);
    long frame = 0; type->GetField(FEFrameNumName)->SetDefault(&frame);
    type->type = 10; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Simple Image"); type->type = 11; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("String"); type->type = 2; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Model"); type->type = 3; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Movie"); type->type = 7; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Effect"); type->type = 8; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("List"); type->type = 4; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Group"); type->type = 5; types.AddNode(types.tail, type);
    type = CreateBaseObjectType("Code List"); type->type = 6; types.AddNode(types.tail, type);
    return 1;
}

FETypeNode *FETypeLib::FindType(unsigned long kind) {
    FETypeNode *node = (FETypeNode *)types.head;
    while (node && node->type != kind) node = (FETypeNode *)node->next;
    return node;
}
