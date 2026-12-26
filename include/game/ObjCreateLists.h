// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. The game objects objcreate.cpp keeps in lists, and its
// counts. objcreate.cpp itself doesn't include this header: a variable takes its place in memory from its first declaration,
// and the original's stand in the order of the definitions there. The header's name is descriptive.
#ifndef GAME_OBJ_CREATE_LISTS_H
#define GAME_OBJ_CREATE_LISTS_H
class BSGO_Basic;
extern BSGO_Basic *g_pBoxList;
extern BSGO_Basic *g_pGermanList;
extern BSGO_Basic *g_pTankList;
extern BSGO_Basic *g_pAnimatedMechList;
extern int g_numActiveSoldiers;
extern int g_maxActiveSoldiers;
extern int g_iNumberOfEnemiesSpawned;
extern int g_iGermanCreationQueueHeadIndex;
extern int g_iGermanCreationQueueTailIndex;
#endif
