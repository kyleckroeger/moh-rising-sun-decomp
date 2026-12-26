// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#include "ShellManager.h"
#include "CameraShake.h"

int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

void ShellManager::MoveShellCamera() {
    BSObject *owner = (BSObject *)g_pPlayers[0]->field_d48;
    if (owner)
        BSObjectTriggerEvent(owner, 341, 0, owner, true);
}
