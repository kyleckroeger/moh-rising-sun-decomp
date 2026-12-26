// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. See include/game/AIDoodad.h; the file name is the original record.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"

CAIDoodad::CAIDoodad() : filter(0) {}
CAIDoodad::~CAIDoodad() {}
void CAIDoodad::Init() {}
ISceneNode *CAIDoodad::GetSceneNode() const { return 0; }
