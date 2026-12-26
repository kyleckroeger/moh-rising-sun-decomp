// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "profile.h"
#include <map>
#include "CameraShake.h"
#include "SceneObjects.h"
#include "AIDoodad.h"
extern CScreen *g_pScreen;
extern CCamera *g_pCamera;
void CPlayerObject::ReInit() {
    weaponMap.clear();
    Init();
}
void CPlayerObject::InitAI() {
    CAIPlayerDoodad *doodad = &aiDoodad;
    doodad->Init(this);
    aiObject = doodad->CAIPlayerDoodad::GetAIObject();
    ((CAIPlayerObject *)aiObject)->playerNode = (ISceneNode *)this;
}
CAIObject *CPlayerObject::GetAIObject() { return aiObject; }
void CPlayerObject::CleanUp() { aiDoodad.CleanUp(); }
void CPlayerObject::InitClass(CScreen *screen, CCamera *camera) {
    g_pScreen = screen;
    g_pCamera = camera;
}
