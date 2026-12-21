// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "AnyStaticMesh.h"

CStaticMesh *CAnyStaticMesh::ptr() {
    return type < 0 ? 0 : (CStaticMesh *)storage;
}
