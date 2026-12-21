// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "DrawContextQueues.h"

inline CDrawContext::~CDrawContext() {}
CDrawContextEAGL::~CDrawContextEAGL() {
    viewPort = 0;
}
