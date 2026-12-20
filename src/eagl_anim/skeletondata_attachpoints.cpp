// AI-assisted reconstruction of how SkeletonData gathers its attach points; see docs/Animation.md.
#include "profile.h"
#include "CharacterSkeleton.h"
#include <string>
// Name the tail of the joint string pool shared with GatherBvExcludedJoints.
namespace {
extern const char prop[];
extern const char rightHand[];
extern const char gun[];
} // namespace
namespace EALA {
namespace Character {
// Attach points this game's models use under other joint names.
void SkeletonData::GatherAttachPoints() {
    RemapAttachPoint(_STL::string("head"), _STL::string("JO_helmet"));
    RemapAttachPoint(_STL::string("VisionCone"), _STL::string("JO_eye_L"));
    RemapAttachPoint(_STL::string("lt_hand"), _STL::string(prop));
    RemapAttachPoint(_STL::string(rightHand), _STL::string(gun));
}
} // namespace Character
} // namespace EALA

namespace {
const char prop[] __attribute__((section(".rodata.prop"), aligned(4))) = "JO_prop";
const char rightHand[] __attribute__((section(".rodata.rightHand"), aligned(4))) = "rt_hand";
const char gun[] __attribute__((section(".rodata.gun"), aligned(4))) = "JO_gun";
} // namespace
