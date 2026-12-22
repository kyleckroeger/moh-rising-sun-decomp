// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FETypeNode.h"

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
