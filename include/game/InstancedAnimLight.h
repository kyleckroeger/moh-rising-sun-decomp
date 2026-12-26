#ifndef GAME_INSTANCED_LIGHT_H
#define GAME_INSTANCED_LIGHT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "Light.h"
class CInstancedAnimLight : public CPropertyAnimLight {
  public:
    CInstancedAnimLight(MOH_animatedLight_Struct *);
    void Destroy();
};

#endif
