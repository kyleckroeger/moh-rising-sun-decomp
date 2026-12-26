// AI-assisted reconstruction from GR8E69. See docs/Weapons.md.
#include "CameraShake.h"
#include "Camera.h"
#include "GameSettings.h"
#include "PauseMenu.h"
#include "LoopScreen.h"
#include "LoopViewport.h"
#include "StaticMesh.h"

extern const float DEFAULT_FOV;
extern int g_NumPlayers;
extern "C" float tanf(float);

static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }

void CPlayerWeaponObject::DrawWeapon(CDrawContext &context, void **parameters) {
    CPlayerWeaponObject *self = (CPlayerWeaponObject *)parameters[0];
    context.ClearZBuffer();
    context.End();
    float angle;
    if (!(self->player->fov <= 0.0f))
        angle = (self->field_380 * 0.017453294f) * self->player->fov;
    else
        angle = (self->field_380 * 0.017453294f) * DEFAULT_FOV;
    CCamera camera(*(CCamera *)&self->player->clip);
    if (g_NumPlayers == 2) {
        if (g_PauseScreen.paused) {
            camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3));
        } else {
            camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3) * 0.5f);
        }
    } else {
        camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3));
    }
    CDrawContext *weaponContext = g_screen.NewDrawContext(camera, g_viewport);
    weaponContext->Begin(0);

    bool suppressed = self->weapon->crc == 0xafaa5cf9;
    if (self->weapon->GetMuzzleFlashStatus() && !suppressed && !self->player->pathBits.noShells) {
        CStaticObject *flash = (CStaticObject *)self->muzzleFlash;
        if (flash) {
            CMatrix world;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            CopyMatrix(world, self->muzzleMatrix);
            CMatrix *saved = context.modelView;
            context.modelView = &world;
            CStaticMesh *mesh = (CStaticMesh *)flash->model;
            if (mesh) {
                StaticMeshPart **parts = mesh->mesh->parts;
                for (int i = 0; i < 2; ++i) {
                    if (parts[i]) {
                        void *data[4] = {mesh, (void *)3, 0, (void *)i};
                        CStaticMesh::DrawMesh(context, data);
                    }
                }
            }
            context.modelView = saved;
        }
    }
    int draw = 1;
    if (self->player->pathBits.bit27) {
        int mode = g_cheats.unknown_8 ? 3 : self->field_3ac;
        if (mode == 3) {
            if (!self->weapon->reloading || !self->weapon->reserveAmmo)
                draw = 0;
        } else if (self->aimOverlay && !self->weapon->reloading) {
            draw = 0;
        }
    }
    if (!g_scene.GetPlayer(0)->letterbox && draw)
        CAnimObject::DrawMesh(context, parameters);
    weaponContext->End();
    g_screen.DeleteDrawContext(weaponContext);
    context.Begin(0);
}
