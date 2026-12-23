// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#include "PlayerConstruction.h"

// Destructor-only view; CameraShake.h has the members.
class CSprite {
  public:
    ~CSprite();
};

extern CSprite *g_pMGCrossHair;

CPlayerObject::~CPlayerObject() {
    if (flashSprite) {
        delete flashSprite;
        flashSprite = 0;
    }
    if (g_pMGCrossHair) {
        g_pMGCrossHair->~CSprite();
        g_pMGCrossHair = 0;
    }
}
