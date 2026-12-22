// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLAnim/RawPoseChannel.h"
#include "EAGLAnim/CompoundChannel.h"
#include "EAGLAnim/StatelessQ.h"
#include "EAGLAnim/StatelessF3.h"
#include "EAGLAnim/PoseAnim.h"
namespace EAGLAnim {
void MemoryPoolManager::InitAnimMemoryMapAux(AnimMemoryMap *map) {
    switch (map->GetType().GetType()) {
    case AnimTypeId::ANIM_RAWPOSE:
        RawPoseChannel::InitAnimMemoryMap(map);
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    case AnimTypeId::ANIM_COMPOUND:
        CompoundChannel::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::ANIM_STATELESSQ:
        StatelessQ::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::ANIM_STATELESSF3:
        StatelessF3::InitAnimMemoryMap(map);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case AnimTypeId::ANIM_DELTAF3:
    case AnimTypeId::ANIM_DELTAF1:
    case 24:
        break;
    case AnimTypeId::ANIM_POSEANIM:
        PoseAnim::InitAnimMemoryMap(map);
        break;
    }
}
} // namespace EAGLAnim
