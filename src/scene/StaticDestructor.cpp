// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "SceneObjects.h"

int Gameloop_QueryState();

CStaticObject::~CStaticObject() {
    Gameloop_QueryState();
}
