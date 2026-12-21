// AI-assisted GR8E69 reconstruction.
#include "AnimID.h"

int AnimID::Compare(const void *a, const void *b) {
    const AnimID *left = (const AnimID *)a;
    const AnimID *right = (const AnimID *)b;
    if (left->hash < right->hash) return -1;
    return left->hash > right->hash;
}
