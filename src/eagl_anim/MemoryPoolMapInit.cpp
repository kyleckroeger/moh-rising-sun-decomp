// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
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
    case 24:
        break;
    case AnimTypeId::ANIM_POSEANIM:
        PoseAnim::InitAnimMemoryMap(map);
        break;
    }
}
} // namespace EAGLAnim
#endif
