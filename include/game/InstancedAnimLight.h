#ifndef GAME_INSTANCED_LIGHT_H
#define GAME_INSTANCED_LIGHT_H
#pragma interface
#include "Light.h"
class CInstancedAnimLight : public CPropertyAnimLight {
  public:
    CInstancedAnimLight(MOH_animatedLight_Struct *);
    void Destroy();
};

#endif
