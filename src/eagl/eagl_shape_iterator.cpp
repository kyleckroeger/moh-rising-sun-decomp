// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModel.h"

EAGL::Model::ModelShape_iterator::ModelShape_iterator(int *p, int variation)
    : record(p), stride(variation * 96) {}
