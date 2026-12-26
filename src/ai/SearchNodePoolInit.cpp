// AI-assisted GR8E69 reconstruction. The compiler's out-of-line copy of the search node pool's Init, which SearchNode.cpp
// calls. The original linker placed it apart from that file's code, so it is a unit of its own. See docs/Startup.md.
#pragma implementation "SearchNodePool.h"
#include "AISplinePath.h"
#include "AIPathSearch.h"

extern CAreaSearchNode *s_rsnAreaAStarSearchNodeFreeList;
#include "SearchNodePool.h"
