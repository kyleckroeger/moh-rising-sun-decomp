// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "CharacterSkeleton.h"
#include "EAGLDraw.h"
#include "../game-containers/TargetTypes.h"
#include "StartupStorage.h"

typedef EALA::Character::Skeleton::Partition Partition;
class CSoldierObject;
extern template class WeakPtr<CSoldierObject, 8>;
typedef WeakPtr<CSoldierObject, 8> SoldierLink;
extern Partition lower __asm__("_14CSoldierObject.m_partitionLower");
extern Partition upper __asm__("_14CSoldierObject.m_partitionUpper");
extern Partition lipsynch __asm__("_14CSoldierObject.m_partitionLipsynch");
static unsigned char eagl_draw_tex[sizeof(EAGL::DrawTextured)]
    __attribute__((aligned(__alignof__(EAGL::DrawTextured))));
struct LipSyncSlots {
    SoldierLink items[32];
};
extern LipSyncSlots g_lipSyncSoldier;
typedef char LipSyncSlotSize[sizeof(LipSyncSlots) == 768 ? 1 : -1];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(lower)) Partition;
        new (StartupStorage(upper)) Partition;
        new (StartupStorage(lipsynch)) Partition;
        ::new (StartupStorage(eagl_draw_tex)) EAGL::DrawTextured;
        new (StartupStorage(g_lipSyncSoldier)) LipSyncSlots;
    }
}
