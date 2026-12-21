// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SceneNode.h"

inline ISceneNode::~ISceneNode() {}
#include "GlareManager.h"
CGlare::CGlare(CGlareResource &source) : drawEnabled(1), resource(&source) {}
CGlare::~CGlare() {}
