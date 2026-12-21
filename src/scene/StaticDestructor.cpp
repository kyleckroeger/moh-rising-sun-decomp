// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "SceneNode.h"
inline ISceneNode::~ISceneNode() {}
#include "StaticConstruction.h"

int Gameloop_QueryState();

CStaticObject::~CStaticObject() {
    Gameloop_QueryState();
}
