// AI-assisted reconstruction from GR8E69; see docs/Weapons.md.
#include "CameraShake.h"
#include "DrawContext.h"
#include "SceneObjects.h"
extern int g_bInMultiplayerMode;
void CPlayerWeaponObject::BeginUpdate(float dt) {
    if (weapon && !g_bInMultiplayerMode) {
        int reserve = weapon->reserveAmmo;
        if (reserve != field_3f4) field_3f4 = reserve;
    }
    if (visible) {
        ((CAnimObjectInterface *)this)->UpdateAnimation(dt);
        if (!player->flags.hideWeapon) {
            UpdateWeaponTransforms();
            weapon->Update(dt, false);
            UpdateMuzzleFlash();
        }
    }
}
void CPlayerWeaponObject::AttemptUpdate(float) {}
void CPlayerWeaponObject::CommitUpdate() {}
void DebugMsg(const char *, ...);
void CPlayerWeaponObject::Draw(CDrawContext &context) {
    if (context.binding->owner != player->viewWord) return;
    if (state > 0) { state--; return; }
    if (!field_2d8) { DebugMsg("CPlayerWeaponObject::Draw(): animation for 0x%08x has not been updated.\n                             Skipping draw that would result in a frame of still pose.\n\n", this); return; }
    CMatrix *saved = context.modelView;
    context.modelView = &transform;
    DrawCommand command;
    command.parameters[1] = (void *)field_c8;
    command.secondKey = 0;
    command.parameters[0] = this;
    command.execute = DrawWeapon;
    command.parameters[2] = (void *)1;
    command.parameters[3] = 0;
    command.sortKey = (unsigned int)this;
    context.AddCommand((ERenderBins)11, command);
    context.modelView = saved;
}
