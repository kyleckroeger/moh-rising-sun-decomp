// AI-assisted GR8E69 reconstruction. See docs/research/frontline-review.md.
#include "Camera.h"

void DestroyBSObject(BSObject *);

CCamera::~CCamera() {
    if (script)
        DestroyBSObject(script);
    script = 0;
}
