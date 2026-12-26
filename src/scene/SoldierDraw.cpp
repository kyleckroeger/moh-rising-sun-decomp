// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjectDraw.h"
#include "StaticMesh.h"
#include "Light.h"
#include "EAGLTransform.h"
#include "CharacterShadow.h"
#include "GameSettings.h"
#include "Weapon.h"

void DebugMsg(const char *, ...);

static inline void SetScale(CCharacterShadow &shadow, float scale) { shadow.scale = scale; }

void CSoldierObject::Draw(CDrawContext &context) {
    CAnimObject *anim = (CAnimObject *)this;
    DrawContextView &view = (DrawContextView &)context;
    if (!g_cheats.unknown_2c && ShouldDrawFlag(context)) {
        DrawCommand command;
        command.sortKey = (int)anim->mesh->part;
        command.secondKey = (unsigned int)this;
        command.execute = DrawTeamFlag;
        command.parameters[0] = this;
        command.parameters[1] = &anim->transform;
        context.AddCommand((ERenderBins)9, command);
    }
    if (!anim->poseEvaluated) {
        DebugMsg("CSoldierObject::Draw(): animation for 0x%08x has not been updated.\n                        Skipping draw that would result in a frame of still pose.\n\n", this);
        return;
    }
    CMatrix *saved = context.modelView;
    context.modelView = &anim->transform;
    CObjectFadeManager &fade = *(CObjectFadeManager *)fadeStorage;
    if (fade.AreFading())
        SetScale(*(CCharacterShadow *)shadowStorage, fade.GetShadowAlphaScale());
    if (!g_cheats.unknown_2c) {
        anim->Draw(context);
        int present = 1;
        if (!headMesh)
            present = 0;
        if (present) {
            void (*execute)(CDrawContext &, void **) = CAnimObject::DrawMesh;
            DrawCommand command;
            StaticMeshPart *part = headMesh->part;
            command.sortKey = (int)part;
            command.secondKey = (unsigned int)this;
            command.execute = execute;
            command.parameters[0] = this;
            command.parameters[1] = headMesh;
            command.parameters[2] = (void *)1;
            context.AddCommand((ERenderBins)5, command);
            int flag = headMesh->noSortedPass;
            if (!flag) {
                const MATRIX4 *viewMatrix = (const MATRIX4 *)&view.viewMatrix;
                COORD3 center;
                center.x = part->center[0];
                center.y = part->center[1];
                center.z = part->center[2];
                float radius = part->radius;
                CMatrix m;
                CopyMatrix(m, anim->JointMatrices()[1]);
                PostMultiply(m, anim->transform);
                CVector3 origin(0.0f, 0.0f, 0.0f);
                CVector3 t;
                ::Transform(t, m, origin);
                center.x = t.x;
                center.y = t.y;
                center.z = t.z;
                float depth;
                CAnimObject::ClipSphere(*viewMatrix, center, view.view->nearClip, radius, depth);
                context.modelView = &anim->transform;
                depth *= depth;
                const float limit = 1000000.0f;
                if (!(depth <= limit))
                    depth = limit;
                depth *= 256.0f;
                DrawCommand command2;
                command2.sortKey = (int)depth;
                command2.secondKey = (unsigned int)part;
                command2.execute = execute;
                command2.unknown_08 = (unsigned int)this;
                command2.parameters[0] = this;
                command2.parameters[1] = headMesh;
                command2.parameters[2] = (void *)flag;
                context.AddCommand((ERenderBins)9, command2);
            }
        }
    }
    context.modelView = saved;
    CMatrix attachment;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    for (unsigned int i = 0; i < 8; ++i) {
        view.owner = this;
        if (!attachSlots[i].active)
            continue;
        attachment = anim->transform;
        PreMultiply(attachment, *attachSlots[i].matrix);
        if (attachSlots[i].hasInverse)
            PreMultiply(attachment, attachSlots[i].inverse);
        context.modelView = &attachment;
        if (attachSlots[i].keepObject) {
            ((CStaticMesh *)attachSlots[i].object)->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
        } else {
            ((IMovingSceneNode *)attachSlots[i].object)->SetTMLocalToWorld(attachment);
            CStaticMesh *mesh = (CStaticMesh *)attachSlots[i].object->model;
            if (((ISceneNode *)attachSlots[i].object)->IsDrawEnabled())
                mesh->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
            if (weapons[currentWeaponSlot] && mesh == weapons[currentWeaponSlot]->model) {
                view.owner = 0;
                DrawMuzzleFlash(context, weapons[currentWeaponSlot], false);
            }
        }
    }
    view.owner = 0;
    if (mmgFired && otherWeapon)
        DrawMuzzleFlash(context, otherWeapon, true);
    context.modelView = saved;
    mmgFired = 0;
    mountedGun = 0;
    ((CCharacterShadow *)shadowStorage)->CCharacterShadow::Draw(context);
}
