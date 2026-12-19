// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "ObjCreateDummy.h"

ISceneNode *BSGO_Dummy::GetSceneNode() { return (ISceneNode *)sceneNode.GetSubject(); }
void *BSGO_Dummy::GetProximityData() { return proximityData; }
