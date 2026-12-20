#include "AnimShapeSetup.h"

AnimShape::AnimShape(ShapeFile &file) {
    Init(file);
    AddToGlobalList();
}

AnimShape::AnimShape(const AnimShape &other) {
    *this = other;
    AddToGlobalList();
}

