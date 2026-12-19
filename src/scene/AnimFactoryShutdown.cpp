// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "AnimFactoryDefinition.h"

namespace EALA {
namespace Character {
class State {
  public:
    static void UnloadAll();
};
}
}

class CStaticMesh {
  public:
    unsigned char unknown_00[0x18];
    virtual ~CStaticMesh();
};

void CAnimObjectFactory::Shutdown() {
    EALA::Character::State::UnloadAll();
    soldiers.Shutdown();
    animated.Shutdown();
    weapons.Shutdown();
    players.Shutdown();
    for (unsigned int i = 0; i < definitionCount; i++) {
        definitions[i].body = 0;
        definitions[i].head = 0;
        if (definitions[i].helmet) {
            delete definitions[i].helmet;
            definitions[i].helmet = 0;
        }
    }
    delete[] definitions;
    definitions = 0;
}
