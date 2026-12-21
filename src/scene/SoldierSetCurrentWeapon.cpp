// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "Weapon.h"
#include "AIDoodad.h"
#include "../game-containers/EALAResource.h"

extern int g_bInMultiplayerMode;

namespace EALA {
namespace Character {
class State;
class Choreographer {
  public:
    void SetAuthoredTransitionState(const char *);
    void SetAuthoredTransitionState(Resource::Pointer<State> &);
};
}
}

// Shared strings of the original pool, mapped to their addresses in the manifest.
static const char nameLeftHand[] __attribute__((section(".rodata.name_lt_hand"), aligned(4))) = { 'l', 't', '_', 'h', 'a', 'n', 'd', 0 };
static const char nameRightHand[] __attribute__((section(".rodata.name_rt_hand"), aligned(4))) = { 'r', 't', '_', 'h', 'a', 'n', 'd', 0 };

void CSoldierObject::SetCurrentWeapon(int index, int side, bool detachBoth) {
    CWeapon **slot = &weapons[currentWeaponSlot];
    CWeapon *current = *slot;
    if (current)
        current->Update(1.0f, false);
    else {
        currentWeaponSlot = index;
        return;
    }
    currentWeaponSlot = index;
    char *hand;
    int id;
    if (!((weapons[index]->properties->field_62 + side) & 1)) {
        hand = (char *)nameLeftHand;
        id = 0x4c83c769;
    } else {
        hand = (char *)nameRightHand;
        id = 0xd58a96d3;
    }
    CAnimObjectInterface *self = (CAnimObjectInterface *)this;
    if (detachBoth) {
        self->DetachObject((char *)nameRightHand);
        self->DetachObject((char *)nameLeftHand);
    } else {
        self->DetachObject(hand);
    }
    self->AttachObject(weapons[currentWeaponSlot], hand, id);
    if (!g_bInMultiplayerMode)
        ((CAIFilterSoldierObject *)((CAISoldierDoodad *)aiDoodad)->filter)->UpdateManualUpdateVars();
    SetBulletEmitter(weapons[currentWeaponSlot], hand);
    typedef EALA::Resource::Pointer<EALA::Character::State> StatePointer;
    StatePointer &state = *(StatePointer *)&weapons[currentWeaponSlot]->state;
    typedef EALA::Character::Choreographer Choreographer;
    if (state.IsValid())
        ((Choreographer *)((CAnimObject *)this)->choreographer)->SetAuthoredTransitionState(state);
    else
        ((Choreographer *)((CAnimObject *)this)->choreographer)->SetAuthoredTransitionState(0);
}
#endif
