// AI-assisted GR8E69 reconstruction. See docs/research/static-mesh-init.md.
#ifndef GAME_STATIC_MESH_SHAPES_H
#define GAME_STATIC_MESH_SHAPES_H
#include "StaticMesh.h"
#include "AnimShape.h"
#include <map>
#include <vector>

typedef _STL::vector<AnimShape> ShapeVector;
typedef _STL::map<StaticMesh *, ShapeVector> MeshShapeMap;
extern MeshShapeMap g_animShapesMap;
#endif
