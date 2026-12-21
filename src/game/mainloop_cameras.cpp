// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "CameraShake.h"
#include "Camera.h"
#include "Screen.h"
#include "MatrixProduct.h"
#include "PlayerMatrixInit.h"
#include "GameSettings.h"
#include "LoopViewport.h"

extern int g_NumPlayers;
extern int g_bCoopFullscreen;
extern int g_bInMultiplayerMode;

void UpdateCameras(float dt) {
    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        CCamera *camera = (CCamera *)&player->clip;
        const CMatrix &local = player->cameraMatrix;
        CMatrix worldStorage;
        CMatrix &world = InitMatrix(worldStorage);
        ((ISceneNode *)player)->GetTMLocalToWorld(world);
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        CMatrix result;
        MultiplyRows(result.row, local, world);
        camera->SetTMLocalToWorld(result);
        camera->Orthonormalize();
        float angle = player->fov * 0.017453294f;
        if (g_NumPlayers == 2) {
            if (g_bCoopFullscreen) {
                camera->SetPerspective(angle, angle * CCamera::ASPECT_4x3);
            } else if ((g_GameSettings.profile->field_32074 & 0x10000000) && !g_bInMultiplayerMode) {
                camera->SetPerspective(angle * 0.5f, angle * CCamera::ASPECT_4x3);
            } else {
                float x = g_mpViewports[0].width / (int)CScreen::m_sWidth;
                float y = g_mpViewports[0].height / CScreen::m_sHeight;
                camera->SetPerspective(x * angle, y * angle * CCamera::ASPECT_4x3);
            }
        } else {
            camera->SetPerspective(angle, angle * CCamera::ASPECT_4x3);
        }
        camera->AttemptUpdate(dt);
    }
}
