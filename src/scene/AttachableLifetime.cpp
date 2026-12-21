// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "StaticConstruction.h"

CAttachableObject::CAttachableObject() {
    for (int i = 0; i < 20; ++i) children[i] = 0;
}
