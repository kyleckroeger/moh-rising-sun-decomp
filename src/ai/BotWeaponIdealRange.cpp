// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotWeapon.h"

float CBotWeapon::GetIdealRange(CBotCharacter *character) {
    return rangeGraph.GetValue(character->field48);
}
